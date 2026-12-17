#include "core/clock.hpp"

#include <algorithm>
#include <limits>
#include <vector>

namespace ebn {
namespace {

constexpr double ns_to_ms(Nanoseconds ns) noexcept {
    return static_cast<double>(ns) / static_cast<double>(kNanosecondsPerMillisecond);
}

ClockConfig sanitize_config(ClockConfig cfg) noexcept {
    if (cfg.fixed_step_ns <= 0) {
        cfg.fixed_step_ns = kNtscStepNs;
    }
    if (cfg.max_frame_delta_ns < cfg.fixed_step_ns) {
        cfg.max_frame_delta_ns = cfg.fixed_step_ns;
    }
    if (cfg.max_steps_per_frame == 0U) {
        cfg.max_steps_per_frame = 1U;
    }
    return cfg;
}

Nanoseconds saturating_add(Nanoseconds a, Nanoseconds b) noexcept {
    constexpr Nanoseconds kMax = std::numeric_limits<Nanoseconds>::max();
    if (b > 0 && a > kMax - b) {
        return kMax;
    }
    return a + b;
}

constexpr std::size_t nearest_rank_index(std::size_t count, std::uint64_t percentile) noexcept {
    if (count <= 1U) {
        return 0U;
    }
    const std::uint64_t rank = (percentile * static_cast<std::uint64_t>(count) + 99U) / 100U;
    const std::uint64_t clamped = std::clamp<std::uint64_t>(rank, 1U, static_cast<std::uint64_t>(count));
    return static_cast<std::size_t>(clamped - 1U);
}

PercentileStats compute_percentiles_inplace(
    std::span<Nanoseconds> sorted,
    Nanoseconds total_ns,
    std::uint32_t over_budget) noexcept {
    PercentileStats stats{};
    if (sorted.empty() || total_ns <= 0) {
        return stats;
    }
    std::sort(sorted.begin(), sorted.end());
    const std::size_t n = sorted.size();
    const double total_sec =
        static_cast<double>(total_ns) / static_cast<double>(kNanosecondsPerSecond);
    stats.fps = static_cast<double>(n) / total_sec;
    stats.avg_ms = ns_to_ms(total_ns) / static_cast<double>(n);
    stats.min_ms = ns_to_ms(sorted.front());
    stats.max_ms = ns_to_ms(sorted.back());
    stats.p50_ms = ns_to_ms(sorted[nearest_rank_index(n, 50U)]);
    stats.p95_ms = ns_to_ms(sorted[nearest_rank_index(n, 95U)]);
    stats.p99_ms = ns_to_ms(sorted[nearest_rank_index(n, 99U)]);
    stats.jitter_p99_p50_ms = stats.p99_ms - stats.p50_ms;
    stats.sample_count = static_cast<std::uint32_t>(n);
    stats.over_budget_count = over_budget;
    return stats;
}

}  // namespace

FrameClock::FrameClock(ClockConfig config) noexcept
    : config_(sanitize_config(config)) {}

void FrameClock::reset(Nanoseconds now_ns) noexcept {
    initialized_ = true;
    last_ns_ = now_ns;
    accumulator_ns_ = 0;
}

FrameTick FrameClock::advance(Nanoseconds now_ns) noexcept {
    FrameTick tick{};
    if (!initialized_) {
        reset(now_ns);
        return tick;
    }

    if (now_ns < last_ns_) {
        tick.raw_delta_ns = now_ns - last_ns_;
        tick.clamped_delta_ns = 0;
        tick.delta_clamped = true;
        tick.alpha = static_cast<double>(accumulator_ns_) /
                     static_cast<double>(config_.fixed_step_ns);
        return tick;
    }

    tick.raw_delta_ns = now_ns - last_ns_;
    last_ns_ = now_ns;

    if (tick.raw_delta_ns > config_.max_frame_delta_ns) {
        tick.clamped_delta_ns = config_.max_frame_delta_ns;
        tick.delta_clamped = true;
    } else {
        tick.clamped_delta_ns = tick.raw_delta_ns;
    }

    accumulator_ns_ = saturating_add(accumulator_ns_, tick.clamped_delta_ns);

    while (accumulator_ns_ >= config_.fixed_step_ns &&
           tick.steps < config_.max_steps_per_frame) {
        accumulator_ns_ -= config_.fixed_step_ns;
        ++tick.steps;
        ++total_steps_;
    }

    if (accumulator_ns_ >= config_.fixed_step_ns) {
        accumulator_ns_ %= config_.fixed_step_ns;
        tick.steps_clamped = true;
    }

    tick.alpha = static_cast<double>(accumulator_ns_) /
                 static_cast<double>(config_.fixed_step_ns);
    return tick;
}

PercentileStats compute_percentiles(
    std::span<const Nanoseconds> samples,
    Nanoseconds budget_ns) noexcept {
    if (samples.empty()) {
        return {};
    }

    if (samples.size() <= kMetricsHistoryCapacity) {
        std::array<Nanoseconds, kMetricsHistoryCapacity> scratch{};
        std::size_t count = 0U;
        Nanoseconds total = 0;
        std::uint32_t over = 0U;
        for (Nanoseconds v : samples) {
            if (v > 0) {
                scratch[count++] = v;
                total = saturating_add(total, v);
                if (budget_ns > 0 && v > budget_ns) {
                    ++over;
                }
            }
        }
        return compute_percentiles_inplace(std::span<Nanoseconds>{scratch.data(), count}, total, over);
    }

    std::vector<Nanoseconds> scratch;
    scratch.reserve(samples.size());
    Nanoseconds total = 0;
    std::uint32_t over = 0U;
    for (Nanoseconds v : samples) {
        if (v > 0) {
            scratch.push_back(v);
            total = saturating_add(total, v);
            if (budget_ns > 0 && v > budget_ns) {
                ++over;
            }
        }
    }
    return compute_percentiles_inplace(scratch, total, over);
}

FrameMetrics::FrameMetrics(Nanoseconds window_ns) noexcept
    : window_ns_(window_ns > 0 ? window_ns : 500'000'000LL) {}

void FrameMetrics::reset() noexcept {
    window_elapsed_ns_ = 0;
    window_min_ns_ = 0;
    window_max_ns_ = 0;
    window_frames_ = 0;
    has_completed_window_ = false;
    history_count_ = 0;
    history_cursor_ = 0;
    snapshot_ = {};
}

void FrameMetrics::refresh_percentiles() noexcept {
    const auto stats =
        compute_percentiles(std::span<const Nanoseconds>{history_ns_.data(), history_count_});
    snapshot_.p50_frame_ms = stats.p50_ms;
    snapshot_.p95_frame_ms = stats.p95_ms;
    snapshot_.p99_frame_ms = stats.p99_ms;
}

void FrameMetrics::record_frame(Nanoseconds frame_delta_ns) noexcept {
    if (frame_delta_ns <= 0) {
        return;
    }

    history_ns_[history_cursor_] = frame_delta_ns;
    history_cursor_ = (history_cursor_ + 1U) % kMetricsHistoryCapacity;
    if (history_count_ < kMetricsHistoryCapacity) {
        ++history_count_;
    }

    if (window_frames_ == 0U) {
        window_min_ns_ = frame_delta_ns;
        window_max_ns_ = frame_delta_ns;
    } else {
        window_min_ns_ = std::min(window_min_ns_, frame_delta_ns);
        window_max_ns_ = std::max(window_max_ns_, frame_delta_ns);
    }

    window_elapsed_ns_ = saturating_add(window_elapsed_ns_, frame_delta_ns);
    ++window_frames_;
    snapshot_.last_frame_ms = ns_to_ms(frame_delta_ns);

    const bool window_ready = window_elapsed_ns_ >= window_ns_;
    if (window_ready || !has_completed_window_) {
        const double elapsed_sec = static_cast<double>(window_elapsed_ns_) /
                                   static_cast<double>(kNanosecondsPerSecond);
        snapshot_.fps = static_cast<double>(window_frames_) / elapsed_sec;
        snapshot_.avg_frame_ms =
            ns_to_ms(window_elapsed_ns_) / static_cast<double>(window_frames_);
        snapshot_.min_frame_ms = ns_to_ms(window_min_ns_);
        snapshot_.max_frame_ms = ns_to_ms(window_max_ns_);
        snapshot_.sample_count = window_frames_;
        refresh_percentiles();
    }

    if (window_ready) {
        has_completed_window_ = true;
        window_elapsed_ns_ = 0;
        window_min_ns_ = 0;
        window_max_ns_ = 0;
        window_frames_ = 0;
    }
}

FrameRecorder::FrameRecorder(std::uint64_t warmup_frames, std::size_t reserve_samples)
    : warmup_target_(warmup_frames) {
    if (reserve_samples > 0U) {
        samples_.reserve(reserve_samples);
    }
}

void FrameRecorder::record(Nanoseconds frame_delta_ns) {
    if (frame_delta_ns <= 0) {
        return;
    }
    if (warmup_skipped_ < warmup_target_) {
        ++warmup_skipped_;
        return;
    }
    samples_.push_back(frame_delta_ns);
}

PercentileStats FrameRecorder::summarize(Nanoseconds budget_ns) const noexcept {
    return compute_percentiles(samples_, budget_ns);
}

}  // namespace ebn

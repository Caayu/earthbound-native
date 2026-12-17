#include "core/clock.hpp"

#include <algorithm>
#include <limits>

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

FrameMetrics::FrameMetrics(Nanoseconds window_ns) noexcept
    : window_ns_(window_ns > 0 ? window_ns : 500'000'000LL) {}

void FrameMetrics::reset() noexcept {
    window_elapsed_ns_ = 0;
    window_min_ns_ = 0;
    window_max_ns_ = 0;
    window_frames_ = 0;
    has_completed_window_ = false;
    snapshot_ = {};
}

void FrameMetrics::record_frame(Nanoseconds frame_delta_ns) noexcept {
    if (frame_delta_ns <= 0) {
        return;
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
    }

    if (window_ready) {
        has_completed_window_ = true;
        window_elapsed_ns_ = 0;
        window_min_ns_ = 0;
        window_max_ns_ = 0;
        window_frames_ = 0;
    }
}

}  // namespace ebn

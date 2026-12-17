#pragma once

#include "core/types.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace ebn {

inline constexpr std::size_t kMetricsHistoryCapacity = 512U;

struct ClockConfig {
    Nanoseconds fixed_step_ns{kNtscStepNs};
    Nanoseconds max_frame_delta_ns{250'000'000LL};
    std::uint32_t max_steps_per_frame{8U};
};

struct FrameTick {
    Nanoseconds raw_delta_ns{0};
    Nanoseconds clamped_delta_ns{0};
    std::uint32_t steps{0};
    double alpha{0.0};
    bool delta_clamped{false};
    bool steps_clamped{false};
};

class FrameClock {
public:
    explicit FrameClock(ClockConfig config = {}) noexcept;

    void reset(Nanoseconds now_ns) noexcept;

    [[nodiscard]] FrameTick advance(Nanoseconds now_ns) noexcept;

    [[nodiscard]] bool is_initialized() const noexcept { return initialized_; }
    [[nodiscard]] Nanoseconds fixed_step_ns() const noexcept { return config_.fixed_step_ns; }
    [[nodiscard]] Nanoseconds accumulator_ns() const noexcept { return accumulator_ns_; }
    [[nodiscard]] std::uint64_t total_steps() const noexcept { return total_steps_; }

private:
    ClockConfig config_{};
    bool initialized_{false};
    Nanoseconds last_ns_{0};
    Nanoseconds accumulator_ns_{0};
    std::uint64_t total_steps_{0};
};

// Frametime distribution summary using nearest-rank percentiles (ceil(p * N) - 1).
struct PercentileStats {
    double fps{0.0};
    double avg_ms{0.0};
    double min_ms{0.0};
    double p50_ms{0.0};
    double p95_ms{0.0};
    double p99_ms{0.0};
    double max_ms{0.0};
    double jitter_p99_p50_ms{0.0};
    std::uint32_t sample_count{0};
    std::uint32_t over_budget_count{0};
};

// Computes nearest-rank P50/P95/P99 over positive nanosecond frame deltas.
// Non-positive entries are ignored. budget_ns > 0 counts samples strictly above budget_ns.
[[nodiscard]] PercentileStats compute_percentiles(
    std::span<const Nanoseconds> samples,
    Nanoseconds budget_ns = 0) noexcept;

struct MetricsSnapshot {
    double fps{0.0};
    double avg_frame_ms{0.0};
    double last_frame_ms{0.0};
    double min_frame_ms{0.0};
    double max_frame_ms{0.0};
    double p50_frame_ms{0.0};
    double p95_frame_ms{0.0};
    double p99_frame_ms{0.0};
    std::uint32_t sample_count{0};
};

// Allocation-free rolling frametime tracker with fixed-capacity percentile ring buffer.
class FrameMetrics {
public:
    explicit FrameMetrics(Nanoseconds window_ns = 500'000'000LL) noexcept;

    void record_frame(Nanoseconds frame_delta_ns) noexcept;
    void reset() noexcept;

    [[nodiscard]] MetricsSnapshot snapshot() const noexcept { return snapshot_; }

private:
    void refresh_percentiles() noexcept;

    Nanoseconds window_ns_{500'000'000LL};
    Nanoseconds window_elapsed_ns_{0};
    Nanoseconds window_min_ns_{0};
    Nanoseconds window_max_ns_{0};
    std::uint32_t window_frames_{0};
    bool has_completed_window_{false};
    std::array<Nanoseconds, kMetricsHistoryCapacity> history_ns_{};
    std::size_t history_count_{0};
    std::size_t history_cursor_{0};
    MetricsSnapshot snapshot_{};
};

// Pre-reserved sample collector for --benchmark-json runs, excluding warmup frames.
class FrameRecorder {
public:
    explicit FrameRecorder(std::uint64_t warmup_frames = 0U, std::size_t reserve_samples = 0U);

    void record(Nanoseconds frame_delta_ns);

    [[nodiscard]] std::uint64_t warmup_frames_target() const noexcept { return warmup_target_; }
    [[nodiscard]] std::uint64_t warmup_frames_skipped() const noexcept { return warmup_skipped_; }
    [[nodiscard]] std::size_t measured_count() const noexcept { return samples_.size(); }
    [[nodiscard]] std::span<const Nanoseconds> samples() const noexcept { return samples_; }
    [[nodiscard]] PercentileStats summarize(Nanoseconds budget_ns = 0) const noexcept;

private:
    std::uint64_t warmup_target_{0};
    std::uint64_t warmup_skipped_{0};
    std::vector<Nanoseconds> samples_{};
};

}  // namespace ebn

#pragma once

#include "core/types.hpp"

#include <cstdint>

namespace ebn {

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

struct MetricsSnapshot {
    double fps{0.0};
    double avg_frame_ms{0.0};
    double last_frame_ms{0.0};
    double min_frame_ms{0.0};
    double max_frame_ms{0.0};
    std::uint32_t sample_count{0};
};

class FrameMetrics {
public:
    explicit FrameMetrics(Nanoseconds window_ns = 500'000'000LL) noexcept;

    void record_frame(Nanoseconds frame_delta_ns) noexcept;
    void reset() noexcept;

    [[nodiscard]] MetricsSnapshot snapshot() const noexcept { return snapshot_; }

private:
    Nanoseconds window_ns_{500'000'000LL};
    Nanoseconds window_elapsed_ns_{0};
    Nanoseconds window_min_ns_{0};
    Nanoseconds window_max_ns_{0};
    std::uint32_t window_frames_{0};
    bool has_completed_window_{false};
    MetricsSnapshot snapshot_{};
};

}  // namespace ebn

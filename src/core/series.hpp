#pragma once

#include "core/cpu.hpp"

namespace ebn::cpu {

// Generated from programs/series.txt. Each call enters at $8000.
[[nodiscard]] Execution run_series(Cpu& cpu, Memory& ram, std::uint32_t budget) noexcept;

struct SeriesResult {
    Cpu cpu{};
    Execution execution{};
    std::array<std::uint8_t, 6> sums{};

    [[nodiscard]] bool matches_reference() const noexcept;
};

[[nodiscard]] SeriesResult sample_series() noexcept;

}  // namespace ebn::cpu

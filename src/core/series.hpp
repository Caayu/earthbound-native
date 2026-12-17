#pragma once

#include "core/cpu.hpp"

namespace ebn::cpu {

// Generated from programs/series.txt. Each call enters at $8000.
[[nodiscard]] Execution run_series(Cpu& cpu, Memory& ram, std::uint32_t budget) noexcept;

}  // namespace ebn::cpu

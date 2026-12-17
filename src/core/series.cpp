#include "core/series.hpp"

#include <cstddef>

namespace ebn::cpu {

SeriesResult sample_series() noexcept {
    Memory ram{};
    ram[0x2000] = 7;
    SeriesResult result{};
    result.execution = run_series(result.cpu, ram, 64);
    for (std::size_t i = 0; i < result.sums.size(); ++i) {
        result.sums[i] = ram[0x2106 - i];
    }
    return result;
}

bool SeriesResult::matches_reference() const noexcept {
    constexpr Cpu expected{42, 0, 0, 0x8012, false, false, false, false};
    constexpr std::array<std::uint8_t, 6> partials{7, 14, 21, 28, 35, 42};
    return execution.reason == Stop::Stopped && execution.instructions == 34 &&
           cpu == expected && sums == partials;
}

}  // namespace ebn::cpu

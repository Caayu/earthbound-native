#pragma once

#include <array>
#include <cstdint>

namespace ebn::cpu {

// Native mode, M=X=1, decimal off, data and code banks zero.
using Memory = std::array<std::uint8_t, 65536>;

struct Cpu {
    std::uint8_t a{};
    std::uint8_t x{};
    std::uint8_t y{};
    std::uint16_t pc{};
    bool negative{};
    bool overflow{};
    bool zero{};
    bool carry{};

    void set_nz(std::uint8_t value) noexcept {
        negative = (value & 0x80U) != 0;
        zero = value == 0;
    }

    void adc(std::uint8_t operand) noexcept {
        const unsigned sum = static_cast<unsigned>(a) + operand + (carry ? 1U : 0U);
        const auto result = static_cast<std::uint8_t>(sum);
        // Signed overflow requires equal input signs and a changed result sign.
        overflow = ((a ^ operand) & 0x80) == 0 && ((a ^ result) & 0x80) != 0;
        carry = sum > 0xFFU;
        a = result;
        set_nz(a);
    }

    bool operator==(const Cpu&) const = default;
};

enum class Stop { Stopped, BudgetExhausted };

struct Execution {
    Stop reason;
    std::uint32_t instructions;
};

}  // namespace ebn::cpu

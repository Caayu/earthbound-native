#include "core/series.hpp"

#include <catch2/catch_test_macros.hpp>

namespace ebn::cpu {

Execution run_add(Cpu&, Memory&, std::uint32_t) noexcept;
Execution run_branch(Cpu&, Memory&, std::uint32_t) noexcept;
Execution run_spin(Cpu&, Memory&, std::uint32_t) noexcept;

TEST_CASE("Translated series matches the complete reference state and RAM") {
    Memory ram{};
    ram.fill(0xCD);
    ram[0x2000] = 7;
    Memory expected = ram;
    expected[0x2106] = 7;
    expected[0x2105] = 14;
    expected[0x2104] = 21;
    expected[0x2103] = 28;
    expected[0x2102] = 35;
    expected[0x2101] = 42;

    Cpu cpu{0xFF, 0xAA, 0x55, 0, true, true, true, true};
    const Execution result = run_series(cpu, ram, 34);
    REQUIRE(result.reason == Stop::Stopped);
    REQUIRE(result.instructions == 34);
    const Cpu reference{42, 0, 0x55, 0x8012, false, false, false, false};
    REQUIRE(cpu == reference);
    REQUIRE((ram == expected));
}

TEST_CASE("Translated ADC matches signed and unsigned arithmetic for every input") {
    Memory ram{};
    for (int a = 0; a < 256; ++a) {
        for (int b = 0; b < 256; ++b) {
            ram[0xFFFF] = static_cast<std::uint8_t>(b);
            for (int c = 0; c < 2; ++c) {
                const int sum = a + b + c;
                const int signed_sum = (a < 128 ? a : a - 256) + (b < 128 ? b : b - 256) + c;
                const int byte = sum % 256;
                const Cpu expected{static_cast<std::uint8_t>(byte), 1, 2, 0x8004,
                    byte >= 128, signed_sum < -128 || signed_sum > 127, byte == 0, sum >= 256};
                Cpu cpu{static_cast<std::uint8_t>(a), 1, 2, 0, true, true, true, c != 0};
                const Execution result = run_add(cpu, ram, 2);
                if (cpu != expected || result.reason != Stop::Stopped || result.instructions != 2) {
                    CAPTURE(a, b, c);
                    FAIL("ADC or STP state mismatch");
                }
            }
        }
    }
    SUCCEED("All 131072 ADC inputs matched");
}

TEST_CASE("Forward BNE selects the load and DEX wraps before the indexed store") {
    for (bool zero : {false, true}) {
        Memory ram{};
        Cpu cpu{9, 0, 1, 0, false, true, zero, true};
        const Execution result = run_branch(cpu, ram, 5);
        REQUIRE(result.reason == Stop::Stopped);
        REQUIRE(result.instructions == (zero ? 5U : 4U));
        const std::uint8_t value = zero ? 0x80 : 9;
        const Cpu expected{value, 255, 1, 0x8009, true, true, false, true};
        REQUIRE(cpu == expected);
        REQUIRE(ram[0xFFFF] == value);
    }
}

TEST_CASE("Instruction limits stop before side effects and include back edges") {
    Memory ram{};
    Cpu cpu{};
    cpu.a = 9;
    auto result = run_series(cpu, ram, 0);
    REQUIRE(result.reason == Stop::BudgetExhausted);
    REQUIRE(result.instructions == 0);
    REQUIRE(cpu.pc == 0x8000);
    REQUIRE(cpu.a == 9);

    result = run_spin(cpu, ram, 1000);
    REQUIRE(result.reason == Stop::BudgetExhausted);
    REQUIRE(result.instructions == 1000);
    REQUIRE(cpu.pc == 0x8000);

    ram[0x2000] = 128;
    result = run_series(cpu, ram, 4);
    REQUIRE(result.reason == Stop::BudgetExhausted);
    REQUIRE(cpu.pc == 0x8008);
    REQUIRE(cpu.negative);
    REQUIRE(ram[0x2106] == 0);
    result = run_series(cpu, ram, 33);
    REQUIRE(result.reason == Stop::BudgetExhausted);
    REQUIRE(cpu.pc == 0x8011);
    REQUIRE(cpu.a == 0);
    REQUIRE(cpu.zero);
    REQUIRE(cpu.overflow);
    REQUIRE(cpu.carry);
    REQUIRE_FALSE(cpu.negative);
}

}  // namespace ebn::cpu

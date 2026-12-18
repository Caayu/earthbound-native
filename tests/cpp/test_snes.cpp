#include "snes/runtime.hpp"
#include "core/clock.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <initializer_list>
#include <stdexcept>
#include <vector>

namespace {
using namespace ebn;
using Bytes = std::vector<std::uint8_t>;

// Original test cartridges. The 65C816 starts in emulation mode at $00:8000.
Bytes cartridge(std::initializer_list<std::uint8_t> code, bool hirom = false) {
    const std::size_t size = hirom ? 65536 : 32768;
    Bytes rom(size);
    std::copy(code.begin(), code.end(), rom.data() + size - 32768);
    rom[size - 43] = hirom ? 0x21 : 0x20;
    rom[size - 41] = hirom ? 6 : 5;
    rom[size - 3] = 0x80;
    return rom;
}

TEST_CASE("65C816 reads controller B over the serial port and writes CGRAM") {
    const auto rom = cartridge({
        0x78,                           // SEI
        0xa9, 15, 0x8d, 0, 0x21,       // display on
        0xa9, 1, 0x8d, 0x16, 0x40,     // strobe $4016
        0x9c, 0x16, 0x40,
        0xad, 0x16, 0x40, 0x29, 1,     // isolate B
        0xf0, 2, 0xa9, 31,             // pressed -> red
        0x9c, 0x21, 0x21,
        0x8d, 0x22, 0x21,
        0x9c, 0x22, 0x21,
        0x4c, 6, 0x80,
    });
    SnesRuntime snes(rom);
    snes.run_frame(0);
    CHECK(snes.video().get_pixel(0, 0) == pack_argb(0, 0, 0));
    snes.run_frame(1);
    CHECK(snes.video().get_pixel(255, 223) == pack_argb(255, 0, 0));
    snes.run_frame(2);
    CHECK(snes.video().get_pixel(511, 447) == pack_argb(0, 0, 0));
    snes.reset();
    snes.run_frame(1);
    CHECK(snes.video().get_pixel(100, 100) == pack_argb(255, 0, 0));
}

TEST_CASE("PAL HiROM with copier prefix uses overscan and region-specific pacing") {
    auto rom = cartridge({
        0xa9, 4, 0x8d, 0x33, 0x21,     // SETINI overscan
        0x9c, 0x21, 0x21,
        0x9c, 0x22, 0x21,
        0xa9, 0x7c, 0x8d, 0x22, 0x21, // blue
        0xa9, 15, 0x8d, 0, 0x21, 0xdb,
    }, true);
    rom[0xffd9] = 2;
    rom.insert(rom.begin(), 512, 0xff);
    SnesRuntime snes(rom);
    snes.run_frame(0);
    CHECK(snes.logical_size().height == 239);
    CHECK(snes.video().get_pixel(511, 477) == pack_argb(0, 0, 255));
    CHECK(snes.audio().size() == 1918);
    FrameClock clock({snes.period_ns()});
    clock.reset(0);
    for (int i = 1; i <= 144; ++i) {
        (void)clock.advance(i * kNanosecondsPerSecond / 144);
    }
    CHECK(clock.total_steps() == 50);
}

TEST_CASE("SPC upload and execution signal the main CPU through port 2") {
    auto rom = cartridge({});
    Bytes code;
    const auto send = [&code](std::uint8_t port, std::uint8_t value) {
        code.insert(code.end(), {0xa9, value, 0x8d, port, 0x21});
        if (port == 0x40) {
            code.insert(code.end(), {0xcd, 0x40, 0x21, 0xd0, 0xfb}); // wait for echo
        }
    };
    send(0x42, 0);
    send(0x43, 2);
    send(0x41, 1);
    send(0x40, 0xcc);
    // Enable DSP voice zero with built-in noise and direct gain. No sample data.
    Bytes spc;
    const auto dsp = [&spc](std::uint8_t reg, std::uint8_t value) {
        spc.insert(spc.end(), {0x8f, reg, 0xf2, 0x8f, value, 0xf3});
    };
    dsp(0x6c, 0x3f);
    dsp(0x0c, 64);
    dsp(0x1c, 64);
    dsp(0x00, 64);
    dsp(0x01, 64);
    dsp(0x05, 0);
    dsp(0x07, 64);
    dsp(0x3d, 1);
    dsp(0x4c, 1);
    spc.insert(spc.end(), {0x8f, 31, 0xf6, 0x2f, 0xfe}); // MOV $F6,#31 then BRA
    std::uint8_t index = 0;
    SECTION("write data then token separately") {
        for (const auto byte : spc) {
            send(0x41, byte);
            send(0x40, index++);
        }
    }
    SECTION("write token and data together with a 16-bit STA") {
        code.insert(code.end(), {0x18, 0xfb}); // CLC, XCE to native mode
        for (const auto byte : spc) {
            code.insert(code.end(), {
                0xc2, 0x20, 0xa9, index++, byte, // REP #$20, LDA #data:token
                0x8d, 0x40, 0x21, 0xe2, 0x20,    // STA $2140, SEP #$20
                0xcd, 0x40, 0x21, 0xd0, 0xfb,    // wait for token echo
            });
        }
    }
    send(0x41, 0);
    send(0x40, static_cast<std::uint8_t>(index + 2));
    code.insert(code.end(), {0xad, 0x42, 0x21, 0xc9, 31, 0xd0, 0xf9});
    send(0x21, 0);
    send(0x22, 31);
    send(0x22, 0);
    send(0, 15);
    code.push_back(0xdb);
    std::copy(code.begin(), code.end(), rom.begin());
    SnesRuntime snes(rom);
    snes.run_frame(0);
    CHECK(snes.video().get_pixel(300, 400) == pack_argb(255, 0, 0));
    CHECK(snes.period_ns() == kNtscStepNs);
    CHECK(snes.audio().size() == 1596);
    CHECK(std::any_of(snes.audio().begin(), snes.audio().end(), [](auto v) { return v != 0; }));
}

TEST_CASE("ExHiROM resets in the high half of a mirrored six MiB cartridge") {
    const auto hi = cartridge({0xa9, 15, 0x8d, 0, 0x21, 0x9c, 0x21, 0x21,
                               0xa9, 31, 0x8d, 0x22, 0x21, 0x9c, 0x22, 0x21, 0xdb}, true);
    Bytes rom(6 * 1024 * 1024);
    std::copy(hi.begin(), hi.end(), rom.begin() + 0x400000);
    rom[0x40ffd5] = 0x35;
    rom[0x40ffd7] = 13;
    SnesRuntime snes(rom);
    snes.run_frame(0);
    CHECK(snes.video().get_pixel(0, 200) == pack_argb(255, 0, 0));
}

TEST_CASE("Reject truncated, unmapped, oversized and special-chip cartridges") {
    CHECK_THROWS_AS(SnesRuntime(Bytes(513)), std::invalid_argument);
    CHECK_THROWS_AS(SnesRuntime(Bytes(32768)), std::invalid_argument);
    CHECK_THROWS_AS(SnesRuntime(Bytes(0x808000)), std::invalid_argument);
    auto rom = cartridge({0xdb});
    rom[0x7fd6] = 0x13;
    CHECK_THROWS_AS(SnesRuntime{rom}, std::invalid_argument);
    rom[0x7fd6] = 1;
    rom[0x7fd8] = 255;
    CHECK_THROWS_AS(SnesRuntime{rom}, std::invalid_argument);
}

}  // namespace

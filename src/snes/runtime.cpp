#include "snes/runtime.hpp"

extern "C" {
#include <snes.h>
}

#include <algorithm>
#include <bit>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace ebn {
namespace {

constexpr std::size_t bank = 0x8000;
constexpr std::size_t prefix = 512;
constexpr std::size_t max_size = 8 * 1024 * 1024;

struct Mapping {
    std::size_t header;
    int type;
    std::uint8_t mode;
};

Mapping detect(std::span<const std::uint8_t> rom) {
    // Prefer a matching checksum pair when more than one header is plausible.
    // Original homebrew may leave the checksum fields unset.
    constexpr Mapping maps[] = {{0x40ffc0, 3, 0x25}, {0xffc0, 2, 0x21}, {0x7fc0, 1, 0x20}};
    Mapping selected{};
    int best = -1;
    for (const auto map : maps) {
        if (rom.size() < map.header + 64 || (rom.size() > max_size / 2 && map.type != 3)) {
            continue;
        }
        const auto h = rom.subspan(map.header, 64);
        if ((h[0x15] & 0xef) != map.mode || h[0x3d] < 0x80) {
            continue;
        }
        const bool paired = (h[28] ^ h[30]) == 255 && (h[29] ^ h[31]) == 255;
        const int score = (paired ? 2 : 0) + (h[23] >= 5 && h[23] <= 13 ? 1 : 0);
        if (score > best) {
            best = score;
            selected = map;
        }
    }
    if (best < 0) {
        throw std::invalid_argument("No supported LoROM, HiROM or ExHiROM header and reset vector.");
    }
    return selected;
}

}  // namespace

SnesRuntime SnesRuntime::open(const std::filesystem::path& path) {
    auto extension = path.extension().u8string();
    for (auto& ch : extension) {
        if (ch >= u8'A' && ch <= u8'Z') {
            ch = static_cast<char8_t>(ch + 32);
        }
    }
    if (extension != u8".sfc" && extension != u8".smc") {
        throw std::invalid_argument("Choose an uncompressed .sfc or .smc file.");
    }
    std::error_code ec;
    if (!std::filesystem::is_regular_file(path, ec)) {
        throw std::invalid_argument("Choose a readable local cartridge file.");
    }
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    const std::streamoff length = input.tellg();
    if (length < static_cast<std::streamoff>(bank) ||
        length > static_cast<std::streamoff>(max_size + prefix)) {
        throw std::invalid_argument("Unreadable file or unsupported cartridge size (32 KiB to 8 MiB).");
    }
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(length));
    input.seekg(0);
    if (!input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(length))) {
        throw std::runtime_error("Cannot read the entire cartridge.");
    }
    return SnesRuntime(bytes);
}

SnesRuntime::SnesRuntime(std::span<const std::uint8_t> image)
    : system_(snes_init(), snes_free) {
    if (image.size() % bank == prefix) {
        image = image.subspan(prefix);
    }
    if (image.empty() || image.size() > max_size || image.size() % bank != 0) {
        throw std::invalid_argument("Expected whole 32 KiB banks with an optional 512-byte header.");
    }
    const auto mapping = detect(image);
    const auto h = image.subspan(mapping.header, 64);
    if (h[0x16] > 2 || h[0x18] > 9 || h[0x17] > 13) {
        throw std::invalid_argument("Unsupported cartridge chip or memory size.");
    }
    const int ram = h[0x16] != 0 && h[0x18] != 0 ? 1024 << h[0x18] : 0;
    // The core masks addresses, so mirror the last populated range to a power of two.
    std::vector<std::uint8_t> mapped(std::bit_ceil(image.size()));
    std::copy(image.begin(), image.end(), mapped.begin());
    for (auto filled = image.size(); filled < mapped.size();) {
        const auto chunk = filled & (~filled + 1U);
        std::copy_n(mapped.data() + filled - chunk, chunk, mapped.data() + filled);
        filled += chunk;
    }
    cart_load(system_->cart, mapping.type, mapped.data(), static_cast<int>(mapped.size()), ram);
    const auto region = h[0x19];
    system_->palTiming = (region >= 2 && region <= 12) || region == 0x11;
    reset();
}

void SnesRuntime::reset() {
    snes_reset(system_.get(), true);
    ppu_setPixelOutputFormat(system_->ppu, ppu_pixelOutputFormatXBGR);
    video_.clear(pack_argb(0, 0, 0));
    sample_count_ = 0;
    sample_fraction_ = 0;
}

Nanoseconds SnesRuntime::period_ns() const noexcept {
    return system_->palTiming ? 19'997'209LL : kNtscStepNs;
}

Size2i SnesRuntime::logical_size() const noexcept {
    return {256, system_->ppu->frameOverscan ? 239 : 224};
}

void SnesRuntime::run_frame(std::uint16_t buttons) {
    system_->input1->currentState = buttons & 0x0fffU;
    snes_runFrame(system_.get());

    // Each line has two horizontal samples per dot. Weave interlaced fields,
    // duplicate progressive lines and leave integer scaling to Classic.
    const auto& ppu = *system_->ppu;
    const int height = logical_size().height * 2;
    if (video_.height() != height) {
        video_ = Framebuffer({512, height});
    }
    auto* dest = video_.pixels().data();
    for (int y = 0; y < height; ++y) {
        const int field = ppu.frameInterlace ? y % 2 : (ppu.evenFrame ? 0 : 1);
        const auto* src = ppu.pixelBuffer + (y / 2 + field * 239) * 2048;
        for (int x = 0; x < 512; ++x, src += 4) {
            *dest++ = pack_argb(src[2], src[1], src[0]);
        }
    }
    sample_fraction_ += sample_rate * period_ns();
    const auto frames = static_cast<int>(sample_fraction_ / kNanosecondsPerSecond);
    sample_fraction_ %= kNanosecondsPerSecond;
    dsp_getSamples(system_->apu->dsp, samples_.data(), frames);
    sample_count_ = static_cast<std::size_t>(frames) * 2;
}

}  // namespace ebn

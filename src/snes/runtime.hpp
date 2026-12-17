#pragma once

#include "presentation/framebuffer.hpp"

#include <array>
#include <filesystem>
#include <memory>
#include <span>

struct Snes;

namespace ebn {

// One local cartridge. No saves, snapshots or file writes.
class SnesRuntime {
public:
    explicit SnesRuntime(std::span<const std::uint8_t> image);
    [[nodiscard]] static SnesRuntime open(const std::filesystem::path& path);

    void reset();
    // Serial joypad order, B in bit 0 through R in bit 11.
    void run_frame(std::uint16_t buttons);
    [[nodiscard]] Nanoseconds period_ns() const noexcept;
    [[nodiscard]] Size2i logical_size() const noexcept;
    [[nodiscard]] const Framebuffer& video() const noexcept { return video_; }
    [[nodiscard]] std::span<const std::int16_t> audio() const noexcept {
        return {samples_.data(), sample_count_};
    }

    static constexpr int sample_rate = 48'000;

private:
    std::unique_ptr<Snes, void (*)(Snes*)> system_;
    Framebuffer video_{{512, 448}};
    std::array<std::int16_t, 1920> samples_{};
    std::size_t sample_count_{};
    Nanoseconds sample_fraction_{};
};

}  // namespace ebn

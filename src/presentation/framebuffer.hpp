#pragma once

#include "core/types.hpp"

#include <cstdint>
#include <span>
#include <vector>

namespace ebn {

// Owning 32-bit ARGB8888 (0xAARRGGBB) software framebuffer.
class Framebuffer {
public:
    explicit Framebuffer(Size2i size = kFramebufferSize);

    void clear(Argb32 color) noexcept;
    void set_pixel(std::int32_t x, std::int32_t y, Argb32 color) noexcept;
    [[nodiscard]] Argb32 get_pixel(std::int32_t x, std::int32_t y) const noexcept;

    void fill_rect(RectI rect, Argb32 color) noexcept;
    void draw_hline(std::int32_t x, std::int32_t y, std::int32_t length, Argb32 color) noexcept;
    void draw_vline(std::int32_t x, std::int32_t y, std::int32_t length, Argb32 color) noexcept;
    void draw_rect_outline(RectI rect, Argb32 color) noexcept;

    [[nodiscard]] Size2i size() const noexcept { return size_; }
    [[nodiscard]] std::int32_t width() const noexcept { return size_.width; }
    [[nodiscard]] std::int32_t height() const noexcept { return size_.height; }
    [[nodiscard]] std::int32_t pitch_bytes() const noexcept {
        return size_.width * static_cast<std::int32_t>(sizeof(Argb32));
    }

    [[nodiscard]] std::span<const Argb32> pixels() const noexcept { return pixels_; }
    [[nodiscard]] std::span<Argb32> pixels() noexcept { return pixels_; }

private:
    Size2i size_{};
    std::vector<Argb32> pixels_{};
};

}  // namespace ebn

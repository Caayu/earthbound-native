#include "presentation/framebuffer.hpp"

#include <algorithm>
#include <cstddef>

namespace ebn {

Framebuffer::Framebuffer(Size2i size) {
    if (!size.is_valid()) {
        return;
    }
    size_ = size;
    const std::size_t count =
        static_cast<std::size_t>(size_.width) * static_cast<std::size_t>(size_.height);
    pixels_.assign(count, pack_argb(0, 0, 0));
}

void Framebuffer::clear(Argb32 color) noexcept {
    std::fill(pixels_.begin(), pixels_.end(), color);
}

void Framebuffer::set_pixel(std::int32_t x, std::int32_t y, Argb32 color) noexcept {
    if (x < 0 || y < 0 || x >= size_.width || y >= size_.height) {
        return;
    }
    const std::size_t index =
        static_cast<std::size_t>(y) * static_cast<std::size_t>(size_.width) +
        static_cast<std::size_t>(x);
    pixels_[index] = color;
}

Argb32 Framebuffer::get_pixel(std::int32_t x, std::int32_t y) const noexcept {
    if (x < 0 || y < 0 || x >= size_.width || y >= size_.height) {
        return 0U;
    }
    const std::size_t index =
        static_cast<std::size_t>(y) * static_cast<std::size_t>(size_.width) +
        static_cast<std::size_t>(x);
    return pixels_[index];
}

void Framebuffer::fill_rect(RectI rect, Argb32 color) noexcept {
    if (rect.is_empty() || !size_.is_valid()) {
        return;
    }
    const std::int32_t x0 = std::clamp(rect.x, 0, size_.width);
    const std::int32_t y0 = std::clamp(rect.y, 0, size_.height);
    const std::int32_t x1 = std::clamp(rect.right(), 0, size_.width);
    const std::int32_t y1 = std::clamp(rect.bottom(), 0, size_.height);
    if (x0 >= x1 || y0 >= y1) {
        return;
    }
    for (std::int32_t y = y0; y < y1; ++y) {
        const std::size_t row =
            static_cast<std::size_t>(y) * static_cast<std::size_t>(size_.width);
        std::fill_n(
            pixels_.begin() + static_cast<std::ptrdiff_t>(row + static_cast<std::size_t>(x0)),
            static_cast<std::ptrdiff_t>(x1 - x0),
            color);
    }
}

void Framebuffer::draw_hline(
    std::int32_t x,
    std::int32_t y,
    std::int32_t length,
    Argb32 color) noexcept {
    if (length <= 0) {
        return;
    }
    fill_rect(RectI{x, y, length, 1}, color);
}

void Framebuffer::draw_vline(
    std::int32_t x,
    std::int32_t y,
    std::int32_t length,
    Argb32 color) noexcept {
    if (length <= 0) {
        return;
    }
    fill_rect(RectI{x, y, 1, length}, color);
}

void Framebuffer::draw_rect_outline(RectI rect, Argb32 color) noexcept {
    if (rect.is_empty()) {
        return;
    }
    draw_hline(rect.x, rect.y, rect.width, color);
    if (rect.height > 1) {
        draw_hline(rect.x, rect.bottom() - 1, rect.width, color);
    }
    if (rect.height > 2) {
        draw_vline(rect.x, rect.y + 1, rect.height - 2, color);
        if (rect.width > 1) {
            draw_vline(rect.right() - 1, rect.y + 1, rect.height - 2, color);
        }
    }
}

}  // namespace ebn

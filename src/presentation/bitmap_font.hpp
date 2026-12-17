#pragma once

#include "core/types.hpp"
#include "presentation/framebuffer.hpp"

#include <cstdint>
#include <string_view>

namespace ebn {

inline constexpr std::int32_t kGlyphWidth = 5;
inline constexpr std::int32_t kGlyphHeight = 7;
inline constexpr std::int32_t kGlyphAdvance = 6;

// Renders original 5x7 uppercase ASCII bitmap text using exact integer scaling.
void draw_text(
    Framebuffer& fb,
    std::int32_t x,
    std::int32_t y,
    std::string_view text,
    Argb32 color,
    std::int32_t scale = 1) noexcept;

[[nodiscard]] constexpr std::int32_t measure_text_width(
    std::string_view text,
    std::int32_t scale = 1) noexcept {
    if (text.empty() || scale <= 0) {
        return 0;
    }
    const std::int32_t count = static_cast<std::int32_t>(text.size());
    return (count * kGlyphAdvance - 1) * scale;
}

}  // namespace ebn

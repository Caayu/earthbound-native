#pragma once

#include "core/types.hpp"

#include <cstdint>
#include <optional>

namespace ebn {

enum class AspectMode : std::uint8_t {
    Square1x1,
    Par8x7,
};

[[nodiscard]] constexpr const char* aspect_mode_label(AspectMode mode) noexcept {
    switch (mode) {
        case AspectMode::Square1x1:
            return "1:1";
        case AspectMode::Par8x7:
            return "8:7";
    }
    return "1:1";
}

struct ViewportLayout {
    Size2i source{};
    Size2i output{};
    RectI dest{};
    // Largest fitting integer scale factor (vertical factor under Par8x7); 0 if downscaled/invalid.
    std::int32_t scale{0};
    AspectMode aspect{AspectMode::Square1x1};
    // True when dest.width == source.width * scale and dest.height == source.height * scale (scale >= 1).
    bool integer_exact{false};
    // True when the output drawable is smaller than 1x source and falls back to centered fit.
    bool downscaled{false};

    [[nodiscard]] constexpr bool operator==(const ViewportLayout&) const noexcept = default;
};

[[nodiscard]] ViewportLayout compute_viewport(
    Size2i source,
    Size2i output,
    AspectMode aspect = AspectMode::Square1x1) noexcept;

// Converts a logical window coordinate into a physical drawable pixel coordinate.
[[nodiscard]] Point2i window_to_drawable(
    Point2f logical_pos,
    Size2i window_size,
    Size2i drawable_size) noexcept;

// Maps a physical drawable pixel into the logical framebuffer, or nullopt inside margins.
[[nodiscard]] std::optional<Point2i> drawable_to_framebuffer(
    Point2i drawable_pos,
    const ViewportLayout& layout) noexcept;

// Returns the physical drawable pixel rectangle occupied by a single framebuffer texel.
[[nodiscard]] RectI framebuffer_to_drawable_rect(
    Point2i fb_pos,
    const ViewportLayout& layout) noexcept;

// Returns relative DAR error |actual - ideal| / ideal (0.0 for empty/invalid layouts).
[[nodiscard]] double aspect_ratio_error(const ViewportLayout& layout) noexcept;

}  // namespace ebn

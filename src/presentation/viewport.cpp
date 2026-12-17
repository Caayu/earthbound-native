#include "presentation/viewport.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace ebn {
namespace {

constexpr std::int64_t kParNum = 8;
constexpr std::int64_t kParDen = 7;

constexpr std::int64_t rounded_par_width(std::int64_t src_w, std::int64_t scale_y) noexcept {
    return (src_w * scale_y * kParNum + (kParDen / 2)) / kParDen;
}

RectI center_rect(Size2i output, std::int32_t w, std::int32_t h) noexcept {
    return RectI{
        (output.width - w) / 2,
        (output.height - h) / 2,
        w,
        h,
    };
}

}  // namespace

ViewportLayout compute_viewport(Size2i source, Size2i output, AspectMode aspect) noexcept {
    ViewportLayout layout{};
    layout.source = source;
    layout.output = output;
    layout.aspect = aspect;

    if (!source.is_valid() || !output.is_valid()) {
        return layout;
    }

    const std::int64_t sw = source.width;
    const std::int64_t sh = source.height;
    const std::int64_t ow = output.width;
    const std::int64_t oh = output.height;

    std::int64_t scale = 0;
    std::int64_t dest_w = 0;
    std::int64_t dest_h = 0;

    if (aspect == AspectMode::Square1x1) {
        scale = std::min(ow / sw, oh / sh);
        if (scale >= 1) {
            dest_w = sw * scale;
            dest_h = sh * scale;
            layout.scale = static_cast<std::int32_t>(scale);
            layout.integer_exact = true;
            layout.dest = center_rect(
                output,
                static_cast<std::int32_t>(dest_w),
                static_cast<std::int32_t>(dest_h));
            return layout;
        }
    } else {
        const std::int64_t max_sy_h = oh / sh;
        const std::int64_t max_sy_w = (ow * kParDen) / (sw * kParNum);
        scale = std::min(max_sy_h, max_sy_w);
        while (scale < max_sy_h && rounded_par_width(sw, scale + 1) <= ow) {
            ++scale;
        }
        while (scale > 0 && rounded_par_width(sw, scale) > ow) {
            --scale;
        }
        if (scale >= 1) {
            dest_w = rounded_par_width(sw, scale);
            dest_h = sh * scale;
            layout.scale = static_cast<std::int32_t>(scale);
            layout.integer_exact = (dest_w == sw * scale && dest_h == sh * scale);
            layout.dest = center_rect(
                output,
                static_cast<std::int32_t>(dest_w),
                static_cast<std::int32_t>(dest_h));
            return layout;
        }
    }

    // Output is smaller than 1x source: fall back to centered aspect-preserving fit.
    const std::int64_t aw = (aspect == AspectMode::Par8x7) ? (sw * kParNum) : sw;
    const std::int64_t ah = (aspect == AspectMode::Par8x7) ? (sh * kParDen) : sh;

    if (ow * ah <= oh * aw) {
        dest_w = ow;
        dest_h = std::clamp((ow * ah + aw / 2) / aw, std::int64_t{1}, oh);
    } else {
        dest_h = oh;
        dest_w = std::clamp((oh * aw + ah / 2) / ah, std::int64_t{1}, ow);
    }

    layout.scale = 0;
    layout.integer_exact = false;
    layout.downscaled = true;
    layout.dest = center_rect(
        output,
        static_cast<std::int32_t>(dest_w),
        static_cast<std::int32_t>(dest_h));
    return layout;
}

Point2i window_to_drawable(
    Point2f logical_pos,
    Size2i window_size,
    Size2i drawable_size) noexcept {
    if (!window_size.is_valid() || !drawable_size.is_valid()) {
        return {};
    }

    const double sx = static_cast<double>(drawable_size.width) /
                      static_cast<double>(window_size.width);
    const double sy = static_cast<double>(drawable_size.height) /
                      static_cast<double>(window_size.height);
    return Point2i{
        static_cast<std::int32_t>(std::floor(logical_pos.x * sx)),
        static_cast<std::int32_t>(std::floor(logical_pos.y * sy)),
    };
}

std::optional<Point2i> drawable_to_framebuffer(
    Point2i drawable_pos,
    const ViewportLayout& layout) noexcept {
    if (!layout.source.is_valid() || !layout.dest.contains(drawable_pos)) {
        return std::nullopt;
    }

    const std::int64_t rel_x = static_cast<std::int64_t>(drawable_pos.x - layout.dest.x);
    const std::int64_t rel_y = static_cast<std::int64_t>(drawable_pos.y - layout.dest.y);
    const std::int64_t fx = (rel_x * layout.source.width) / layout.dest.width;
    const std::int64_t fy = (rel_y * layout.source.height) / layout.dest.height;

    return Point2i{
        static_cast<std::int32_t>(
            std::clamp(fx, std::int64_t{0}, static_cast<std::int64_t>(layout.source.width - 1))),
        static_cast<std::int32_t>(
            std::clamp(fy, std::int64_t{0}, static_cast<std::int64_t>(layout.source.height - 1))),
    };
}

RectI framebuffer_to_drawable_rect(
    Point2i fb_pos,
    const ViewportLayout& layout) noexcept {
    if (!layout.source.is_valid() || layout.dest.is_empty()) {
        return {};
    }
    if (fb_pos.x < 0 || fb_pos.y < 0 ||
        fb_pos.x >= layout.source.width || fb_pos.y >= layout.source.height) {
        return {};
    }

    const std::int64_t sw = layout.source.width;
    const std::int64_t sh = layout.source.height;
    const std::int64_t dw = layout.dest.width;
    const std::int64_t dh = layout.dest.height;

    // Ceiling division gives the exact preimage of floor(rel * src / dst) == fb_pos.
    const std::int64_t x0 = layout.dest.x + (static_cast<std::int64_t>(fb_pos.x) * dw + sw - 1) / sw;
    const std::int64_t x1 = layout.dest.x + (static_cast<std::int64_t>(fb_pos.x + 1) * dw + sw - 1) / sw;
    const std::int64_t y0 = layout.dest.y + (static_cast<std::int64_t>(fb_pos.y) * dh + sh - 1) / sh;
    const std::int64_t y1 = layout.dest.y + (static_cast<std::int64_t>(fb_pos.y + 1) * dh + sh - 1) / sh;

    const std::int64_t cx0 = std::min<std::int64_t>(x0, static_cast<std::int64_t>(layout.dest.right()) - 1);
    const std::int64_t cy0 = std::min<std::int64_t>(y0, static_cast<std::int64_t>(layout.dest.bottom()) - 1);
    return RectI{
        static_cast<std::int32_t>(cx0),
        static_cast<std::int32_t>(cy0),
        static_cast<std::int32_t>(std::max<std::int64_t>(1, x1 - cx0)),
        static_cast<std::int32_t>(std::max<std::int64_t>(1, y1 - cy0)),
    };
}

double aspect_ratio_error(const ViewportLayout& layout) noexcept {
    if (!layout.source.is_valid() || layout.dest.is_empty()) {
        return 0.0;
    }
    const double sw = static_cast<double>(layout.source.width);
    const double sh = static_cast<double>(layout.source.height);
    const double ideal =
        (layout.aspect == AspectMode::Par8x7) ? ((sw * 8.0) / (sh * 7.0)) : (sw / sh);
    const double actual =
        static_cast<double>(layout.dest.width) / static_cast<double>(layout.dest.height);
    return std::abs(actual - ideal) / ideal;
}

}  // namespace ebn

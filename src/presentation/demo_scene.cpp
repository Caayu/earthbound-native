#include "presentation/demo_scene.hpp"

#include "presentation/bitmap_font.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string_view>

namespace ebn {
namespace {

constexpr Argb32 kBgDark = pack_argb(14, 18, 28);
constexpr Argb32 kGridBg = pack_argb(8, 10, 16);
constexpr Argb32 kGridMinor = pack_argb(26, 34, 52);
constexpr Argb32 kGridMinorAlt = pack_argb(38, 48, 70);
constexpr Argb32 kGridMajor = pack_argb(46, 62, 92);
constexpr Argb32 kGridMajorAlt = pack_argb(120, 150, 200);
constexpr Argb32 kAxisLine = pack_argb(70, 94, 134);
constexpr Argb32 kBorderWhite = pack_argb(232, 238, 248);
constexpr Argb32 kPanelBg = pack_argb(20, 26, 40);
constexpr Argb32 kPanelEdge = pack_argb(86, 114, 158);
constexpr Argb32 kTextLight = pack_argb(236, 242, 250);
constexpr Argb32 kTextMuted = pack_argb(156, 178, 210);
constexpr Argb32 kAccentCyan = pack_argb(74, 214, 242);
constexpr Argb32 kAccentCoral = pack_argb(240, 84, 84);
constexpr Argb32 kAccentEmerald = pack_argb(72, 208, 128);
constexpr Argb32 kAccentSky = pack_argb(82, 168, 248);
constexpr Argb32 kAccentAmber = pack_argb(248, 204, 72);

constexpr std::array<Argb32, 6> kTrailColors = {
    pack_argb(200, 100, 32),
    pack_argb(172, 86, 32),
    pack_argb(144, 72, 32),
    pack_argb(116, 58, 32),
    pack_argb(88, 44, 32),
    pack_argb(60, 30, 32),
};

constexpr std::array<Argb32, 8> kColorBars = {
    pack_argb(232, 232, 232),
    pack_argb(240, 208, 64),
    pack_argb(64, 212, 224),
    pack_argb(68, 204, 108),
    pack_argb(212, 88, 216),
    pack_argb(232, 76, 76),
    pack_argb(72, 128, 236),
    pack_argb(24, 28, 40),
};

constexpr std::array<Argb32, 8> kGrayBars = {
    pack_argb(0, 0, 0),
    pack_argb(36, 36, 36),
    pack_argb(72, 72, 72),
    pack_argb(108, 108, 108),
    pack_argb(144, 144, 144),
    pack_argb(180, 180, 180),
    pack_argb(216, 216, 216),
    pack_argb(252, 252, 252),
};

constexpr std::array<Argb32, 39> kPalette = {
    kBgDark,
    kGridBg,
    kGridMinor,
    kGridMinorAlt,
    kGridMajor,
    kGridMajorAlt,
    kAxisLine,
    kBorderWhite,
    kPanelBg,
    kPanelEdge,
    kTextLight,
    kTextMuted,
    kAccentCyan,
    kAccentCoral,
    kAccentEmerald,
    kAccentSky,
    kAccentAmber,
    kTrailColors[0],
    kTrailColors[1],
    kTrailColors[2],
    kTrailColors[3],
    kTrailColors[4],
    kTrailColors[5],
    kColorBars[0],
    kColorBars[1],
    kColorBars[2],
    kColorBars[3],
    kColorBars[4],
    kColorBars[5],
    kColorBars[6],
    kColorBars[7],
    kGrayBars[0],
    kGrayBars[1],
    kGrayBars[2],
    kGrayBars[3],
    kGrayBars[4],
    kGrayBars[5],
    kGrayBars[6],
    kGrayBars[7],
};

constexpr RectI kArena{48, 52, 160, 108};
constexpr std::int32_t kMotionMinX = 12;
constexpr std::int32_t kMotionMaxX = 238;

void draw_corner_markers(Framebuffer& fb) noexcept {
    const std::int32_t w = fb.width();
    const std::int32_t h = fb.height();
    constexpr std::int32_t kLen = 10;

    fb.draw_rect_outline(RectI{0, 0, w, h}, kBorderWhite);

    fb.draw_hline(0, 0, kLen, kAccentCoral);
    fb.draw_vline(0, 0, kLen, kAccentCoral);
    fb.draw_hline(2, 2, 4, kAccentCoral);
    fb.draw_vline(2, 2, 4, kAccentCoral);

    fb.draw_hline(w - kLen, 0, kLen, kAccentEmerald);
    fb.draw_vline(w - 1, 0, kLen, kAccentEmerald);
    fb.draw_hline(w - 6, 2, 4, kAccentEmerald);
    fb.draw_vline(w - 3, 2, 4, kAccentEmerald);

    fb.draw_hline(0, h - 1, kLen, kAccentSky);
    fb.draw_vline(0, h - kLen, kLen, kAccentSky);
    fb.draw_hline(2, h - 3, 4, kAccentSky);
    fb.draw_vline(2, h - 6, 4, kAccentSky);

    fb.draw_hline(w - kLen, h - 1, kLen, kAccentAmber);
    fb.draw_vline(w - 1, h - kLen, kLen, kAccentAmber);
    fb.draw_hline(w - 6, h - 3, 4, kAccentAmber);
    fb.draw_vline(w - 3, h - 6, 4, kAccentAmber);
}

void draw_circle_outline(
    Framebuffer& fb,
    std::int32_t cx,
    std::int32_t cy,
    std::int32_t radius,
    Argb32 color) noexcept {
    std::int32_t x = radius;
    std::int32_t y = 0;
    std::int32_t err = 1 - radius;
    while (x >= y) {
        fb.set_pixel(cx + x, cy + y, color);
        fb.set_pixel(cx + y, cy + x, color);
        fb.set_pixel(cx - y, cy + x, color);
        fb.set_pixel(cx - x, cy + y, color);
        fb.set_pixel(cx - x, cy - y, color);
        fb.set_pixel(cx - y, cy - x, color);
        fb.set_pixel(cx + y, cy - x, color);
        fb.set_pixel(cx + x, cy - y, color);
        ++y;
        if (err < 0) {
            err += 2 * y + 1;
        } else {
            --x;
            err += 2 * (y - x) + 1;
        }
    }
}

void draw_checker(
    Framebuffer& fb,
    RectI rect,
    std::int32_t cell,
    Argb32 a,
    Argb32 b,
    std::int32_t phase_x = 0) noexcept {
    for (std::int32_t dy = 0; dy < rect.height; ++dy) {
        for (std::int32_t dx = 0; dx < rect.width; ++dx) {
            const std::int32_t sx = dx + phase_x;
            const bool alt = (((sx / cell) + (dy / cell)) & 1) != 0;
            fb.set_pixel(rect.x + dx, rect.y + dy, alt ? b : a);
        }
    }
}

void draw_diamond(Framebuffer& fb, Point2i center, std::int32_t radius, Argb32 color) noexcept {
    for (std::int32_t dy = -radius; dy <= radius; ++dy) {
        const std::int32_t span = radius - (dy < 0 ? -dy : dy);
        fb.draw_hline(center.x - span, center.y + dy, span * 2 + 1, color);
    }
}

void draw_crosshair(Framebuffer& fb, Point2i pos, Argb32 color) noexcept {
    fb.draw_hline(pos.x - 4, pos.y, 3, color);
    fb.draw_hline(pos.x + 2, pos.y, 3, color);
    fb.draw_vline(pos.x, pos.y - 4, 3, color);
    fb.draw_vline(pos.x, pos.y + 2, 3, color);
    fb.set_pixel(pos.x, pos.y, kBorderWhite);
}

SceneKind next_scene_kind(SceneKind current) noexcept {
    switch (current) {
        case SceneKind::Calibration:
            return SceneKind::Grid;
        case SceneKind::Grid:
            return SceneKind::Motion;
        case SceneKind::Motion:
            return SceneKind::Native;
        case SceneKind::Native:
            return SceneKind::Calibration;
    }
    return SceneKind::Calibration;
}

}  // namespace

std::span<const Argb32> scene_palette() noexcept {
    return kPalette;
}

DemoScene::DemoScene() noexcept {
    reset();
}

void DemoScene::reset() noexcept {
    paused_ = false;
    tick_count_ = 0;
    cursor_ = Point2i{128, 106};
    beacon_ = Point2i{92, 92};
    beacon_vx_ = 1;
    beacon_vy_ = 1;
    trail_.fill(beacon_);
}

std::int32_t DemoScene::motion_bar_x() const noexcept {
    constexpr std::uint64_t kSpan = static_cast<std::uint64_t>(kMotionMaxX - kMotionMinX);
    constexpr std::uint64_t kPeriod = kSpan * 2U;
    const std::uint64_t phase = (tick_count_ * 2U) % kPeriod;
    if (phase <= kSpan) {
        return kMotionMinX + static_cast<std::int32_t>(phase);
    }
    return kMotionMaxX - static_cast<std::int32_t>(phase - kSpan);
}

void DemoScene::update(const DemoInput& input) noexcept {
    if (input.toggle_scene_pressed) {
        scene_ = next_scene_kind(scene_);
    }
    if (input.pause_pressed) {
        paused_ = !paused_;
    }
    if (input.reset_pressed) {
        reset();
    }
    pointer_fb_ = input.pointer_fb;

    const std::int32_t move_x = (input.right ? 1 : 0) - (input.left ? 1 : 0);
    const std::int32_t move_y = (input.down ? 1 : 0) - (input.up ? 1 : 0);
    cursor_.x = std::clamp(cursor_.x + move_x, 4, kFramebufferWidth - 5);
    cursor_.y = std::clamp(cursor_.y + move_y, 4, kFramebufferHeight - 5);

    if (paused_) {
        return;
    }

    ++tick_count_;
    for (std::size_t i = trail_.size() - 1; i > 0; --i) {
        trail_[i] = trail_[i - 1];
    }
    trail_[0] = beacon_;

    constexpr std::int32_t kMargin = 6;
    beacon_.x += beacon_vx_;
    beacon_.y += beacon_vy_;

    if (beacon_.x <= kArena.x + kMargin) {
        beacon_.x = kArena.x + kMargin;
        beacon_vx_ = 1;
    } else if (beacon_.x >= kArena.right() - 1 - kMargin) {
        beacon_.x = kArena.right() - 1 - kMargin;
        beacon_vx_ = -1;
    }

    if (beacon_.y <= kArena.y + kMargin) {
        beacon_.y = kArena.y + kMargin;
        beacon_vy_ = 1;
    } else if (beacon_.y >= kArena.bottom() - 1 - kMargin) {
        beacon_.y = kArena.bottom() - 1 - kMargin;
        beacon_vy_ = -1;
    }
}

void DemoScene::render(Framebuffer& fb) const noexcept {
    if (!fb.size().is_valid()) {
        return;
    }
    switch (scene_) {
        case SceneKind::Calibration:
            render_calibration(fb);
            break;
        case SceneKind::Grid:
            render_grid(fb);
            break;
        case SceneKind::Motion:
            render_motion(fb);
            break;
        case SceneKind::Native:
            render_native(fb);
            break;
    }
}

void DemoScene::render_native(Framebuffer& fb) const noexcept {
    const auto& state = series_.cpu;
    const bool match = series_.matches_reference();
    fb.clear(kGridBg);
    fb.fill_rect({0, 0, 256, 26}, kPanelBg);
    // A tiny processor outline and pins.
    for (int x = 12; x <= 20; x += 4) {
        fb.draw_vline(x, 5, 16, kAccentCyan);
    }
    fb.fill_rect({9, 8, 15, 10}, kAccentCyan);
    fb.fill_rect({11, 10, 11, 6}, kPanelBg);
    draw_text(fb, 32, 10, "65C816 / NATIVE C++20", kTextLight);
    fb.fill_rect({194, 6, 52, 15}, match ? kAccentEmerald : kAccentCoral);
    draw_text(fb, 202, 10, match ? "PASSED" : "FAILED", kGridBg);

    char text[48]{};
    std::snprintf(text, sizeof(text), "6 X 7 = %u", static_cast<unsigned>(state.a));
    draw_text(fb, (256 - measure_text_width(text, 3)) / 2, 36, text, kTextLight, 3);
    draw_text(fb, 15, 68, "RAM / PARTIAL SUMS", kTextMuted);
    draw_text(fb, 176, 68, "EXPECTED 42", kAccentAmber);

    for (int y = 90; y <= 160; y += 14) {
        fb.draw_hline(14, y, 228, kGridMinor);
    }
    for (std::size_t i = 0; i < series_.sums.size(); ++i) {
        const int x = 21 + static_cast<int>(i) * 38;
        const int value = series_.sums[i];
        const int height = std::min(70, value * 5 / 3);
        const auto color = i + 1 == series_.sums.size() ? kAccentAmber : kAccentCyan;
        fb.fill_rect({x, 160 - height, 24, height}, color);
        std::snprintf(text, sizeof(text), "%d", value);
        draw_text(fb, x + (24 - measure_text_width(text)) / 2, 149 - height, text, color);
        std::snprintf(text, sizeof(text), "%04X", 0x2106U - static_cast<unsigned>(i));
        draw_text(fb, x, 166, text, kTextMuted);
    }

    fb.fill_rect({0, 183, 256, 41}, kPanelBg);
    std::snprintf(text, sizeof(text), "PC %04X   A %02X   X %02X   Y %02X",
                  static_cast<unsigned>(state.pc), static_cast<unsigned>(state.a),
                  static_cast<unsigned>(state.x), static_cast<unsigned>(state.y));
    draw_text(fb, 15, 191, text, kTextLight);
    draw_text(fb, 218, 191, "HEX", kTextMuted);
    std::snprintf(text, sizeof(text), "N%d  V%d  Z%d  C%d", state.negative, state.overflow,
                  state.zero, state.carry);
    draw_text(fb, 15, 206, text, kTextMuted);
    std::snprintf(text, sizeof(text), "%u INSTRUCTIONS",
                  static_cast<unsigned>(series_.execution.instructions));
    draw_text(fb, 152, 206, text, kAccentCyan);
    draw_corner_markers(fb);
}

void DemoScene::render_calibration(Framebuffer& fb) const noexcept {
    fb.clear(kBgDark);

    for (std::int32_t x = 0; x < fb.width(); x += 16) {
        fb.draw_vline(x, 0, fb.height(), (x % 64 == 0) ? kGridMajor : kGridMinor);
    }
    for (std::int32_t y = 0; y < fb.height(); y += 16) {
        fb.draw_hline(0, y, fb.width(), (y % 64 == 0) ? kGridMajor : kGridMinor);
    }
    fb.draw_vline(fb.width() / 2, 0, fb.height(), kAxisLine);
    fb.draw_hline(0, fb.height() / 2, fb.width(), kAxisLine);

    const RectI header{32, 12, 192, 26};
    fb.fill_rect(header, kPanelBg);
    fb.draw_rect_outline(header, kPanelEdge);
    constexpr std::string_view kTitle = "EARTHBOUND NATIVE";
    constexpr std::string_view kSubtitle = "256X224 PIXEL DEMO";
    draw_text(fb, (fb.width() - measure_text_width(kTitle)) / 2, 17, kTitle, kTextLight);
    draw_text(fb, (fb.width() - measure_text_width(kSubtitle)) / 2, 27, kSubtitle, kAccentCyan);

    draw_checker(fb, RectI{14, 52, 24, 24}, 1, kBorderWhite, kBgDark);
    fb.draw_rect_outline(RectI{13, 51, 26, 26}, kPanelEdge);
    draw_checker(fb, RectI{14, 84, 24, 24}, 2, kAccentSky, kBgDark);
    fb.draw_rect_outline(RectI{13, 83, 26, 26}, kPanelEdge);
    for (std::int32_t dy = 0; dy < 24; ++dy) {
        fb.draw_hline(14, 116 + dy, 24, (dy & 1) == 0 ? kBorderWhite : kBgDark);
    }
    fb.draw_rect_outline(RectI{13, 115, 26, 26}, kPanelEdge);

    for (std::int32_t dx = 0; dx < 24; ++dx) {
        fb.draw_vline(218 + dx, 52, 24, (dx & 1) == 0 ? kBorderWhite : kBgDark);
    }
    fb.draw_rect_outline(RectI{217, 51, 26, 26}, kPanelEdge);
    draw_checker(fb, RectI{218, 84, 24, 24}, 1, kAccentAmber, kBgDark);
    fb.draw_rect_outline(RectI{217, 83, 26, 26}, kPanelEdge);
    draw_checker(fb, RectI{218, 116, 24, 24}, 2, kAccentEmerald, kBgDark);
    fb.draw_rect_outline(RectI{217, 115, 26, 26}, kPanelEdge);

    fb.fill_rect(kArena, kPanelBg);
    for (std::int32_t x = kArena.x + 16; x < kArena.right(); x += 16) {
        fb.draw_vline(x, kArena.y, kArena.height, kGridMinor);
    }
    for (std::int32_t y = kArena.y + 16; y < kArena.bottom(); y += 16) {
        fb.draw_hline(kArena.x, y, kArena.width, kGridMinor);
    }
    const std::int32_t cx = kArena.x + kArena.width / 2;
    const std::int32_t cy = kArena.y + kArena.height / 2;
    fb.draw_vline(cx, kArena.y + 2, kArena.height - 4, kGridMajor);
    fb.draw_hline(kArena.x + 2, cy, kArena.width - 4, kGridMajor);
    draw_circle_outline(fb, cx, cy, 40, kAxisLine);
    draw_circle_outline(fb, cx, cy, 24, kGridMajor);
    draw_circle_outline(fb, cx, cy, 10, kAxisLine);
    fb.draw_rect_outline(kArena, kPanelEdge);

    for (std::size_t i = trail_.size(); i-- > 0;) {
        draw_diamond(fb, trail_[i], (i < 2U) ? 2 : 1, kTrailColors[i]);
    }
    draw_diamond(fb, beacon_, 4, kAccentAmber);
    draw_diamond(fb, beacon_, 2, kBorderWhite);

    if (pointer_fb_.has_value()) {
        fb.draw_rect_outline(RectI{pointer_fb_->x - 2, pointer_fb_->y - 2, 5, 5}, kAccentEmerald);
    }

    draw_crosshair(fb, cursor_, kAccentCyan);

    const std::int32_t bar_x0 = 32;
    const std::int32_t bar_w = 24;
    for (std::int32_t i = 0; i < 8; ++i) {
        const std::int32_t bx = bar_x0 + i * bar_w;
        fb.fill_rect(RectI{bx, 170, bar_w, 12}, kColorBars[static_cast<std::size_t>(i)]);
        fb.fill_rect(RectI{bx, 184, bar_w, 10}, kGrayBars[static_cast<std::size_t>(i)]);
    }
    fb.draw_rect_outline(RectI{bar_x0 - 1, 169, bar_w * 8 + 2, 26}, kBorderWhite);

    char footer[48]{};
    const Point2i shown = pointer_fb_.value_or(cursor_);
    if (paused_) {
        std::snprintf(footer, sizeof(footer), "PAUSED  XY %03d,%03d  WASD/P", shown.x, shown.y);
    } else {
        std::snprintf(footer, sizeof(footer), "XY %03d,%03d  WASD MOVE  P PAUSE", shown.x, shown.y);
    }
    const std::string_view footer_sv{footer};
    draw_text(
        fb,
        (fb.width() - measure_text_width(footer_sv)) / 2,
        204,
        footer_sv,
        paused_ ? kAccentAmber : kTextMuted);

    draw_corner_markers(fb);
}

void DemoScene::render_grid(Framebuffer& fb) const noexcept {
    fb.clear(kGridBg);

    for (std::int32_t x = 0; x < fb.width(); x += 8) {
        fb.draw_vline(x, 0, fb.height(), (x % 32 == 0) ? kGridMajorAlt : kGridMinorAlt);
    }
    for (std::int32_t y = 0; y < fb.height(); y += 8) {
        fb.draw_hline(0, y, fb.width(), (y % 32 == 0) ? kGridMajorAlt : kGridMinorAlt);
    }

    const std::int32_t diag = std::min(fb.width(), fb.height());
    for (std::int32_t i = 0; i < diag; ++i) {
        fb.set_pixel(i, i, kAccentCoral);
        fb.set_pixel(fb.width() - 1 - i, i, kAccentEmerald);
    }

    draw_checker(fb, RectI{24, 24, 40, 40}, 1, kBorderWhite, kBgDark);
    draw_checker(fb, RectI{fb.width() - 64, 24, 40, 40}, 1, kBorderWhite, kBgDark);
    draw_checker(fb, RectI{24, fb.height() - 64, 40, 40}, 1, kBorderWhite, kBgDark);
    draw_checker(fb, RectI{fb.width() - 64, fb.height() - 64, 40, 40}, 1, kBorderWhite, kBgDark);

    draw_crosshair(fb, cursor_, kAccentAmber);

    const RectI badge{56, 94, 144, 36};
    fb.fill_rect(badge, kBgDark);
    fb.draw_rect_outline(badge, kBorderWhite);
    constexpr std::string_view kLabel1 = "PIXEL GRID 256X224";
    constexpr std::string_view kLabel2 = "1PX NEAREST CHECK";
    draw_text(fb, (fb.width() - measure_text_width(kLabel1)) / 2, 102, kLabel1, kBorderWhite);
    draw_text(fb, (fb.width() - measure_text_width(kLabel2)) / 2, 114, kLabel2, kAccentCyan);

    draw_corner_markers(fb);
}

void DemoScene::render_motion(Framebuffer& fb) const noexcept {
    fb.clear(kBgDark);

    const std::int32_t scroll = static_cast<std::int32_t>(tick_count_ % 256U);

    // Subtle static 16px background reference ticks (kept clear of kBorderWhite so
    // the tear bar stays uniquely detectable in rows 60..92 and 132..164).
    for (std::int32_t x = 16; x < fb.width(); x += 16) {
        fb.draw_vline(x, 1, fb.height() - 2, kGridMinor);
    }
    for (std::int32_t y = 64; y <= 160; y += 16) {
        fb.draw_hline(1, y, fb.width() - 2, kGridMinor);
    }

    // Top band: 1px vertical scrolling stripes (shimmer & blur check).
    for (std::int32_t dx = 0; dx < 232; ++dx) {
        const bool even = (((dx + scroll) & 1) == 0);
        fb.draw_vline(12 + dx, 20, 32, even ? kAccentSky : kPanelBg);
    }
    fb.draw_rect_outline(RectI{11, 19, 234, 34}, kPanelEdge);

    // Bottom band: scrolling 1px checkerboard + 2px vertical amber stripes.
    draw_checker(fb, RectI{12, 172, 112, 32}, 1, kAccentEmerald, kPanelBg, scroll);
    fb.draw_rect_outline(RectI{11, 171, 114, 34}, kPanelEdge);
    for (std::int32_t dx = 0; dx < 112; ++dx) {
        const bool even = ((((dx + scroll) / 2) & 1) == 0);
        fb.draw_vline(132 + dx, 172, 32, even ? kAccentAmber : kPanelBg);
    }
    fb.draw_rect_outline(RectI{131, 171, 114, 34}, kPanelEdge);

    // Full-height vertical sweeping tear-test bar (exact 2 px/tick).
    const std::int32_t bar_x = motion_bar_x();
    fb.draw_vline(bar_x - 1, 1, fb.height() - 2, kAccentCyan);
    fb.fill_rect(RectI{bar_x, 1, 4, fb.height() - 2}, kBorderWhite);
    fb.draw_vline(bar_x + 4, 1, fb.height() - 2, kAccentCyan);

    // Center static badge with tick counter and 1-tick parity indicator.
    const RectI badge{54, 96, 148, 32};
    fb.fill_rect(badge, kBgDark);
    fb.draw_rect_outline(badge, kPanelEdge);
    constexpr std::string_view kTitle = "MOTION TEAR CHECK";
    draw_text(fb, (fb.width() - measure_text_width(kTitle)) / 2, 102, kTitle, kTextLight);

    char tick_buf[32]{};
    const unsigned long long shown_tick = static_cast<unsigned long long>(tick_count_ % 1'000'000U);
    std::snprintf(tick_buf, sizeof(tick_buf), "TICK %06llu  X:%03d", shown_tick, bar_x);
    draw_text(fb, 66, 114, tick_buf, kAccentCyan);

    const Argb32 parity = ((tick_count_ & 1U) == 0U) ? kAccentEmerald : kAccentAmber;
    fb.fill_rect(RectI{184, 114, 8, 7}, parity);

    draw_corner_markers(fb);
}

std::array<std::string, 6> format_hud_lines(const HudInfo& info) {
    std::array<std::string, 6> lines{};
    char buf[64]{};

    std::snprintf(
        buf,
        sizeof(buf),
        "FPS %5.1f  DT %4.1fMS  AVG %4.1fMS",
        info.metrics.fps,
        info.metrics.last_frame_ms,
        info.metrics.avg_frame_ms);
    lines[0] = buf;

    std::snprintf(
        buf,
        sizeof(buf),
        "P50 %4.1f  P95 %4.1f  P99 %4.1fMS",
        info.metrics.p50_frame_ms,
        info.metrics.p95_frame_ms,
        info.metrics.p99_frame_ms);
    lines[1] = buf;

    if (info.refresh_hz >= 1.0f) {
        const int hz = static_cast<int>(std::lround(info.refresh_hz));
        std::snprintf(
            buf,
            sizeof(buf),
            "OUT %dx%d@%d  FB %dx%d",
            info.layout.output.width,
            info.layout.output.height,
            hz,
            info.layout.source.width,
            info.layout.source.height);
    } else {
        std::snprintf(
            buf,
            sizeof(buf),
            "OUT %dx%d  FB %dx%d",
            info.layout.output.width,
            info.layout.output.height,
            info.layout.source.width,
            info.layout.source.height);
    }
    lines[2] = buf;

    if (info.layout.downscaled) {
        std::snprintf(
            buf,
            sizeof(buf),
            "SCALE FIT %s  VP %dx%d",
            aspect_mode_label(info.layout.aspect),
            info.layout.dest.width,
            info.layout.dest.height);
    } else {
        std::snprintf(
            buf,
            sizeof(buf),
            "SCALE %dX %s  VP %d,%d %dx%d",
            info.layout.scale,
            aspect_mode_label(info.layout.aspect),
            info.layout.dest.x,
            info.layout.dest.y,
            info.layout.dest.width,
            info.layout.dest.height);
    }
    lines[3] = buf;

    const char* mode = (info.window_mode != nullptr) ? info.window_mode : "WIN";
    const char* drv = (info.renderer_name != nullptr) ? info.renderer_name : "N/A";
    std::snprintf(
        buf,
        sizeof(buf),
        "%s VS:%d %.10s SCN %s%s",
        mode,
        info.vsync_interval,
        drv,
        scene_kind_label(info.scene),
        info.paused ? " PAU" : "");
    lines[4] = buf;

    lines[5] = "F1:HUD F2:AR F3:VS F10/11:MD TAB";
    return lines;
}

void render_hud(Framebuffer& hud_fb, const HudInfo& info) {
    if (!hud_fb.size().is_valid()) {
        return;
    }

    hud_fb.clear(pack_argb(10, 14, 22, 224U));
    hud_fb.draw_rect_outline(
        RectI{0, 0, hud_fb.width(), hud_fb.height()},
        pack_argb(88, 180, 245, 255U));

    const auto lines = format_hud_lines(info);
    for (std::size_t i = 0; i < lines.size(); ++i) {
        Argb32 color = kTextLight;
        if (i == 0U) {
            color = kAccentCyan;
        } else if (i == 1U) {
            color = kAccentEmerald;
        } else if (i == 5U) {
            color = kTextMuted;
        }
        draw_text(hud_fb, 5, 4 + static_cast<std::int32_t>(i) * 9, lines[i], color, 1);
    }
}

}  // namespace ebn

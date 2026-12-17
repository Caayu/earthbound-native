#include <catch2/catch_test_macros.hpp>

#include "presentation/bitmap_font.hpp"
#include "presentation/demo_scene.hpp"
#include "presentation/framebuffer.hpp"

#include <algorithm>
#include <string>
#include <unordered_set>

using namespace ebn;

TEST_CASE("Framebuffer handles bounds, ARGB packing, and primitives", "[presentation]") {
    const Argb32 c = pack_argb(0x12, 0x34, 0x56, 0x78);
    CHECK(channel_a(c) == 0x78);
    CHECK(channel_r(c) == 0x12);
    CHECK(channel_g(c) == 0x34);
    CHECK(channel_b(c) == 0x56);

    Framebuffer empty{Size2i{-4, 10}};
    CHECK(empty.pixels().empty());
    CHECK(empty.get_pixel(0, 0) == 0U);

    Framebuffer fb{Size2i{16, 12}};
    CHECK(fb.pitch_bytes() == 64);
    fb.clear(pack_argb(1, 2, 3));
    fb.set_pixel(-1, 0, c);
    fb.set_pixel(16, 0, c);
    CHECK(fb.get_pixel(-1, 0) == 0U);
    CHECK(fb.get_pixel(0, 0) == pack_argb(1, 2, 3));

    fb.fill_rect(RectI{-2, -2, 6, 5}, c);
    CHECK(fb.get_pixel(0, 0) == c);
    CHECK(fb.get_pixel(3, 2) == c);
    CHECK(fb.get_pixel(4, 2) == pack_argb(1, 2, 3));

    fb.draw_rect_outline(RectI{8, 4, 4, 4}, pack_argb(255, 0, 0));
    CHECK(fb.get_pixel(8, 4) == pack_argb(255, 0, 0));
    CHECK(fb.get_pixel(11, 7) == pack_argb(255, 0, 0));
    CHECK(fb.get_pixel(9, 5) == pack_argb(1, 2, 3));
}

TEST_CASE("Bitmap font renders lowercase-folded glyphs deterministically", "[presentation]") {
    CHECK(measure_text_width("") == 0);
    CHECK(measure_text_width("A") == 5);
    CHECK(measure_text_width("AB") == 11);

    Framebuffer upper{Size2i{40, 12}};
    Framebuffer lower{Size2i{40, 12}};
    draw_text(upper, 1, 2, "EBN 8K", pack_argb(255, 255, 255));
    draw_text(lower, 1, 2, "ebn 8k", pack_argb(255, 255, 255));
    CHECK(std::ranges::equal(upper.pixels(), lower.pixels()));

    const auto lit = std::ranges::count(upper.pixels(), pack_argb(255, 255, 255));
    CHECK(lit > 30);
}

TEST_CASE("DemoScene is deterministic, cycles all 4 scenes, and stays strictly inside scene_palette", "[presentation]") {
    const auto pal_span = scene_palette();
    const std::unordered_set<Argb32> palette(pal_span.begin(), pal_span.end());
    REQUIRE(palette.size() >= 30U);

    DemoScene a{};
    DemoScene b{};
    Framebuffer fb_a{kFramebufferSize};
    Framebuffer fb_b{kFramebufferSize};

    a.render(fb_a);
    b.render(fb_b);
    CHECK(std::ranges::equal(fb_a.pixels(), fb_b.pixels()));

    // Four distinct corner alignment markers.
    const Argb32 tl = fb_a.get_pixel(0, 0);
    const Argb32 tr = fb_a.get_pixel(kFramebufferWidth - 1, 0);
    const Argb32 bl = fb_a.get_pixel(0, kFramebufferHeight - 1);
    const Argb32 br = fb_a.get_pixel(kFramebufferWidth - 1, kFramebufferHeight - 1);
    CHECK(tl != tr);
    CHECK(tl != bl);
    CHECK(tl != br);
    CHECK(tr != bl);

    // Every single pixel across all 4 scenes and multiple ticks must lie in scene_palette().
    for (const SceneKind kind : {SceneKind::Calibration, SceneKind::Grid, SceneKind::Motion, SceneKind::Native}) {
        DemoScene s{};
        s.set_scene(kind);
        for (int t = 0; t < 15; ++t) {
            DemoInput in{};
            in.pointer_fb = (t == 5) ? std::optional<Point2i>{Point2i{100, 100}} : std::nullopt;
            s.update(in);
            s.render(fb_a);
            bool all_in_palette = true;
            for (const Argb32 px : fb_a.pixels()) {
                if (!palette.contains(px)) {
                    all_in_palette = false;
                    break;
                }
            }
            REQUIRE(all_in_palette);
        }
    }

    // Scene cycling: Calibration -> Grid -> Motion -> Native -> Calibration.
    DemoInput swap{};
    swap.toggle_scene_pressed = true;
    a.update(swap);
    CHECK(a.scene() == SceneKind::Grid);
    a.update(swap);
    CHECK(a.scene() == SceneKind::Motion);

    // Motion tear bar moves by 2 px/tick and aligns cleanly across rows (no split).
    const std::int32_t x0 = a.motion_bar_x();
    a.render(fb_a);
    const Argb32 white = pack_argb(232, 238, 248);
    CHECK(fb_a.get_pixel(x0, 70) == white);
    CHECK(fb_a.get_pixel(x0 + 3, 150) == white);
    a.update(DemoInput{});
    CHECK(a.motion_bar_x() == x0 + 2);

    a.update(swap);
    CHECK(a.scene() == SceneKind::Native);
    auto sample = a.series();
    REQUIRE(sample.matches_reference());
    sample.sums[3] = 0;
    CHECK_FALSE(sample.matches_reference());
    a.render(fb_a);
    CHECK(fb_a.get_pixel(0, 0) == tl);
    CHECK(fb_a.get_pixel(kFramebufferWidth - 1, 0) == tr);
    CHECK(fb_a.get_pixel(0, kFramebufferHeight - 1) == bl);
    CHECK(fb_a.get_pixel(kFramebufferWidth - 1, kFramebufferHeight - 1) == br);
    b.set_scene(SceneKind::Native);
    b.render(fb_b);
    CHECK(std::ranges::equal(fb_a.pixels(), fb_b.pixels()));
    a.update(swap);
    CHECK(a.scene() == SceneKind::Calibration);
}

TEST_CASE("HUD formatting reports FPS, P50/P95/P99, refresh, resolution, scale, and VSync", "[presentation]") {
    HudInfo info{};
    info.metrics.fps = 120.0;
    info.metrics.last_frame_ms = 8.3;
    info.metrics.avg_frame_ms = 8.3;
    info.metrics.p50_frame_ms = 8.3;
    info.metrics.p95_frame_ms = 8.6;
    info.metrics.p99_frame_ms = 9.1;
    info.layout = compute_viewport(kFramebufferSize, Size2i{7680, 4320}, AspectMode::Square1x1);
    info.refresh_hz = 120.0f;
    info.vsync_interval = 1;
    info.window_mode = "BDR";
    info.renderer_name = "direct3d11";
    info.scene = SceneKind::Motion;
    info.paused = true;

    const auto lines = format_hud_lines(info);
    CHECK(lines[0].find("120.0") != std::string::npos);
    CHECK(lines[1].find("P50") != std::string::npos);
    CHECK(lines[1].find("P95") != std::string::npos);
    CHECK(lines[1].find("P99") != std::string::npos);
    CHECK(lines[2].find("7680x4320@120") != std::string::npos);
    CHECK(lines[3].find("19X 1:1") != std::string::npos);
    CHECK(lines[4].find("VS:1") != std::string::npos);
    CHECK(lines[4].find("MOT") != std::string::npos);
    CHECK(lines[4].find("PAU") != std::string::npos);

    Framebuffer hud_fb{kHudSize};
    render_hud(hud_fb, info);
    const auto non_bg = std::ranges::count_if(
        hud_fb.pixels(), [](Argb32 px) { return px != pack_argb(10, 14, 22, 224U); });
    CHECK(non_bg > 600);
}

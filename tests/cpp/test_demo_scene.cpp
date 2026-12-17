#include <catch2/catch_test_macros.hpp>

#include "presentation/bitmap_font.hpp"
#include "presentation/demo_scene.hpp"
#include "presentation/framebuffer.hpp"

#include <algorithm>
#include <string>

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
    draw_text(upper, 1, 2, "EBN 4K", pack_argb(255, 255, 255));
    draw_text(lower, 1, 2, "ebn 4k", pack_argb(255, 255, 255));
    CHECK(std::ranges::equal(upper.pixels(), lower.pixels()));

    const auto lit = std::ranges::count(upper.pixels(), pack_argb(255, 255, 255));
    CHECK(lit > 30);
}

TEST_CASE("DemoScene is deterministic, interactive, and marks all four corners", "[presentation]") {
    DemoScene a{};
    DemoScene b{};
    Framebuffer fb_a{kFramebufferSize};
    Framebuffer fb_b{kFramebufferSize};

    a.render(fb_a);
    b.render(fb_b);
    CHECK(std::ranges::equal(fb_a.pixels(), fb_b.pixels()));

    // Four distinct corner alignment markers (no clipping).
    const Argb32 tl = fb_a.get_pixel(0, 0);
    const Argb32 tr = fb_a.get_pixel(kFramebufferWidth - 1, 0);
    const Argb32 bl = fb_a.get_pixel(0, kFramebufferHeight - 1);
    const Argb32 br = fb_a.get_pixel(kFramebufferWidth - 1, kFramebufferHeight - 1);
    CHECK(tl != tr);
    CHECK(tl != bl);
    CHECK(tl != br);
    CHECK(tr != bl);

    // Stepping advances beacon and responds to cursor input.
    const Point2i start_beacon = a.beacon_position();
    const Point2i start_cursor = a.cursor_position();
    DemoInput move_right{};
    move_right.right = true;
    a.update(move_right);
    CHECK(a.tick_count() == 1U);
    CHECK(a.beacon_position() != start_beacon);
    CHECK(a.cursor_position().x == start_cursor.x + 1);

    // Pause freezes beacon while keeping scene interactive.
    const Point2i paused_beacon = a.beacon_position();
    DemoInput pause{};
    pause.pause_pressed = true;
    pause.left = true;
    a.update(pause);
    CHECK(a.paused());
    CHECK(a.beacon_position() == paused_beacon);
    CHECK(a.cursor_position().x == start_cursor.x);

    // Switching scene produces a distinct rendered framebuffer.
    DemoInput swap{};
    swap.toggle_scene_pressed = true;
    a.update(swap);
    CHECK(a.scene() == SceneKind::Grid);
    a.render(fb_b);
    CHECK_FALSE(std::ranges::equal(fb_a.pixels(), fb_b.pixels()));
}

TEST_CASE("HUD formatting reports FPS, resolution, scale, mode, and pause state", "[presentation]") {
    HudInfo info{};
    info.metrics.fps = 60.1;
    info.metrics.last_frame_ms = 16.6;
    info.metrics.avg_frame_ms = 16.6;
    info.layout = compute_viewport(kFramebufferSize, Size2i{3840, 2160}, AspectMode::Square1x1);
    info.window_mode = "BDR";
    info.renderer_name = "d3d12";
    info.scene = SceneKind::Grid;
    info.paused = true;

    const auto lines = format_hud_lines(info);
    CHECK(lines[0].find("60.1") != std::string::npos);
    CHECK(lines[1].find("3840x2160") != std::string::npos);
    CHECK(lines[1].find("256x224") != std::string::npos);
    CHECK(lines[2].find("9X 1:1") != std::string::npos);
    CHECK(lines[3].find("BDR") != std::string::npos);
    CHECK(lines[3].find("GRID") != std::string::npos);
    CHECK(lines[3].find("PAU") != std::string::npos);

    Framebuffer hud_fb{kHudSize};
    render_hud(hud_fb, info);
    const auto non_bg = std::ranges::count_if(
        hud_fb.pixels(), [](Argb32 px) { return px != pack_argb(10, 14, 22, 224U); });
    CHECK(non_bg > 500);
}

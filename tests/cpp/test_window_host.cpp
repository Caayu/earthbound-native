#include <catch2/catch_test_macros.hpp>

#include "platform/host.hpp"
#include "presentation/demo_scene.hpp"
#include "presentation/framebuffer.hpp"
#include "presentation/viewport.hpp"

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>

using namespace ebn;

namespace {

HostConfig make_test_config(Size2i size = Size2i{640, 480}) {
    HostConfig cfg{};
    cfg.title = "ebn-host-test";
    cfg.window_size = size;
    cfg.vsync_interval = 0;
    cfg.start_hidden = true;
    return cfg;
}

bool read_bmp_header(const std::filesystem::path& path, std::int32_t& w, std::int32_t& h) {
    std::ifstream in(path, std::ios::binary);
    unsigned char hdr[26]{};
    in.read(reinterpret_cast<char*>(hdr), sizeof(hdr));
    if (in.gcount() != static_cast<std::streamsize>(sizeof(hdr))) {
        return false;
    }
    if (hdr[0] != 'B' || hdr[1] != 'M') {
        return false;
    }
    w = static_cast<std::int32_t>(
        static_cast<std::uint32_t>(hdr[18]) |
        (static_cast<std::uint32_t>(hdr[19]) << 8U) |
        (static_cast<std::uint32_t>(hdr[20]) << 16U) |
        (static_cast<std::uint32_t>(hdr[21]) << 24U));
    h = static_cast<std::int32_t>(
        static_cast<std::uint32_t>(hdr[22]) |
        (static_cast<std::uint32_t>(hdr[23]) << 8U) |
        (static_cast<std::uint32_t>(hdr[24]) << 16U) |
        (static_cast<std::uint32_t>(hdr[25]) << 24U));
    if (h < 0) {
        h = -h;
    }
    return true;
}

}  // namespace

TEST_CASE("WindowHost rejects invalid configuration cleanly", "[platform]") {
    std::string err;
    CHECK(WindowHost::create(make_test_config(Size2i{0, 480}), &err) == nullptr);
    CHECK_FALSE(err.empty());

    err.clear();
    HostConfig bad_fb = make_test_config();
    bad_fb.framebuffer_size = Size2i{-1, 224};
    CHECK(WindowHost::create(bad_fb, &err) == nullptr);
    CHECK_FALSE(err.empty());
}

TEST_CASE("WindowHost initializes, resizes, toggles mode, renders offscreen, and tears down", "[platform]") {
    std::string err;
    auto host = WindowHost::create(make_test_config(Size2i{640, 480}), &err);
    INFO("Host init error: " << err);
    REQUIRE(host != nullptr);

    CHECK(host->window_mode() == WindowMode::Windowed);
    CHECK(host->window_size() == Size2i{640, 480});
    CHECK(host->drawable_size().is_valid());
    CHECK(std::string(host->renderer_name()) != "N/A");
    CHECK(std::string(host->video_driver_name()) != "N/A");
    CHECK(host->verify_nearest_scale_mode());

    const Nanoseconds t0 = WindowHost::monotonic_now_ns();
    const Nanoseconds t1 = WindowHost::monotonic_now_ns();
    CHECK(t1 >= t0);

    // Resize updates window size and viewport layout.
    CHECK_FALSE(host->resize(Size2i{0, 200}));
    REQUIRE(host->resize(Size2i{1024, 768}));
    (void)host->poll_events();
    CHECK(host->window_size() == Size2i{1024, 768});
    const auto vp = compute_viewport(kFramebufferSize, host->drawable_size());
    CHECK(vp.scale >= 1);
    CHECK(vp.integer_exact);

    // Render and present with BMP capture in system temp directory.
    Framebuffer fb{kFramebufferSize};
    Framebuffer hud_fb{kHudSize};
    DemoScene scene{};
    scene.render(fb);
    HudInfo hud{};
    hud.layout = vp;
    hud.window_mode = window_mode_label(host->window_mode());
    hud.renderer_name = host->renderer_name();
    render_hud(hud_fb, hud);

    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const std::filesystem::path bmp_path =
        std::filesystem::temp_directory_path() /
        ("ebn-host-test-" + std::to_string(stamp) + ".bmp");
    std::filesystem::remove(bmp_path);

    std::string cap_err;
    CHECK(host->present(fb, vp, &hud_fb, &bmp_path, &cap_err));
    std::int32_t bw = 0;
    std::int32_t bh = 0;
    REQUIRE(read_bmp_header(bmp_path, bw, bh));
    CHECK(bw == host->drawable_size().width);
    CHECK(bh == host->drawable_size().height);
    std::filesystem::remove(bmp_path);

    // Offscreen render target at 1920x1080 and 2560x1440 (when within max_texture_size).
    const std::int32_t max_tex = host->max_texture_size();
    for (const Size2i target : {Size2i{1920, 1080}, Size2i{2560, 1440}}) {
        if (max_tex > 0 && (target.width > max_tex || target.height > max_tex)) {
            continue;
        }
        const auto off_vp = compute_viewport(kFramebufferSize, target, AspectMode::Square1x1);
        std::string off_err;
        REQUIRE(host->render_offscreen_bmp(target, fb, off_vp, nullptr, bmp_path, &off_err));
        REQUIRE(read_bmp_header(bmp_path, bw, bh));
        CHECK(bw == target.width);
        CHECK(bh == target.height);
        std::filesystem::remove(bmp_path);
    }

    // Invalid offscreen target rejected cleanly.
    CHECK_FALSE(host->render_offscreen_bmp(Size2i{0, 100}, fb, vp, nullptr, bmp_path, &cap_err));

    // VSync interval setter must not crash on dummy/software renderers.
    (void)host->set_vsync_interval(1);
    (void)host->set_vsync_interval(-1);
    (void)host->set_vsync_interval(0);
    CHECK(host->vsync_interval() == 0);

    // Borderless transition succeeds cleanly; resize rejected while fullscreen.
    if (host->set_window_mode(WindowMode::Borderless)) {
        CHECK(host->window_mode() == WindowMode::Borderless);
        CHECK_FALSE(host->resize(Size2i{800, 600}));
        REQUIRE(host->set_window_mode(WindowMode::Windowed));
        CHECK(host->window_mode() == WindowMode::Windowed);
    }

    if (host->set_window_mode(WindowMode::ExclusiveFullscreen)) {
        CHECK(host->window_mode() == WindowMode::ExclusiveFullscreen);
        REQUIRE(host->set_window_mode(WindowMode::Windowed));
    }
    CHECK(host->window_mode() == WindowMode::Windowed);

    // Clean teardown and sequential re-initialization.
    host.reset();
    err.clear();
    auto host2 = WindowHost::create(make_test_config(Size2i{512, 448}), &err);
    INFO("Re-init error: " << err);
    REQUIRE(host2 != nullptr);
    CHECK(host2->window_size() == Size2i{512, 448});
}

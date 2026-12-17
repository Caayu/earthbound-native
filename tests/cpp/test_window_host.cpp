#include <catch2/catch_test_macros.hpp>

#include "platform/host.hpp"
#include "presentation/demo_scene.hpp"
#include "presentation/framebuffer.hpp"
#include "presentation/viewport.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>

using namespace ebn;

namespace {

HostConfig make_test_config(Size2i size = Size2i{640, 480}) {
    HostConfig cfg{};
    cfg.title = "ebn-host-test";
    cfg.window_size = size;
    cfg.vsync = false;
    cfg.start_hidden = true;
    return cfg;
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

TEST_CASE("WindowHost initializes, resizes, toggles mode, presents, captures BMP, and tears down", "[platform]") {
    std::string err;
    auto host = WindowHost::create(make_test_config(Size2i{640, 480}), &err);
    INFO("Host init error: " << err);
    REQUIRE(host != nullptr);

    CHECK(host->window_mode() == WindowMode::Windowed);
    CHECK(host->window_size() == Size2i{640, 480});
    CHECK(host->drawable_size().is_valid());
    CHECK(std::string(host->renderer_name()) != "N/A");
    CHECK(std::string(host->video_driver_name()) != "N/A");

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
    const bool presented = host->present(fb, vp, &hud_fb, &bmp_path, &cap_err);
    INFO("Capture error: " << cap_err);
    CHECK(presented);
    REQUIRE(std::filesystem::exists(bmp_path));
    {
        std::ifstream in(bmp_path, std::ios::binary);
        char magic[2]{};
        in.read(magic, 2);
        CHECK(in.gcount() == 2);
        CHECK(magic[0] == 'B');
        CHECK(magic[1] == 'M');
    }
    std::filesystem::remove(bmp_path);

    // Borderless transition succeeds cleanly; resize rejected while fullscreen.
    if (host->set_window_mode(WindowMode::Borderless)) {
        CHECK(host->window_mode() == WindowMode::Borderless);
        CHECK_FALSE(host->resize(Size2i{800, 600}));
        REQUIRE(host->set_window_mode(WindowMode::Windowed));
        CHECK(host->window_mode() == WindowMode::Windowed);
    }

    // Exclusive fullscreen call must remain safe even on headless dummy video drivers.
    if (host->set_window_mode(WindowMode::ExclusiveFullscreen)) {
        CHECK(host->window_mode() == WindowMode::ExclusiveFullscreen);
        REQUIRE(host->set_window_mode(WindowMode::Windowed));
    }
    CHECK(host->window_mode() == WindowMode::Windowed);

    // Clean teardown and sequential re-initialization (RAII SDL subsystem refcount).
    host.reset();
    err.clear();
    auto host2 = WindowHost::create(make_test_config(Size2i{512, 448}), &err);
    INFO("Re-init error: " << err);
    REQUIRE(host2 != nullptr);
    CHECK(host2->window_size() == Size2i{512, 448});
}

#include "core/clock.hpp"
#include "core/types.hpp"
#include "platform/host.hpp"
#include "presentation/demo_scene.hpp"
#include "presentation/framebuffer.hpp"
#include "presentation/viewport.hpp"

#include <charconv>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <thread>

namespace {

struct AppOptions {
    ebn::HostConfig host{};
    ebn::AspectMode aspect{ebn::AspectMode::Square1x1};
    ebn::SceneKind scene{ebn::SceneKind::Calibration};
    bool show_hud{true};
    std::uint64_t max_frames{0};
    std::optional<std::filesystem::path> capture_bmp{};
    bool show_help{false};
    bool show_version{false};
};

void print_help() {
    std::cout
        << ebn::kAppName << ' ' << ebn::kAppVersion << " - Native Runtime Prototype\n"
        << "\n"
        << "Usage: earthbound-native [options]\n"
        << "\n"
        << "Options:\n"
        << "  --width <px>              Initial logical window width (default: 1280)\n"
        << "  --height <px>             Initial logical window height (default: 720)\n"
        << "  --mode <name>             windowed | borderless | fullscreen (default: windowed)\n"
        << "  --aspect <name>           square | 8:7 (default: square)\n"
        << "  --scene <name>            calibration | grid (default: calibration)\n"
        << "  --hud / --no-hud          Show or hide diagnostic overlay (default: on)\n"
        << "  --vsync / --no-vsync      Enable or disable VSync (default: on)\n"
        << "  --max-frames <n>          Exit cleanly after presenting n frames\n"
        << "  --capture-bmp <path>      Save presented frame as BMP (on final or first frame)\n"
        << "  --version                 Print version and exit\n"
        << "  -h, --help                Show this help and exit\n"
        << "\n"
        << "Controls:\n"
        << "  WASD / Arrows             Move pixel crosshair\n"
        << "  Tab                       Switch scene (Calibration / Grid)\n"
        << "  P / Space                 Pause or resume animation\n"
        << "  R                         Reset demo state\n"
        << "  F1                        Toggle diagnostic HUD overlay\n"
        << "  F2                        Toggle aspect ratio (1:1 / 8:7)\n"
        << "  F10                       Cycle Windowed / Borderless / Fullscreen\n"
        << "  F11                       Toggle Borderless fullscreen\n"
        << "  Alt+Enter                 Toggle Exclusive fullscreen\n"
        << "  F12                       Save BMP capture into local/evidence/\n"
        << "  Esc                       Exit fullscreen, or quit when windowed\n"
        << "  Q                         Quit\n";
}

bool parse_positive_i32(std::string_view text, std::int32_t& out) {
    std::int32_t value = 0;
    const char* begin = text.data();
    const char* end = begin + text.size();
    const auto [ptr, ec] = std::from_chars(begin, end, value);
    if (ec != std::errc{} || ptr != end || value <= 0) {
        return false;
    }
    out = value;
    return true;
}

bool parse_positive_u64(std::string_view text, std::uint64_t& out) {
    std::uint64_t value = 0;
    const char* begin = text.data();
    const char* end = begin + text.size();
    const auto [ptr, ec] = std::from_chars(begin, end, value);
    if (ec != std::errc{} || ptr != end || value == 0U) {
        return false;
    }
    out = value;
    return true;
}

bool parse_args(int argc, char** argv, AppOptions& opts, std::string& error) {
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg{argv[i]};
        auto need_value = [&](std::string_view& val) -> bool {
            if (i + 1 >= argc) {
                error = std::string("Missing value for option: ") + std::string(arg);
                return false;
            }
            val = argv[++i];
            return true;
        };

        if (arg == "-h" || arg == "--help") {
            opts.show_help = true;
            return true;
        }
        if (arg == "--version") {
            opts.show_version = true;
            return true;
        }
        if (arg == "--hud") {
            opts.show_hud = true;
        } else if (arg == "--no-hud") {
            opts.show_hud = false;
        } else if (arg == "--vsync") {
            opts.host.vsync = true;
        } else if (arg == "--no-vsync") {
            opts.host.vsync = false;
        } else if (arg == "--width") {
            std::string_view val;
            if (!need_value(val) || !parse_positive_i32(val, opts.host.window_size.width)) {
                error = "Invalid --width value (expected positive integer).";
                return false;
            }
        } else if (arg == "--height") {
            std::string_view val;
            if (!need_value(val) || !parse_positive_i32(val, opts.host.window_size.height)) {
                error = "Invalid --height value (expected positive integer).";
                return false;
            }
        } else if (arg == "--mode") {
            std::string_view val;
            if (!need_value(val)) {
                return false;
            }
            if (val == "windowed") {
                opts.host.mode = ebn::WindowMode::Windowed;
            } else if (val == "borderless") {
                opts.host.mode = ebn::WindowMode::Borderless;
            } else if (val == "fullscreen") {
                opts.host.mode = ebn::WindowMode::ExclusiveFullscreen;
            } else {
                error = "Invalid --mode value (expected windowed, borderless, or fullscreen).";
                return false;
            }
        } else if (arg == "--aspect") {
            std::string_view val;
            if (!need_value(val)) {
                return false;
            }
            if (val == "square" || val == "1:1") {
                opts.aspect = ebn::AspectMode::Square1x1;
            } else if (val == "8:7" || val == "par") {
                opts.aspect = ebn::AspectMode::Par8x7;
            } else {
                error = "Invalid --aspect value (expected square or 8:7).";
                return false;
            }
        } else if (arg == "--scene") {
            std::string_view val;
            if (!need_value(val)) {
                return false;
            }
            if (val == "calibration") {
                opts.scene = ebn::SceneKind::Calibration;
            } else if (val == "grid") {
                opts.scene = ebn::SceneKind::Grid;
            } else {
                error = "Invalid --scene value (expected calibration or grid).";
                return false;
            }
        } else if (arg == "--max-frames") {
            std::string_view val;
            if (!need_value(val) || !parse_positive_u64(val, opts.max_frames)) {
                error = "Invalid --max-frames value (expected positive integer).";
                return false;
            }
        } else if (arg == "--capture-bmp") {
            std::string_view val;
            if (!need_value(val) || val.empty()) {
                error = "Invalid --capture-bmp path.";
                return false;
            }
            opts.capture_bmp = std::filesystem::path(val);
        } else {
            error = std::string("Unknown option: ") + std::string(arg);
            return false;
        }
    }
    return true;
}

ebn::WindowMode next_window_mode(ebn::WindowMode current) noexcept {
    switch (current) {
        case ebn::WindowMode::Windowed:
            return ebn::WindowMode::Borderless;
        case ebn::WindowMode::Borderless:
            return ebn::WindowMode::ExclusiveFullscreen;
        case ebn::WindowMode::ExclusiveFullscreen:
            return ebn::WindowMode::Windowed;
    }
    return ebn::WindowMode::Windowed;
}

}  // namespace

int main(int argc, char** argv) {
    AppOptions opts{};
    std::string parse_error;
    if (!parse_args(argc, argv, opts, parse_error)) {
        std::cerr << "Error: " << parse_error << "\nUse --help for usage.\n";
        return 2;
    }
    if (opts.show_help) {
        print_help();
        return 0;
    }
    if (opts.show_version) {
        std::cout << ebn::kAppName << ' ' << ebn::kAppVersion << '\n';
        return 0;
    }

    std::string host_error;
    auto host = ebn::WindowHost::create(opts.host, &host_error);
    if (!host) {
        std::cerr << "Initialization failed: " << host_error << '\n';
        return 1;
    }

    ebn::FrameClock clock{};
    clock.reset(ebn::WindowHost::monotonic_now_ns());
    ebn::FrameMetrics metrics{};

    ebn::Framebuffer fb{ebn::kFramebufferSize};
    ebn::Framebuffer hud_fb{ebn::kHudSize};
    ebn::DemoScene scene{};
    scene.set_scene(opts.scene);

    ebn::AspectMode aspect = opts.aspect;
    bool show_hud = opts.show_hud;
    bool pending_pause = false;
    bool pending_toggle_scene = false;
    bool pending_reset = false;
    bool cli_captured = false;
    std::uint64_t frames_presented = 0;

    bool running = true;
    while (running) {
        const ebn::Nanoseconds now_ns = ebn::WindowHost::monotonic_now_ns();
        const ebn::FrameTick tick = clock.advance(now_ns);
        metrics.record_frame(tick.raw_delta_ns);

        const ebn::HostEvents events = host->poll_events();
        if (events.quit_requested) {
            break;
        }
        if (events.toggle_hud) {
            show_hud = !show_hud;
        }
        if (events.toggle_aspect) {
            aspect = (aspect == ebn::AspectMode::Square1x1)
                         ? ebn::AspectMode::Par8x7
                         : ebn::AspectMode::Square1x1;
        }
        if (events.toggle_borderless) {
            const auto target = (host->window_mode() == ebn::WindowMode::Borderless)
                                    ? ebn::WindowMode::Windowed
                                    : ebn::WindowMode::Borderless;
            (void)host->set_window_mode(target);
        }
        if (events.toggle_fullscreen) {
            const auto target = (host->window_mode() == ebn::WindowMode::ExclusiveFullscreen)
                                    ? ebn::WindowMode::Windowed
                                    : ebn::WindowMode::ExclusiveFullscreen;
            (void)host->set_window_mode(target);
        }
        if (events.cycle_mode) {
            (void)host->set_window_mode(next_window_mode(host->window_mode()));
        }
        if (events.escape_pressed) {
            if (host->window_mode() != ebn::WindowMode::Windowed) {
                (void)host->set_window_mode(ebn::WindowMode::Windowed);
            } else {
                break;
            }
        }

        pending_pause = pending_pause || events.demo.pause_pressed;
        pending_toggle_scene = pending_toggle_scene || events.demo.toggle_scene_pressed;
        pending_reset = pending_reset || events.demo.reset_pressed;

        const ebn::ViewportLayout layout =
            ebn::compute_viewport(ebn::kFramebufferSize, host->drawable_size(), aspect);

        std::optional<ebn::Point2i> pointer_fb{};
        if (const auto logical = host->pointer_logical(); logical.has_value()) {
            const ebn::Point2i drawable_pos =
                ebn::window_to_drawable(*logical, host->window_size(), host->drawable_size());
            pointer_fb = ebn::drawable_to_framebuffer(drawable_pos, layout);
        }

        // Fixed-timestep logical update phase (strictly separated from rendering).
        for (std::uint32_t step = 0; step < tick.steps; ++step) {
            ebn::DemoInput step_input = events.demo;
            step_input.pause_pressed = (step == 0U) && pending_pause;
            step_input.toggle_scene_pressed = (step == 0U) && pending_toggle_scene;
            step_input.reset_pressed = (step == 0U) && pending_reset;
            step_input.pointer_fb = pointer_fb;
            scene.update(step_input);
            if (step == 0U) {
                pending_pause = false;
                pending_toggle_scene = false;
                pending_reset = false;
            }
        }

        // Render phase.
        scene.render(fb);
        if (show_hud) {
            ebn::HudInfo hud{};
            hud.metrics = metrics.snapshot();
            hud.layout = layout;
            hud.window_mode = ebn::window_mode_label(host->window_mode());
            hud.renderer_name = host->renderer_name();
            hud.scene = scene.scene();
            hud.paused = scene.paused();
            ebn::render_hud(hud_fb, hud);
        }

        std::optional<std::filesystem::path> capture_this_frame{};
        const std::uint64_t next_frame_index = frames_presented + 1U;
        if (opts.capture_bmp.has_value() && !cli_captured) {
            const bool is_target =
                (opts.max_frames > 0U) ? (next_frame_index == opts.max_frames) : (next_frame_index == 2U);
            if (is_target) {
                capture_this_frame = *opts.capture_bmp;
                cli_captured = true;
            }
        } else if (events.capture_requested) {
            capture_this_frame = std::filesystem::path("local") / "evidence" /
                                 ("capture-" + std::to_string(next_frame_index) + ".bmp");
        }

        std::string capture_error;
        const bool ok = host->present(
            fb,
            layout,
            show_hud ? &hud_fb : nullptr,
            capture_this_frame.has_value() ? &(*capture_this_frame) : nullptr,
            &capture_error);
        if (!ok && capture_this_frame.has_value()) {
            std::cerr << "Warning: failed to save BMP capture: " << capture_error << '\n';
        }

        frames_presented = next_frame_index;
        if (opts.max_frames > 0U && frames_presented >= opts.max_frames) {
            running = false;
        } else if (!host->vsync_enabled()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }

    return 0;
}

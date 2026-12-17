#include "core/clock.hpp"
#include "core/series.hpp"
#include "core/types.hpp"
#include "platform/host.hpp"
#include "presentation/demo_scene.hpp"
#include "presentation/framebuffer.hpp"
#include "presentation/viewport.hpp"
#include "snes/runtime.hpp"

#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>
#include <vector>

namespace {

struct AppOptions {
    ebn::HostConfig host{};
    ebn::AspectMode aspect{ebn::AspectMode::Square1x1};
    ebn::SceneKind scene{ebn::SceneKind::Native};
    bool explicit_scene{false};
    std::optional<std::filesystem::path> cartridge{};
    std::optional<bool> hud_override{};
    bool explicit_size{false};
    bool explicit_warmup{false};
    std::uint64_t warmup_frames{0};
    std::uint64_t max_frames{0};
    std::optional<std::uint64_t> deterministic_ticks{};
    std::optional<ebn::Size2i> offscreen_size{};
    std::optional<std::filesystem::path> capture_bmp{};
    std::optional<std::filesystem::path> benchmark_json{};
    bool benchmark_native{false};
    bool show_info_json{false};
    bool show_help{false};
    bool show_version{false};
};

void print_help() {
    std::cout
        << ebn::kAppName << ' ' << ebn::kAppVersion << " - Classic Pixel-Art Runtime\n"
        << "\n"
        << "Usage: earthbound-native [--rom <file.sfc|file.smc> | --scene <name>] [options]\n"
        << "Launch without arguments to choose a local cartridge. Drag and drop onto the EXE also works.\n"
        << "\n"
        << "Options:\n"
        << "  --width <px>              Initial window / fullscreen width (default: 1280)\n"
        << "  --height <px>             Initial window / fullscreen height (default: 720)\n"
        << "  --mode <name>             windowed | borderless | fullscreen (default: windowed)\n"
        << "  --refresh-hz <hz>         Target refresh rate for fullscreen mode (0 = desktop)\n"
        << "  --aspect <name>           square | 8:7 (default: square)\n"
        << "  --rom <path>              Play a trusted local cartridge (no saves or captures)\n"
        << "  --scene <name>            native (experimental) | calibration | grid | motion\n"
        << "  --hud / --no-hud          Overlay (default: off in native, on elsewhere)\n"
        << "  --vsync / --no-vsync      Enable (1) or disable (0) VSync (default: 1)\n"
        << "  --vsync-interval <n>      VSync interval: -1 (adaptive), 0 (off), 1, or 2\n"
        << "  --warmup-frames <n>       Positive frames skipped before recording benchmark\n"
        << "  --max-frames <n>          Exit after n emulated frames or n demo presentations\n"
        << "  --deterministic-ticks <n> Advance scene exactly n ticks and freeze for capture\n"
        << "  --offscreen-size <WxH>    Render single GPU offscreen target (e.g. 7680x4320)\n"
        << "  --capture-bmp <path>      Save presented or offscreen frame as BMP\n"
        << "  --benchmark-json <path>   Write frametime/percentile telemetry JSON\n"
        << "  --benchmark-native        Measure generated code without SDL and print JSON\n"
        << "  --info-json               Print renderer capabilities as JSON and exit\n"
        << "  --version                 Print version and exit\n"
        << "  -h, --help                Show this help and exit\n"
        << "\n"
        << "Cartridge controls: D-pad / arrows, Z X A S = B A Y X, D C = L R, Enter / Right Shift = Start / Select\n"
        << "P / Space pauses, R resets. Gamepads use the SNES button positions.\n"
        << "Demo controls and window shortcuts:\n"
        << "  WASD / Arrows             Move pixel crosshair\n"
        << "  Tab                       Cycle scene (Native / Calibration / Grid / Motion)\n"
        << "  P / Space                 Pause or resume animation\n"
        << "  R                         Reset demo state\n"
        << "  F1                        Toggle diagnostic HUD overlay\n"
        << "  F2                        Toggle aspect ratio (1:1 / 8:7)\n"
        << "  F3                        Toggle VSync (1 / 0)\n"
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

bool parse_u64(std::string_view text, std::uint64_t& out) {
    std::uint64_t value = 0;
    const char* begin = text.data();
    const char* end = begin + text.size();
    const auto [ptr, ec] = std::from_chars(begin, end, value);
    if (ec != std::errc{} || ptr != end) {
        return false;
    }
    out = value;
    return true;
}

bool parse_positive_float(std::string_view text, float& out) {
    if (text.empty()) {
        return false;
    }
    std::string copy{text};
    char* end = nullptr;
    const float value = std::strtof(copy.c_str(), &end);
    if (end != copy.c_str() + copy.size() || !std::isfinite(value) || value < 0.0f) {
        return false;
    }
    out = value;
    return true;
}

bool parse_size_wxh(std::string_view text, ebn::Size2i& out) {
    std::size_t sep = text.find('x');
    if (sep == std::string_view::npos) {
        sep = text.find('X');
    }
    if (sep == std::string_view::npos) {
        return false;
    }
    std::int32_t w = 0;
    std::int32_t h = 0;
    if (!parse_positive_i32(text.substr(0, sep), w) ||
        !parse_positive_i32(text.substr(sep + 1), h)) {
        return false;
    }
    out = ebn::Size2i{w, h};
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
        if (arg == "--rom" || (!arg.empty() && arg.front() != '-')) {
            std::string_view val = arg;
            if (opts.cartridge || (arg == "--rom" && !need_value(val)) || val.empty()) {
                error = "Specify one cartridge file.";
                return false;
            }
            opts.cartridge = std::filesystem::path(std::u8string(val.begin(), val.end()));
        } else if (arg == "--info-json") {
            opts.show_info_json = true;
        } else if (arg == "--benchmark-native") {
            opts.benchmark_native = true;
        } else if (arg == "--hud") {
            opts.hud_override = true;
        } else if (arg == "--no-hud") {
            opts.hud_override = false;
        } else if (arg == "--vsync") {
            opts.host.vsync_interval = 1;
        } else if (arg == "--no-vsync") {
            opts.host.vsync_interval = 0;
        } else if (arg == "--vsync-interval") {
            std::string_view val;
            if (!need_value(val)) {
                return false;
            }
            int parsed = 0;
            const auto [ptr, ec] = std::from_chars(val.data(), val.data() + val.size(), parsed);
            if (ec != std::errc{} || ptr != val.data() + val.size() ||
                (parsed != -1 && parsed != 0 && parsed != 1 && parsed != 2)) {
                error = "Invalid --vsync-interval (expected -1, 0, 1, or 2).";
                return false;
            }
            opts.host.vsync_interval = parsed;
        } else if (arg == "--width") {
            std::string_view val;
            if (!need_value(val) || !parse_positive_i32(val, opts.host.window_size.width)) {
                error = "Invalid --width value (expected positive integer).";
                return false;
            }
            opts.explicit_size = true;
        } else if (arg == "--height") {
            std::string_view val;
            if (!need_value(val) || !parse_positive_i32(val, opts.host.window_size.height)) {
                error = "Invalid --height value (expected positive integer).";
                return false;
            }
            opts.explicit_size = true;
        } else if (arg == "--refresh-hz") {
            std::string_view val;
            if (!need_value(val) || !parse_positive_float(val, opts.host.refresh_hz)) {
                error = "Invalid --refresh-hz value (expected non-negative number).";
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
            opts.explicit_scene = true;
            std::string_view val;
            if (!need_value(val)) {
                return false;
            }
            if (val == "native") {
                opts.scene = ebn::SceneKind::Native;
            } else if (val == "calibration") {
                opts.scene = ebn::SceneKind::Calibration;
            } else if (val == "grid") {
                opts.scene = ebn::SceneKind::Grid;
            } else if (val == "motion") {
                opts.scene = ebn::SceneKind::Motion;
            } else {
                error = "Invalid --scene value (expected native, calibration, grid, or motion).";
                return false;
            }
        } else if (arg == "--warmup-frames") {
            std::string_view val;
            if (!need_value(val) || !parse_u64(val, opts.warmup_frames)) {
                error = "Invalid --warmup-frames value (expected non-negative integer).";
                return false;
            }
            opts.explicit_warmup = true;
        } else if (arg == "--max-frames") {
            std::string_view val;
            if (!need_value(val) || !parse_u64(val, opts.max_frames) || opts.max_frames == 0U) {
                error = "Invalid --max-frames value (expected positive integer).";
                return false;
            }
        } else if (arg == "--deterministic-ticks") {
            std::string_view val;
            std::uint64_t ticks = 0;
            if (!need_value(val) || !parse_u64(val, ticks)) {
                error = "Invalid --deterministic-ticks value (expected non-negative integer).";
                return false;
            }
            opts.deterministic_ticks = ticks;
        } else if (arg == "--offscreen-size") {
            std::string_view val;
            ebn::Size2i sz{};
            if (!need_value(val) || !parse_size_wxh(val, sz)) {
                error = "Invalid --offscreen-size (expected WxH, e.g. 7680x4320).";
                return false;
            }
            opts.offscreen_size = sz;
        } else if (arg == "--capture-bmp") {
            std::string_view val;
            if (!need_value(val) || val.empty()) {
                error = "Invalid --capture-bmp path.";
                return false;
            }
            opts.capture_bmp = std::filesystem::path(val);
        } else if (arg == "--benchmark-json") {
            std::string_view val;
            if (!need_value(val) || val.empty()) {
                error = "Invalid --benchmark-json path.";
                return false;
            }
            opts.benchmark_json = std::filesystem::path(val);
        } else {
            error = std::string("Unknown option: ") + std::string(arg);
            return false;
        }
    }

    if (opts.explicit_size && opts.host.mode == ebn::WindowMode::ExclusiveFullscreen) {
        opts.host.fullscreen_size = opts.host.window_size;
    }
    if (opts.cartridge && (opts.explicit_scene || opts.benchmark_native || opts.show_info_json ||
            opts.benchmark_json || opts.capture_bmp || opts.offscreen_size || opts.deterministic_ticks ||
            opts.hud_override || opts.explicit_warmup)) {
        error = "Cartridge mode cannot be combined with demo, capture or benchmark options.";
        return false;
    }
    if (opts.benchmark_json.has_value() && !opts.explicit_warmup) {
        opts.warmup_frames = 10U;
    }
    if (opts.offscreen_size.has_value() && !opts.capture_bmp.has_value()) {
        error = "--offscreen-size requires --capture-bmp <path>.";
        return false;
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

std::string json_escape(std::string_view input) {
    std::string out;
    out.reserve(input.size() + 4U);
    for (char c : input) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default: out.push_back(c); break;
        }
    }
    return out;
}

bool write_benchmark_json(
    const std::filesystem::path& path,
    const ebn::WindowHost& host,
    const AppOptions& opts,
    const ebn::ViewportLayout& layout,
    const ebn::PercentileStats& stats,
    std::uint64_t warmup_skipped,
    std::uint64_t frames_presented,
    std::uint64_t logic_steps_total,
    std::uint64_t delta_clamped_frames,
    std::uint64_t steps_clamped_frames,
    double budget_ms) {
    std::error_code ec;
    if (path.has_parent_path()) {
        std::filesystem::create_directories(path.parent_path(), ec);
        if (ec) {
            return false;
        }
    }
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) {
        return false;
    }
    out << std::fixed << std::setprecision(4)
        << "{\n"
        << "  \"schema_version\": 1,\n"
        << "  \"version\": \"" << json_escape(ebn::kAppVersion) << "\",\n"
        << "  \"video_driver\": \"" << json_escape(host.video_driver_name()) << "\",\n"
        << "  \"renderer_name\": \"" << json_escape(host.renderer_name()) << "\",\n"
        << "  \"nearest_scale_mode_verified\": " << (host.verify_nearest_scale_mode() ? "true" : "false") << ",\n"
        << "  \"max_texture_size\": " << host.max_texture_size() << ",\n"
        << "  \"window_mode\": \"" << ebn::window_mode_label(host.window_mode()) << "\",\n"
        << "  \"offscreen\": " << (opts.offscreen_size.has_value() ? "true" : "false") << ",\n"
        << "  \"window_width\": " << host.window_size().width << ",\n"
        << "  \"window_height\": " << host.window_size().height << ",\n"
        << "  \"output_width\": " << layout.output.width << ",\n"
        << "  \"output_height\": " << layout.output.height << ",\n"
        << "  \"requested_refresh_hz\": " << static_cast<double>(opts.host.refresh_hz) << ",\n"
        << "  \"display_refresh_hz\": " << static_cast<double>(host.display_refresh_hz()) << ",\n"
        << "  \"requested_vsync\": " << opts.host.vsync_interval << ",\n"
        << "  \"actual_vsync\": " << host.vsync_interval() << ",\n"
        << "  \"aspect\": \"" << ebn::aspect_mode_label(layout.aspect) << "\",\n"
        << "  \"aspect_ratio_error\": " << ebn::aspect_ratio_error(layout) << ",\n"
        << "  \"scene\": \"" << ebn::scene_kind_label(opts.scene) << "\",\n"
        << "  \"viewport\": {\n"
        << "    \"x\": " << layout.dest.x << ",\n"
        << "    \"y\": " << layout.dest.y << ",\n"
        << "    \"width\": " << layout.dest.width << ",\n"
        << "    \"height\": " << layout.dest.height << ",\n"
        << "    \"scale\": " << layout.scale << ",\n"
        << "    \"integer_exact\": " << (layout.integer_exact ? "true" : "false") << ",\n"
        << "    \"downscaled\": " << (layout.downscaled ? "true" : "false") << "\n"
        << "  },\n"
        << "  \"frames_presented\": " << frames_presented << ",\n"
        << "  \"warmup_frames_target\": " << opts.warmup_frames << ",\n"
        << "  \"warmup_frames_skipped\": " << warmup_skipped << ",\n"
        << "  \"measured_frames\": " << stats.sample_count << ",\n"
        << "  \"fps\": " << stats.fps << ",\n"
        << "  \"avg_ms\": " << stats.avg_ms << ",\n"
        << "  \"min_ms\": " << stats.min_ms << ",\n"
        << "  \"p50_ms\": " << stats.p50_ms << ",\n"
        << "  \"p95_ms\": " << stats.p95_ms << ",\n"
        << "  \"p99_ms\": " << stats.p99_ms << ",\n"
        << "  \"max_ms\": " << stats.max_ms << ",\n"
        << "  \"jitter_p99_p50_ms\": " << stats.jitter_p99_p50_ms << ",\n"
        << "  \"budget_ms\": " << budget_ms << ",\n"
        << "  \"spike_threshold_ms\": " << (budget_ms * 1.5) << ",\n"
        << "  \"over_budget_count\": " << stats.over_budget_count << ",\n"
        << "  \"logic_steps_total\": " << logic_steps_total << ",\n"
        << "  \"delta_clamped_frames\": " << delta_clamped_frames << ",\n"
        << "  \"steps_clamped_frames\": " << steps_clamped_frames << "\n"
        << "}\n";
    return out.good();
}

bool handle_window(ebn::WindowHost& host, const ebn::HostEvents& events, ebn::AspectMode& aspect) {
    if (events.toggle_aspect) {
        aspect = (aspect == ebn::AspectMode::Square1x1)
                     ? ebn::AspectMode::Par8x7
                     : ebn::AspectMode::Square1x1;
    }
    if (events.toggle_vsync) {
        (void)host.set_vsync_interval(host.vsync_enabled() ? 0 : 1);
    }
    if (events.toggle_borderless) {
        const auto target = (host.window_mode() == ebn::WindowMode::Borderless)
                                ? ebn::WindowMode::Windowed
                                : ebn::WindowMode::Borderless;
        (void)host.set_window_mode(target);
    }
    if (events.toggle_fullscreen) {
        const auto target = (host.window_mode() == ebn::WindowMode::ExclusiveFullscreen)
                                ? ebn::WindowMode::Windowed
                                : ebn::WindowMode::ExclusiveFullscreen;
        (void)host.set_window_mode(target);
    }
    if (events.cycle_mode) {
        (void)host.set_window_mode(next_window_mode(host.window_mode()));
    }
    if (events.escape_pressed) {
        if (host.window_mode() != ebn::WindowMode::Windowed) {
            (void)host.set_window_mode(ebn::WindowMode::Windowed);
        } else {
            return false;
        }
    }
    return true;
}

int play(const AppOptions& opts) {
    using namespace ebn;
    const auto path = opts.cartridge ? *opts.cartridge : WindowHost::choose_cartridge();
    if (path.empty()) {
        return 0;
    }
    auto snes = SnesRuntime::open(path);
    HostConfig config = opts.host;
    config.framebuffer_size = snes.video().size();
    const char* region = snes.period_ns() == kNtscStepNs ? "NTSC" : "PAL";
    config.title += std::string(" | SNES ") + region + " | P Pause | R Reset | F11 Fullscreen";
    std::string error;
    auto host = WindowHost::create(config, &error);
    if (!host) {
        throw std::runtime_error(error);
    }
    if (!host->start_player_io(SnesRuntime::sample_rate)) {
        std::cerr << "No playback device. Continuing without sound.\n";
    }

    auto aspect = opts.aspect;
    FrameClock clock({snes.period_ns()});
    const auto start = WindowHost::monotonic_now_ns();
    clock.reset(start);
    std::uint64_t frames = 0;
    bool paused = false;
    bool redraw = true;
    std::cout << "SNES | LakeSnes interpreter | " << region << " | " << snes.period_ns() << " ns/frame\n";
    while (opts.max_frames == 0 || frames < opts.max_frames) {
        const auto events = host->poll_events();
        if (events.quit_requested || !handle_window(*host, events, aspect)) {
            break;
        }
        const auto now = WindowHost::monotonic_now_ns();
        if (events.demo.pause_pressed || events.demo.reset_pressed) {
            paused = !paused && !events.demo.reset_pressed;
            if (events.demo.reset_pressed) {
                snes.reset();
            }
            host->clear_audio();
            clock.reset(now);
            redraw = true;
        }
        const auto tick = clock.advance(now);
        if (!paused && tick.steps != 0) {
            const auto buttons = host->joypad();
            for (std::uint32_t i = 0; i < tick.steps; ++i) {
                snes.run_frame(buttons);
                host->queue_audio(snes.audio());
                if (++frames == opts.max_frames) {
                    break;
                }
            }
            redraw = true;
        }
        if (redraw || events.resized || events.toggle_aspect || host->vsync_enabled()) {
            const auto layout = compute_viewport(snes.logical_size(), host->drawable_size(), aspect);
            if (!host->present(snes.video(), layout)) {
                throw std::runtime_error("Classic presentation failed.");
            }
            redraw = false;
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(paused ? 8 : 1));
        }
    }
    std::cout << "Emulated frames: " << frames << " | elapsed ns: "
              << WindowHost::monotonic_now_ns() - start << '\n';
    return 0;
}

int benchmark_native() {
    using namespace ebn::cpu;
    using Clock = std::chrono::steady_clock;
    constexpr std::uint32_t warmup = 4096;
    constexpr std::uint32_t runs = 1U << 20;
    Memory ram{};
    const auto batch = [&ram](std::uint32_t iterations) {
        std::uint64_t checksum = 0;
        for (std::uint32_t i = 0; i < iterations; ++i) {
            Cpu cpu{};
            ram[0x2000] = static_cast<std::uint8_t>(i);
            const Execution result = run_series(cpu, ram, 64);
            if (result.reason != Stop::Stopped || result.instructions != 34) {
                return std::uint64_t{0};
            }
            checksum += cpu.a;
        }
        return checksum;
    };
    // For every 256 inputs, (6 * input) mod 256 visits each even byte twice.
    constexpr auto mean = std::uint64_t{127};
    if (batch(warmup) != mean * warmup) {
        std::cerr << "Native warmup failed.\n";
        return 1;
    }
    const auto start = Clock::now();
    const auto checksum = batch(runs);
    const auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - start);
    if (ns.count() <= 0 || checksum != mean * runs) {
        std::cerr << "Invalid timing or native checksum.\n";
        return 1;
    }
    std::cout << std::fixed << std::setprecision(3)
              << "{\"warmup_runs\":" << warmup << ",\"runs\":" << runs
              << ",\"instructions_per_run\":34,\"elapsed_ns\":" << ns.count()
              << ",\"ns_per_run\":" << static_cast<double>(ns.count()) / runs
              << ",\"checksum\":" << checksum << "}\n";
    return 0;
}

}  // namespace

int run_app(int argc, char** argv) {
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

    if (opts.benchmark_native) {
        return benchmark_native();
    }

    if (opts.cartridge || (!opts.explicit_scene && !opts.show_info_json && !opts.offscreen_size &&
                           !opts.benchmark_json && !opts.capture_bmp && !opts.deterministic_ticks)) {
        try {
            return play(opts);
        } catch (const std::exception& e) {
            std::cerr << "SNES: " << e.what() << '\n';
            if (!opts.cartridge) {
                ebn::WindowHost::show_error(e.what());
            }
            return 1;
        }
    }

    if (opts.offscreen_size.has_value() || opts.show_info_json) {
        opts.host.start_hidden = true;
        opts.host.mode = ebn::WindowMode::Windowed;
        opts.host.window_size = ebn::Size2i{320, 240};
    }

    std::string host_error;
    auto host = ebn::WindowHost::create(opts.host, &host_error);
    if (!host) {
        std::cerr << "Initialization failed: " << host_error << '\n';
        return 1;
    }

    if (opts.show_info_json) {
        std::cout << std::fixed << std::setprecision(2)
                  << "{\n"
                  << "  \"version\": \"" << json_escape(ebn::kAppVersion) << "\",\n"
                  << "  \"video_driver\": \"" << json_escape(host->video_driver_name()) << "\",\n"
                  << "  \"renderer_name\": \"" << json_escape(host->renderer_name()) << "\",\n"
                  << "  \"max_texture_size\": " << host->max_texture_size() << ",\n"
                  << "  \"nearest_scale_mode_verified\": "
                  << (host->verify_nearest_scale_mode() ? "true" : "false") << ",\n"
                  << "  \"display_refresh_hz\": " << static_cast<double>(host->display_refresh_hz()) << ",\n"
                  << "  \"actual_vsync\": " << host->vsync_interval() << ",\n"
                  << "  \"palette_size\": " << ebn::scene_palette().size() << "\n"
                  << "}\n";
        return 0;
    }

    ebn::Framebuffer fb{ebn::kFramebufferSize};
    ebn::Framebuffer hud_fb{ebn::kHudSize};
    ebn::DemoScene scene{};
    scene.set_scene(opts.scene);
    if (opts.scene == ebn::SceneKind::Native) {
        const auto& series = scene.series();
        std::cout << "65C816 series:";
        for (const auto value : series.sums) {
            std::cout << ' ' << static_cast<unsigned>(value);
        }
        std::cout << " | A=" << static_cast<unsigned>(series.cpu.a)
                  << " | instructions=" << series.execution.instructions << '\n';
        if (!series.matches_reference()) {
            std::cerr << "Native state differs from the expected series.\n";
            return 1;
        }
    }

    if (opts.deterministic_ticks.has_value()) {
        const ebn::DemoInput empty{};
        for (std::uint64_t t = 0; t < *opts.deterministic_ticks; ++t) {
            scene.update(empty);
        }
    }

    if (opts.offscreen_size.has_value()) {
        const ebn::ViewportLayout layout =
            ebn::compute_viewport(ebn::kFramebufferSize, *opts.offscreen_size, opts.aspect);
        scene.render(fb);
        const bool show_hud = opts.hud_override.value_or(opts.scene != ebn::SceneKind::Native);
        if (show_hud) {
            ebn::HudInfo hud{};
            hud.layout = layout;
            hud.refresh_hz = host->display_refresh_hz();
            hud.vsync_interval = host->vsync_interval();
            hud.window_mode = "OFF";
            hud.renderer_name = host->renderer_name();
            hud.scene = scene.scene();
            ebn::render_hud(hud_fb, hud);
        }
        const ebn::Nanoseconds t0 = ebn::WindowHost::monotonic_now_ns();
        std::string err;
        if (!host->render_offscreen_bmp(
                *opts.offscreen_size,
                fb,
                layout,
                show_hud ? &hud_fb : nullptr,
                *opts.capture_bmp,
                &err)) {
            std::cerr << "Offscreen render failed: " << err << '\n';
            return 1;
        }
        const ebn::Nanoseconds dt = ebn::WindowHost::monotonic_now_ns() - t0;
        if (opts.benchmark_json.has_value()) {
            const ebn::Nanoseconds one[1] = {dt > 0 ? dt : 1};
            const auto stats = ebn::compute_percentiles(one);
            (void)write_benchmark_json(
                *opts.benchmark_json, *host, opts, layout, stats, 0U, 1U, scene.tick_count(), 0U, 0U, 0.0);
        }
        return 0;
    }

    ebn::FrameClock clock{};
    clock.reset(ebn::WindowHost::monotonic_now_ns());
    ebn::FrameMetrics metrics{};
    const std::size_t reserve_n =
        (opts.benchmark_json.has_value() && opts.max_frames > 0U)
            ? static_cast<std::size_t>(opts.max_frames)
            : 0U;
    ebn::FrameRecorder recorder{opts.warmup_frames, reserve_n};

    ebn::AspectMode aspect = opts.aspect;
    auto hud_override = opts.hud_override;
    bool pending_pause = false;
    bool pending_toggle_scene = false;
    bool pending_reset = false;
    bool cli_captured = false;
    const bool freeze_scene = opts.deterministic_ticks.has_value();
    std::uint64_t frames_presented = 0;
    std::uint64_t delta_clamped_frames = 0;
    std::uint64_t steps_clamped_frames = 0;
    ebn::ViewportLayout last_layout{};

    bool running = true;
    while (running) {
        const ebn::Nanoseconds now_ns = ebn::WindowHost::monotonic_now_ns();
        const ebn::FrameTick tick = clock.advance(now_ns);
        metrics.record_frame(tick.raw_delta_ns);
        if (opts.benchmark_json.has_value()) {
            recorder.record(tick.raw_delta_ns);
        }
        if (tick.delta_clamped) {
            ++delta_clamped_frames;
        }
        if (tick.steps_clamped) {
            ++steps_clamped_frames;
        }

        const ebn::HostEvents events = host->poll_events();
        if (events.quit_requested) {
            break;
        }
        if (events.toggle_hud) {
            hud_override = !hud_override.value_or(scene.scene() != ebn::SceneKind::Native);
        }
        if (!handle_window(*host, events, aspect)) {
            break;
        }

        pending_pause = pending_pause || events.demo.pause_pressed;
        pending_toggle_scene = pending_toggle_scene || events.demo.toggle_scene_pressed;
        pending_reset = pending_reset || events.demo.reset_pressed;

        const ebn::ViewportLayout layout =
            ebn::compute_viewport(ebn::kFramebufferSize, host->drawable_size(), aspect);
        last_layout = layout;

        std::optional<ebn::Point2i> pointer_fb{};
        if (const auto logical = host->pointer_logical(); logical.has_value()) {
            const ebn::Point2i drawable_pos =
                ebn::window_to_drawable(*logical, host->window_size(), host->drawable_size());
            pointer_fb = ebn::drawable_to_framebuffer(drawable_pos, layout);
        }

        if (!freeze_scene) {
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
        }

        scene.render(fb);
        const bool show_hud = hud_override.value_or(scene.scene() != ebn::SceneKind::Native);
        if (show_hud) {
            ebn::HudInfo hud{};
            hud.metrics = metrics.snapshot();
            hud.layout = layout;
            hud.refresh_hz = host->display_refresh_hz();
            hud.vsync_interval = host->vsync_interval();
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
        } else if (!host->vsync_enabled() && !opts.benchmark_json.has_value()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }

    if (opts.benchmark_json.has_value()) {
        double budget_ms = 0.0;
        const float hz = host->display_refresh_hz();
        const int vs = host->vsync_interval();
        if (hz >= 1.0f && vs > 0) {
            budget_ms = (1000.0 * static_cast<double>(vs)) / static_cast<double>(hz);
        }
        const ebn::Nanoseconds budget_ns =
            (budget_ms > 0.0)
                ? static_cast<ebn::Nanoseconds>(
                      std::llround(budget_ms * 1.5 * static_cast<double>(ebn::kNanosecondsPerMillisecond)))
                : 0;
        const auto stats = recorder.summarize(budget_ns);
        if (!write_benchmark_json(
                *opts.benchmark_json,
                *host,
                opts,
                last_layout,
                stats,
                recorder.warmup_frames_skipped(),
                frames_presented,
                clock.total_steps(),
                delta_clamped_frames,
                steps_clamped_frames,
                budget_ms)) {
            std::cerr << "Warning: failed to write benchmark JSON.\n";
        }
    }

    return 0;
}

#if defined(_WIN32) && defined(_MSC_VER)
// The Windows CRT's narrow argv cannot round-trip all local filenames.
int wmain(int argc, wchar_t** wide) {
    std::vector<std::string> utf8;
    std::vector<char*> argv;
    utf8.reserve(static_cast<std::size_t>(argc));
    for (int i = 0; i < argc; ++i) {
        const auto arg = std::filesystem::path(wide[i]).u8string();
        utf8.emplace_back(reinterpret_cast<const char*>(arg.data()), arg.size());
        argv.push_back(utf8.back().data());
    }
    return run_app(argc, argv.data());
}
#else
int main(int argc, char** argv) {
    return run_app(argc, argv);
}
#endif

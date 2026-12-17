#pragma once

#include "core/types.hpp"
#include "presentation/demo_scene.hpp"
#include "presentation/framebuffer.hpp"
#include "presentation/viewport.hpp"

#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <span>
#include <string>

namespace ebn {

enum class WindowMode : std::uint8_t {
    Windowed,
    Borderless,
    ExclusiveFullscreen,
};

[[nodiscard]] constexpr const char* window_mode_label(WindowMode mode) noexcept {
    switch (mode) {
        case WindowMode::Windowed:
            return "WIN";
        case WindowMode::Borderless:
            return "BDR";
        case WindowMode::ExclusiveFullscreen:
            return "FS";
    }
    return "WIN";
}

struct HostConfig {
    std::string title{"EarthBound Native - v0.3.0"};
    Size2i window_size{1280, 720};
    Size2i min_window_size{kFramebufferWidth, kFramebufferHeight};
    Size2i framebuffer_size{kFramebufferSize};
    Size2i hud_size{kHudSize};
    // Optional target mode/refresh used when entering ExclusiveFullscreen (0 = desktop).
    Size2i fullscreen_size{0, 0};
    float refresh_hz{0.0f};
    WindowMode mode{WindowMode::Windowed};
    // 0 = off, 1 = every vblank, 2 = every 2nd vblank, -1 = adaptive (falls back to 1).
    int vsync_interval{1};
    bool start_hidden{false};
};

struct HostEvents {
    bool quit_requested{false};
    bool resized{false};
    bool toggle_hud{false};
    bool toggle_aspect{false};
    bool toggle_vsync{false};
    bool toggle_borderless{false};
    bool toggle_fullscreen{false};
    bool cycle_mode{false};
    bool capture_requested{false};
    bool escape_pressed{false};
    DemoInput demo{};
};

// Thin RAII wrapper over the SDL3 window, event pump, and nearest-neighbor renderer.
// SDL3 headers remain strictly encapsulated inside host.cpp.
class WindowHost {
public:
    [[nodiscard]] static std::unique_ptr<WindowHost> create(
        const HostConfig& config,
        std::string* error_out = nullptr);

    ~WindowHost();

    WindowHost(const WindowHost&) = delete;
    WindowHost& operator=(const WindowHost&) = delete;
    WindowHost(WindowHost&&) noexcept;
    WindowHost& operator=(WindowHost&&) noexcept;

    [[nodiscard]] HostEvents poll_events();

    [[nodiscard]] static std::filesystem::path choose_cartridge();
    static void show_error(const char* message);
    bool start_player_io(int sample_rate);
    [[nodiscard]] std::uint16_t joypad() const noexcept;
    void queue_audio(std::span<const std::int16_t> samples);
    void clear_audio();

    bool set_window_mode(WindowMode mode);
    bool set_vsync_interval(int interval);
    bool resize(Size2i logical_size);

    // Presents the framebuffer (and optional HUD overlay). When capture_bmp_path is
    // provided, the rendered frame is read back prior to SDL_RenderPresent.
    bool present(
        const Framebuffer& fb,
        const ViewportLayout& layout,
        const Framebuffer* hud_fb = nullptr,
        const std::filesystem::path* capture_bmp_path = nullptr,
        std::string* capture_error_out = nullptr);

    // Renders using the identical nearest-neighbor SDL_Renderer pipeline into a
    // temporary GPU offscreen render target (e.g., 7680x4320 8K) and saves a BMP.
    bool render_offscreen_bmp(
        Size2i target_size,
        const Framebuffer& fb,
        const ViewportLayout& layout,
        const Framebuffer* hud_fb,
        const std::filesystem::path& capture_bmp_path,
        std::string* error_out = nullptr);

    [[nodiscard]] Size2i window_size() const noexcept;
    [[nodiscard]] Size2i drawable_size() const noexcept;
    [[nodiscard]] WindowMode window_mode() const noexcept;
    [[nodiscard]] int vsync_interval() const noexcept;
    [[nodiscard]] bool vsync_enabled() const noexcept { return vsync_interval() != 0; }
    [[nodiscard]] float display_refresh_hz() const noexcept;
    [[nodiscard]] std::int32_t max_texture_size() const noexcept;
    [[nodiscard]] bool verify_nearest_scale_mode() const noexcept;
    [[nodiscard]] std::optional<Point2f> pointer_logical() const noexcept;
    [[nodiscard]] const char* renderer_name() const noexcept;
    [[nodiscard]] const char* video_driver_name() const noexcept;

    [[nodiscard]] static Nanoseconds monotonic_now_ns() noexcept;

private:
    struct Impl;
    explicit WindowHost(std::unique_ptr<Impl> impl) noexcept;

    std::unique_ptr<Impl> impl_;
};

}  // namespace ebn

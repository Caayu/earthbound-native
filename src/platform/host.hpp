#pragma once

#include "core/types.hpp"
#include "presentation/demo_scene.hpp"
#include "presentation/framebuffer.hpp"
#include "presentation/viewport.hpp"

#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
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
    std::string title{"EarthBound Native - v0.1.0-c"};
    Size2i window_size{1280, 720};
    Size2i min_window_size{kFramebufferWidth, kFramebufferHeight};
    Size2i framebuffer_size{kFramebufferSize};
    Size2i hud_size{kHudSize};
    WindowMode mode{WindowMode::Windowed};
    bool vsync{true};
    bool start_hidden{false};
};

struct HostEvents {
    bool quit_requested{false};
    bool resized{false};
    bool toggle_hud{false};
    bool toggle_aspect{false};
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

    bool set_window_mode(WindowMode mode);
    bool resize(Size2i logical_size);

    // Presents the framebuffer (and optional HUD overlay). When capture_bmp_path is
    // provided, the rendered frame is read back prior to SDL_RenderPresent.
    bool present(
        const Framebuffer& fb,
        const ViewportLayout& layout,
        const Framebuffer* hud_fb = nullptr,
        const std::filesystem::path* capture_bmp_path = nullptr,
        std::string* capture_error_out = nullptr);

    [[nodiscard]] Size2i window_size() const noexcept;
    [[nodiscard]] Size2i drawable_size() const noexcept;
    [[nodiscard]] WindowMode window_mode() const noexcept;
    [[nodiscard]] bool vsync_enabled() const noexcept;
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

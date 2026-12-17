#pragma once

#include "core/clock.hpp"
#include "core/series.hpp"
#include "core/types.hpp"
#include "presentation/framebuffer.hpp"
#include "presentation/viewport.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>

namespace ebn {

inline constexpr std::int32_t kHudWidth = 248;
inline constexpr std::int32_t kHudHeight = 61;
inline constexpr Size2i kHudSize{kHudWidth, kHudHeight};

enum class SceneKind : std::uint8_t {
    Calibration,
    Grid,
    Motion,
    Native,
};

[[nodiscard]] constexpr const char* scene_kind_label(SceneKind kind) noexcept {
    switch (kind) {
        case SceneKind::Calibration:
            return "CAL";
        case SceneKind::Grid:
            return "GRID";
        case SceneKind::Motion:
            return "MOT";
        case SceneKind::Native:
            return "CPU";
    }
    return "CAL";
}

struct DemoInput {
    bool left{false};
    bool right{false};
    bool up{false};
    bool down{false};
    bool pause_pressed{false};
    bool toggle_scene_pressed{false};
    bool reset_pressed{false};
    std::optional<Point2i> pointer_fb{};
};

// Pure, deterministic, original procedural 256x224 pixel-art demonstration.
class DemoScene {
public:
    DemoScene() noexcept;

    void reset() noexcept;
    void set_scene(SceneKind kind) noexcept { scene_ = kind; }

    void update(const DemoInput& input) noexcept;
    void render(Framebuffer& fb) const noexcept;

    [[nodiscard]] SceneKind scene() const noexcept { return scene_; }
    [[nodiscard]] const cpu::SeriesResult& series() const noexcept { return series_; }
    [[nodiscard]] bool paused() const noexcept { return paused_; }
    [[nodiscard]] Point2i cursor_position() const noexcept { return cursor_; }
    [[nodiscard]] Point2i beacon_position() const noexcept { return beacon_; }
    [[nodiscard]] std::int32_t motion_bar_x() const noexcept;
    [[nodiscard]] std::uint64_t tick_count() const noexcept { return tick_count_; }

private:
    void render_calibration(Framebuffer& fb) const noexcept;
    void render_grid(Framebuffer& fb) const noexcept;
    void render_motion(Framebuffer& fb) const noexcept;

    void render_native(Framebuffer& fb) const noexcept;

    cpu::SeriesResult series_{cpu::sample_series()};
    SceneKind scene_{SceneKind::Calibration};
    bool paused_{false};
    std::uint64_t tick_count_{0};
    Point2i cursor_{128, 106};
    Point2i beacon_{92, 92};
    std::int32_t beacon_vx_{1};
    std::int32_t beacon_vy_{1};
    std::array<Point2i, 6> trail_{};
    std::optional<Point2i> pointer_fb_{};
};

// Complete discrete ARGB8888 palette emitted across all procedural demo scenes.
[[nodiscard]] std::span<const Argb32> scene_palette() noexcept;

struct HudInfo {
    MetricsSnapshot metrics{};
    ViewportLayout layout{};
    float refresh_hz{0.0f};
    int vsync_interval{1};
    const char* window_mode{"WIN"};
    const char* renderer_name{"N/A"};
    SceneKind scene{SceneKind::Calibration};
    bool paused{false};
};

[[nodiscard]] std::array<std::string, 6> format_hud_lines(const HudInfo& info);
void render_hud(Framebuffer& hud_fb, const HudInfo& info);

}  // namespace ebn

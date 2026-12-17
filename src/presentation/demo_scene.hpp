#pragma once

#include "core/clock.hpp"
#include "core/types.hpp"
#include "presentation/framebuffer.hpp"
#include "presentation/viewport.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <string>

namespace ebn {

inline constexpr std::int32_t kHudWidth = 248;
inline constexpr std::int32_t kHudHeight = 52;
inline constexpr Size2i kHudSize{kHudWidth, kHudHeight};

enum class SceneKind : std::uint8_t {
    Calibration,
    Grid,
};

[[nodiscard]] constexpr const char* scene_kind_label(SceneKind kind) noexcept {
    switch (kind) {
        case SceneKind::Calibration:
            return "CAL";
        case SceneKind::Grid:
            return "GRID";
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
    [[nodiscard]] bool paused() const noexcept { return paused_; }
    [[nodiscard]] Point2i cursor_position() const noexcept { return cursor_; }
    [[nodiscard]] Point2i beacon_position() const noexcept { return beacon_; }
    [[nodiscard]] std::uint64_t tick_count() const noexcept { return tick_count_; }

private:
    void render_calibration(Framebuffer& fb) const noexcept;
    void render_grid(Framebuffer& fb) const noexcept;

    SceneKind scene_{SceneKind::Calibration};
    bool paused_{false};
    std::uint64_t tick_count_{0};
    Point2i cursor_{128, 112};
    Point2i beacon_{92, 92};
    std::int32_t beacon_vx_{1};
    std::int32_t beacon_vy_{1};
    std::array<Point2i, 6> trail_{};
    std::optional<Point2i> pointer_fb_{};
};

struct HudInfo {
    MetricsSnapshot metrics{};
    ViewportLayout layout{};
    const char* window_mode{"WIN"};
    const char* renderer_name{"N/A"};
    SceneKind scene{SceneKind::Calibration};
    bool paused{false};
};

[[nodiscard]] std::array<std::string, 5> format_hud_lines(const HudInfo& info);
void render_hud(Framebuffer& hud_fb, const HudInfo& info);

}  // namespace ebn

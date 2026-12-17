#pragma once

#include <cstdint>
#include <string_view>

namespace ebn {

using Nanoseconds = std::int64_t;
using Argb32 = std::uint32_t;

inline constexpr std::string_view kAppName = "EarthBound Native";
inline constexpr std::string_view kAppVersion = "0.1.0-c";

inline constexpr std::int32_t kFramebufferWidth = 256;
inline constexpr std::int32_t kFramebufferHeight = 224;

inline constexpr Nanoseconds kNanosecondsPerMillisecond = 1'000'000LL;
inline constexpr Nanoseconds kNanosecondsPerSecond = 1'000'000'000LL;

// SNES NTSC frame duration (~60.098814 Hz) rounded to integer nanoseconds.
inline constexpr Nanoseconds kNtscStepNs = 16'639'267LL;

struct Size2i {
    std::int32_t width{0};
    std::int32_t height{0};

    [[nodiscard]] constexpr bool is_valid() const noexcept {
        return width > 0 && height > 0;
    }

    [[nodiscard]] constexpr bool operator==(const Size2i&) const noexcept = default;
};

struct Point2i {
    std::int32_t x{0};
    std::int32_t y{0};

    [[nodiscard]] constexpr bool operator==(const Point2i&) const noexcept = default;
};

struct Point2f {
    double x{0.0};
    double y{0.0};

    [[nodiscard]] constexpr bool operator==(const Point2f&) const noexcept = default;
};

struct RectI {
    std::int32_t x{0};
    std::int32_t y{0};
    std::int32_t width{0};
    std::int32_t height{0};

    [[nodiscard]] constexpr bool is_empty() const noexcept {
        return width <= 0 || height <= 0;
    }

    [[nodiscard]] constexpr std::int32_t right() const noexcept {
        return x + width;
    }

    [[nodiscard]] constexpr std::int32_t bottom() const noexcept {
        return y + height;
    }

    [[nodiscard]] constexpr bool contains(Point2i p) const noexcept {
        return !is_empty() && p.x >= x && p.y >= y && p.x < right() && p.y < bottom();
    }

    [[nodiscard]] constexpr bool operator==(const RectI&) const noexcept = default;
};

inline constexpr Size2i kFramebufferSize{kFramebufferWidth, kFramebufferHeight};

[[nodiscard]] constexpr Argb32 pack_argb(
    std::uint8_t r,
    std::uint8_t g,
    std::uint8_t b,
    std::uint8_t a = 255U) noexcept {
    return (static_cast<Argb32>(a) << 24U) |
           (static_cast<Argb32>(r) << 16U) |
           (static_cast<Argb32>(g) << 8U) |
           static_cast<Argb32>(b);
}

[[nodiscard]] constexpr std::uint8_t channel_a(Argb32 color) noexcept {
    return static_cast<std::uint8_t>((color >> 24U) & 0xFFU);
}

[[nodiscard]] constexpr std::uint8_t channel_r(Argb32 color) noexcept {
    return static_cast<std::uint8_t>((color >> 16U) & 0xFFU);
}

[[nodiscard]] constexpr std::uint8_t channel_g(Argb32 color) noexcept {
    return static_cast<std::uint8_t>((color >> 8U) & 0xFFU);
}

[[nodiscard]] constexpr std::uint8_t channel_b(Argb32 color) noexcept {
    return static_cast<std::uint8_t>(color & 0xFFU);
}

}  // namespace ebn

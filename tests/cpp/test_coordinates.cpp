#include <catch2/catch_test_macros.hpp>

#include "presentation/viewport.hpp"

using namespace ebn;

TEST_CASE("window_to_drawable maps logical HiDPI coordinates accurately", "[coordinates]") {
    CHECK(window_to_drawable(Point2f{100.0, 50.0}, Size2i{1280, 720}, Size2i{1280, 720}) ==
          Point2i{100, 50});
    CHECK(window_to_drawable(Point2f{100.0, 50.0}, Size2i{1280, 720}, Size2i{1920, 1080}) ==
          Point2i{150, 75});
    CHECK(window_to_drawable(Point2f{99.9, 0.0}, Size2i{100, 100}, Size2i{200, 200}) ==
          Point2i{199, 0});
    CHECK(window_to_drawable(Point2f{10.0, 20.0}, Size2i{0, 100}, Size2i{200, 200}) ==
          Point2i{0, 0});
}

TEST_CASE("drawable_to_framebuffer maps exact texels and rejects margins", "[coordinates]") {
    const auto vp = compute_viewport(kFramebufferSize, Size2i{3840, 2160}, AspectMode::Square1x1);
    REQUIRE(vp.dest == RectI{768, 72, 2304, 2016});

    // Outside margins (pillarbox and letterbox).
    CHECK_FALSE(drawable_to_framebuffer(Point2i{767, 72}, vp).has_value());
    CHECK_FALSE(drawable_to_framebuffer(Point2i{768, 71}, vp).has_value());
    CHECK_FALSE(drawable_to_framebuffer(Point2i{3072, 72}, vp).has_value());
    CHECK_FALSE(drawable_to_framebuffer(Point2i{768, 2088}, vp).has_value());
    CHECK_FALSE(drawable_to_framebuffer(Point2i{-1, -1}, vp).has_value());

    // Exact 9x9 span of texel (0, 0).
    CHECK(drawable_to_framebuffer(Point2i{768, 72}, vp) == Point2i{0, 0});
    CHECK(drawable_to_framebuffer(Point2i{776, 80}, vp) == Point2i{0, 0});
    CHECK(drawable_to_framebuffer(Point2i{777, 72}, vp) == Point2i{1, 0});
    CHECK(drawable_to_framebuffer(Point2i{768, 81}, vp) == Point2i{0, 1});

    // Bottom-right texel (255, 223).
    CHECK(drawable_to_framebuffer(Point2i{3071, 2087}, vp) == Point2i{255, 223});
}

TEST_CASE("framebuffer_to_drawable_rect produces exact 9x9 tiles and round-trips", "[coordinates]") {
    const auto vp_sq = compute_viewport(kFramebufferSize, Size2i{3840, 2160}, AspectMode::Square1x1);
    CHECK(framebuffer_to_drawable_rect(Point2i{0, 0}, vp_sq) == RectI{768, 72, 9, 9});
    CHECK(framebuffer_to_drawable_rect(Point2i{255, 223}, vp_sq) == RectI{3063, 2079, 9, 9});
    CHECK(framebuffer_to_drawable_rect(Point2i{-1, 0}, vp_sq).is_empty());
    CHECK(framebuffer_to_drawable_rect(Point2i{256, 0}, vp_sq).is_empty());

    // Adjacent texels tile contiguously under both Square1x1 and Par8x7.
    for (const AspectMode mode : {AspectMode::Square1x1, AspectMode::Par8x7}) {
        const auto vp = compute_viewport(kFramebufferSize, Size2i{1920, 1080}, mode);
        std::int32_t expected_x = vp.dest.x;
        for (std::int32_t fx = 0; fx < kFramebufferWidth; ++fx) {
            const RectI r = framebuffer_to_drawable_rect(Point2i{fx, 10}, vp);
            REQUIRE(r.x == expected_x);
            REQUIRE(r.width >= 1);
            REQUIRE(r.height >= 1);
            expected_x = r.right();

            for (std::int32_t px = r.x; px < r.right(); ++px) {
                const auto back = drawable_to_framebuffer(Point2i{px, r.y}, vp);
                REQUIRE(back == Point2i{fx, 10});
            }
        }
        CHECK(expected_x == vp.dest.right());
    }
}

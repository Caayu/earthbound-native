#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "presentation/viewport.hpp"

#include <array>
#include <cstdlib>

using namespace ebn;

TEST_CASE("Square1x1 integer scaling matches standard resolutions from 1x through 8K", "[viewport]") {
    SECTION("720p") {
        const auto vp = compute_viewport(kFramebufferSize, Size2i{1280, 720});
        CHECK(vp.scale == 3);
        CHECK(vp.integer_exact);
        CHECK_FALSE(vp.downscaled);
        CHECK(vp.dest == RectI{256, 24, 768, 672});
        CHECK(aspect_ratio_error(vp) == Catch::Approx(0.0).margin(1e-12));
    }

    SECTION("1080p") {
        const auto vp = compute_viewport(kFramebufferSize, Size2i{1920, 1080});
        CHECK(vp.scale == 4);
        CHECK(vp.integer_exact);
        CHECK_FALSE(vp.downscaled);
        CHECK(vp.dest == RectI{448, 92, 1024, 896});
    }

    SECTION("1440p") {
        const auto vp = compute_viewport(kFramebufferSize, Size2i{2560, 1440});
        CHECK(vp.scale == 6);
        CHECK(vp.integer_exact);
        CHECK_FALSE(vp.downscaled);
        CHECK(vp.dest == RectI{512, 48, 1536, 1344});
    }

    SECTION("4K UHD 3840x2160 matches ADR-0002 (9x = 2304x2016)") {
        const auto vp = compute_viewport(kFramebufferSize, Size2i{3840, 2160});
        CHECK(vp.scale == 9);
        CHECK(vp.integer_exact);
        CHECK_FALSE(vp.downscaled);
        CHECK(vp.dest == RectI{768, 72, 2304, 2016});
    }

    SECTION("DCI 4K 4096x2160") {
        const auto vp = compute_viewport(kFramebufferSize, Size2i{4096, 2160});
        CHECK(vp.scale == 9);
        CHECK(vp.integer_exact);
        CHECK(vp.dest == RectI{896, 72, 2304, 2016});
    }

    SECTION("8K UHD 7680x4320 (19x = 4864x4256)") {
        const auto vp = compute_viewport(kFramebufferSize, Size2i{7680, 4320});
        CHECK(vp.scale == 19);
        CHECK(vp.integer_exact);
        CHECK_FALSE(vp.downscaled);
        CHECK(vp.dest == RectI{1408, 32, 4864, 4256});
        CHECK(aspect_ratio_error(vp) == Catch::Approx(0.0).margin(1e-12));
    }

    SECTION("Ultrawide 3440x1440") {
        const auto vp = compute_viewport(kFramebufferSize, Size2i{3440, 1440});
        CHECK(vp.scale == 6);
        CHECK(vp.integer_exact);
        CHECK(vp.dest == RectI{952, 48, 1536, 1344});
    }

    SECTION("Portrait width-limited") {
        const auto vp = compute_viewport(kFramebufferSize, Size2i{600, 1200});
        CHECK(vp.scale == 2);
        CHECK(vp.integer_exact);
        CHECK(vp.dest == RectI{44, 376, 512, 448});
    }

    SECTION("Exact 1x native framebuffer") {
        const auto vp = compute_viewport(kFramebufferSize, Size2i{256, 224});
        CHECK(vp.scale == 1);
        CHECK(vp.integer_exact);
        CHECK_FALSE(vp.downscaled);
        CHECK(vp.dest == RectI{0, 0, 256, 224});
    }
}

TEST_CASE("Viewport centering symmetry holds for odd dimensions", "[viewport]") {
    constexpr std::array<Size2i, 4> kOutputs = {
        Size2i{777, 555},
        Size2i{1001, 701},
        Size2i{1366, 768},
        Size2i{257, 225},
    };
    for (const Size2i out : kOutputs) {
        const auto vp = compute_viewport(kFramebufferSize, out);
        REQUIRE(vp.scale >= 1);
        REQUIRE(vp.integer_exact);
        CHECK(vp.dest.x >= 0);
        CHECK(vp.dest.y >= 0);
        CHECK(vp.dest.right() <= out.width);
        CHECK(vp.dest.bottom() <= out.height);
        const std::int32_t right_margin = out.width - vp.dest.right();
        const std::int32_t bottom_margin = out.height - vp.dest.bottom();
        CHECK(std::abs(vp.dest.x - right_margin) <= 1);
        CHECK(std::abs(vp.dest.y - bottom_margin) <= 1);
    }
}

TEST_CASE("Par8x7 optional aspect ratio keeps integer vertical scale across 1080p-8K", "[viewport]") {
    struct Case {
        Size2i out;
        std::int32_t scale;
        RectI dest;
    };
    constexpr std::array<Case, 4> kCases = {{
        {Size2i{1920, 1080}, 4, RectI{375, 92, 1170, 896}},
        {Size2i{2560, 1440}, 6, RectI{402, 48, 1755, 1344}},
        {Size2i{3840, 2160}, 9, RectI{603, 72, 2633, 2016}},
        {Size2i{7680, 4320}, 19, RectI{1060, 32, 5559, 4256}},
    }};
    for (const auto& c : kCases) {
        const auto vp = compute_viewport(kFramebufferSize, c.out, AspectMode::Par8x7);
        CHECK(vp.aspect == AspectMode::Par8x7);
        CHECK(vp.scale == c.scale);
        CHECK_FALSE(vp.integer_exact);
        CHECK_FALSE(vp.downscaled);
        CHECK(vp.dest == c.dest);
        CHECK(vp.dest.height == kFramebufferHeight * c.scale);
        CHECK(aspect_ratio_error(vp) < 0.001);
        const std::int32_t right_margin = c.out.width - vp.dest.right();
        CHECK(std::abs(vp.dest.x - right_margin) <= 1);
    }

    SECTION("Width-constrained below 2x 8:7 falls back to 1x vertical") {
        // 2x 8:7 width is round(256 * 2 * 8 / 7) = 585.
        const auto vp = compute_viewport(kFramebufferSize, Size2i{580, 600}, AspectMode::Par8x7);
        CHECK(vp.scale == 1);
        CHECK(vp.dest.height == 224);
        CHECK(vp.dest.width == 293);
    }
}

TEST_CASE("Viewport falls back to centered fit when smaller than 1x source", "[viewport]") {
    for (const Size2i out : {Size2i{128, 100}, Size2i{200, 300}, Size2i{300, 100}, Size2i{1, 1}}) {
        for (const AspectMode mode : {AspectMode::Square1x1, AspectMode::Par8x7}) {
            const auto vp = compute_viewport(kFramebufferSize, out, mode);
            CHECK(vp.scale == 0);
            CHECK(vp.downscaled);
            CHECK_FALSE(vp.integer_exact);
            CHECK(vp.dest.width >= 1);
            CHECK(vp.dest.height >= 1);
            CHECK(vp.dest.x >= 0);
            CHECK(vp.dest.y >= 0);
            CHECK(vp.dest.right() <= out.width);
            CHECK(vp.dest.bottom() <= out.height);
        }
    }
}

TEST_CASE("Degenerate source or output returns empty layout", "[viewport]") {
    for (const auto vp : {
             compute_viewport(Size2i{0, 224}, Size2i{1280, 720}),
             compute_viewport(Size2i{256, -1}, Size2i{1280, 720}),
             compute_viewport(kFramebufferSize, Size2i{0, 0}),
             compute_viewport(kFramebufferSize, Size2i{1280, -10}),
         }) {
        CHECK(vp.dest.is_empty());
        CHECK(vp.scale == 0);
        CHECK_FALSE(vp.integer_exact);
        CHECK_FALSE(vp.downscaled);
        CHECK(aspect_ratio_error(vp) == Catch::Approx(0.0));
    }
}

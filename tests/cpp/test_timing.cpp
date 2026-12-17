#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "core/clock.hpp"

using namespace ebn;

TEST_CASE("FrameClock accumulates fixed integer-nanosecond steps cleanly", "[timing]") {
    FrameClock clock{ClockConfig{
        .fixed_step_ns = 10'000'000LL,
        .max_frame_delta_ns = 100'000'000LL,
        .max_steps_per_frame = 4U,
    }};

    CHECK_FALSE(clock.is_initialized());
    const auto t0 = clock.advance(1'000'000'000LL);
    CHECK(clock.is_initialized());
    CHECK(t0.raw_delta_ns == 0);
    CHECK(t0.steps == 0U);
    CHECK(t0.alpha == Catch::Approx(0.0));

    // Sub-step advance.
    const auto t1 = clock.advance(1'005'000'000LL);
    CHECK(t1.raw_delta_ns == 5'000'000LL);
    CHECK(t1.steps == 0U);
    CHECK(t1.alpha == Catch::Approx(0.5));
    CHECK(clock.accumulator_ns() == 5'000'000LL);

    // Crosses one step and leaves 0.25 remainder.
    const auto t2 = clock.advance(1'012'500'000LL);
    CHECK(t2.steps == 1U);
    CHECK(t2.alpha == Catch::Approx(0.25));
    CHECK(clock.total_steps() == 1U);

    // Multi-step advance (2 steps).
    const auto t3 = clock.advance(1'035'000'000LL);
    CHECK(t3.steps == 2U);
    CHECK(t3.alpha == Catch::Approx(0.5));
    CHECK(clock.total_steps() == 3U);
}

TEST_CASE("FrameClock handles non-monotonic timestamps and spiral-of-death clamps", "[timing]") {
    FrameClock clock{ClockConfig{
        .fixed_step_ns = 10'000'000LL,
        .max_frame_delta_ns = 60'000'000LL,
        .max_steps_per_frame = 3U,
    }};

    clock.reset(500'000'000LL);

    // Backward timestamp must not rewind last timestamp or advance steps.
    const auto back = clock.advance(400'000'000LL);
    CHECK(back.raw_delta_ns == -100'000'000LL);
    CHECK(back.clamped_delta_ns == 0);
    CHECK(back.delta_clamped);
    CHECK(back.steps == 0U);

    // Huge stall clamps both delta and steps per frame and bounds remainder.
    const auto stall = clock.advance(2'500'000'000LL);
    CHECK(stall.delta_clamped);
    CHECK(stall.clamped_delta_ns == 60'000'000LL);
    CHECK(stall.steps_clamped);
    CHECK(stall.steps == 3U);
    CHECK(clock.accumulator_ns() < clock.fixed_step_ns());
}

TEST_CASE("FrameClock sanitizes invalid config and paces NTSC over 60 seconds", "[timing]") {
    FrameClock sanitized{ClockConfig{0, -1, 0}};
    CHECK(sanitized.fixed_step_ns() == kNtscStepNs);
    sanitized.reset(0);
    const auto clamped = sanitized.advance(kNtscStepNs * 3);
    CHECK(clamped.steps == 1U);
    CHECK(clamped.delta_clamped);

    FrameClock clock{};
    CHECK(clock.fixed_step_ns() == kNtscStepNs);
    clock.reset(0);

    constexpr Nanoseconds kHostFrame = 16'666'667LL;  // ~60.0 Hz host presentation
    Nanoseconds now = 0;
    for (int i = 0; i < 3600; ++i) {
        now += kHostFrame;
        (void)clock.advance(now);
    }
    const std::uint64_t expected = static_cast<std::uint64_t>(now / kNtscStepNs);
    CHECK(clock.total_steps() == expected);
}

TEST_CASE("FrameMetrics tracks FPS and frametime statistics safely", "[timing]") {
    FrameMetrics metrics{100'000'000LL};

    // Non-positive deltas are ignored.
    metrics.record_frame(0);
    metrics.record_frame(-5'000'000LL);
    CHECK(metrics.snapshot().sample_count == 0U);
    CHECK(metrics.snapshot().fps == Catch::Approx(0.0));

    // Early snapshot populated before first full window completes.
    metrics.record_frame(20'000'000LL);
    CHECK(metrics.snapshot().fps == Catch::Approx(50.0));
    CHECK(metrics.snapshot().last_frame_ms == Catch::Approx(20.0));

    // Complete a 100ms window with mixed deltas (20, 10, 30, 20, 20 ms -> 5 frames = 50 FPS).
    metrics.record_frame(10'000'000LL);
    metrics.record_frame(30'000'000LL);
    metrics.record_frame(20'000'000LL);
    metrics.record_frame(20'000'000LL);

    const auto snap = metrics.snapshot();
    CHECK(snap.sample_count == 5U);
    CHECK(snap.fps == Catch::Approx(50.0));
    CHECK(snap.avg_frame_ms == Catch::Approx(20.0));
    CHECK(snap.min_frame_ms == Catch::Approx(10.0));
    CHECK(snap.max_frame_ms == Catch::Approx(30.0));

    metrics.reset();
    CHECK(metrics.snapshot().sample_count == 0U);
}

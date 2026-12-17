#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "core/clock.hpp"

#include <algorithm>
#include <vector>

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

    const auto t1 = clock.advance(1'005'000'000LL);
    CHECK(t1.raw_delta_ns == 5'000'000LL);
    CHECK(t1.steps == 0U);
    CHECK(t1.alpha == Catch::Approx(0.5));
    CHECK(clock.accumulator_ns() == 5'000'000LL);

    const auto t2 = clock.advance(1'012'500'000LL);
    CHECK(t2.steps == 1U);
    CHECK(t2.alpha == Catch::Approx(0.25));
    CHECK(clock.total_steps() == 1U);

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

    const auto back = clock.advance(400'000'000LL);
    CHECK(back.raw_delta_ns == -100'000'000LL);
    CHECK(back.clamped_delta_ns == 0);
    CHECK(back.delta_clamped);
    CHECK(back.steps == 0U);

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

    constexpr Nanoseconds kHostFrame = 16'666'667LL;
    Nanoseconds now = 0;
    for (int i = 0; i < 3600; ++i) {
        now += kHostFrame;
        (void)clock.advance(now);
    }
    const std::uint64_t expected = static_cast<std::uint64_t>(now / kNtscStepNs);
    CHECK(clock.total_steps() == expected);
}

TEST_CASE("compute_percentiles returns exact nearest-rank P50/P95/P99 and jitter", "[timing]") {
    CHECK(compute_percentiles({}).sample_count == 0U);

    // 100 samples: 1..100 ms in reverse order plus invalid zero/negative entries.
    std::vector<Nanoseconds> samples;
    for (int i = 100; i >= 1; --i) {
        samples.push_back(static_cast<Nanoseconds>(i) * kNanosecondsPerMillisecond);
    }
    samples.push_back(0);
    samples.push_back(-5'000'000LL);

    const auto stats = compute_percentiles(samples, 90 * kNanosecondsPerMillisecond);
    CHECK(stats.sample_count == 100U);
    CHECK(stats.min_ms == Catch::Approx(1.0));
    CHECK(stats.p50_ms == Catch::Approx(50.0));
    CHECK(stats.p95_ms == Catch::Approx(95.0));
    CHECK(stats.p99_ms == Catch::Approx(99.0));
    CHECK(stats.max_ms == Catch::Approx(100.0));
    CHECK(stats.jitter_p99_p50_ms == Catch::Approx(49.0));
    CHECK(stats.avg_ms == Catch::Approx(50.5));
    CHECK(stats.over_budget_count == 10U);

    // Exercises dynamic scratch path (> kMetricsHistoryCapacity).
    std::vector<Nanoseconds> large(kMetricsHistoryCapacity + 100U, 8'000'000LL);
    large.front() = 16'000'000LL;
    const auto lstats = compute_percentiles(large, 12'000'000LL);
    CHECK(lstats.sample_count == kMetricsHistoryCapacity + 100U);
    CHECK(lstats.p50_ms == Catch::Approx(8.0));
    CHECK(lstats.max_ms == Catch::Approx(16.0));
    CHECK(lstats.over_budget_count == 1U);
}

TEST_CASE("FrameMetrics and FrameRecorder track rolling percentiles and warmup", "[timing]") {
    FrameMetrics metrics{100'000'000LL};

    metrics.record_frame(0);
    metrics.record_frame(-5'000'000LL);
    CHECK(metrics.snapshot().sample_count == 0U);
    CHECK(metrics.snapshot().fps == Catch::Approx(0.0));

    metrics.record_frame(20'000'000LL);
    CHECK(metrics.snapshot().fps == Catch::Approx(50.0));
    CHECK(metrics.snapshot().p50_frame_ms == Catch::Approx(20.0));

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
    CHECK(snap.p50_frame_ms == Catch::Approx(20.0));
    CHECK(snap.p99_frame_ms == Catch::Approx(30.0));

    metrics.reset();
    CHECK(metrics.snapshot().sample_count == 0U);

    // FrameRecorder excludes warmup spikes and non-positive deltas.
    FrameRecorder rec{2U, 4U};
    rec.record(0);
    rec.record(500'000'000LL);  // warmup 1
    rec.record(400'000'000LL);  // warmup 2
    rec.record(8'000'000LL);
    rec.record(8'500'000LL);
    rec.record(9'000'000LL);
    CHECK(rec.warmup_frames_skipped() == 2U);
    CHECK(rec.measured_count() == 3U);
    const auto rstats = rec.summarize(12'000'000LL);
    CHECK(rstats.min_ms == Catch::Approx(8.0));
    CHECK(rstats.p50_ms == Catch::Approx(8.5));
    CHECK(rstats.max_ms == Catch::Approx(9.0));
    CHECK(rstats.over_budget_count == 0U);
}

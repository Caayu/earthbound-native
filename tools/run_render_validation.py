#!/usr/bin/env python3
"""
EarthBound Native — Reproducible Classic Rendering Validation & Benchmark Runner

Executes the Classic rendering validation suite against a built earthbound-native binary:
1. Renderer capability probe (--info-json).
2. Deterministic offscreen GPU matrix across 1080p, 1440p, 4K, and 8K (1:1 and
   8:7 PAR; Calibration, Grid, Motion, Native) validated by check_render_fidelity.py
   with cross-resolution 256x224 SHA-256 invariance and PNG previews.
3. Optional live real-window frametime benchmark matrix (P50/P95/P99, jitter,
   over-budget count) across resolutions, refresh rates, and VSync intervals.

All outputs are written strictly into git-ignored local/ directories.
Uses only the Python 3.10+ standard library.
"""

from __future__ import annotations

import argparse
import json
import subprocess
import sys
import tempfile
from pathlib import Path

TOOLS_DIR = Path(__file__).resolve().parent
if str(TOOLS_DIR) not in sys.path:
    sys.path.insert(0, str(TOOLS_DIR))

import check_render_fidelity as crf  # noqa: E402


def _run(cmd: list[str], cwd: Path) -> subprocess.CompletedProcess[str]:
    return subprocess.run(cmd, cwd=str(cwd), capture_output=True, text=True, check=False)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Run Classic rendering fidelity & benchmark suite.")
    parser.add_argument(
        "--exe",
        type=Path,
        default=Path("dist/v0.3.0-win64/earthbound-native.exe"),
        help="Path to Release executable.",
    )
    parser.add_argument("--evidence-dir", type=Path, default=Path("local/evidence/v0.3.0"))
    parser.add_argument("--bench-dir", type=Path, default=Path("local/benchmarks/v0.3.0"))
    parser.add_argument("--warmup-frames", type=int, default=30)
    parser.add_argument("--measured-frames", type=int, default=180)
    parser.add_argument("--skip-live", action="store_true", help="Run offscreen fidelity matrix only.")
    parser.add_argument("--skip-offscreen", action="store_true", help="Run live benchmarks only.")
    parser.add_argument("--keep-bmps", action="store_true", help="Keep raw offscreen BMPs (includes 126 MiB 8K files).")
    args = parser.parse_args(argv)

    exe = args.exe.resolve()
    if not exe.is_file():
        print(f"ERROR: executable not found: {exe}", file=sys.stderr)
        return 2

    ev_dir = args.evidence_dir.resolve()
    bench_dir = args.bench_dir.resolve()
    ev_dir.mkdir(parents=True, exist_ok=True)
    bench_dir.mkdir(parents=True, exist_ok=True)

    info_proc = _run([str(exe), "--info-json"], exe.parent)
    if info_proc.returncode != 0:
        print(f"ERROR: --info-json failed: {info_proc.stderr}", file=sys.stderr)
        return 1
    info = json.loads(info_proc.stdout)
    (bench_dir / "info.json").write_text(json.dumps(info, indent=2) + "\n", encoding="utf-8")
    print(
        f"Renderer: {info['renderer_name']} ({info['video_driver']}), "
        f"max_tex={info['max_texture_size']}, nearest={info['nearest_scale_mode_verified']}, "
        f"refresh={info['display_refresh_hz']}Hz"
    )

    fidelity_results: list[dict[str, object]] = []
    hash_by_scene_tick: dict[str, set[str]] = {}
    any_failure = False

    if not args.skip_offscreen:
        # (w, h, aspect, scene, tick, preview_step)
        matrix: list[tuple[int, int, str, str, int, int | None]] = [
            (1920, 1080, "square", "calibration", 42, 1),
            (2560, 1440, "square", "calibration", 42, 2),
            (3840, 2160, "square", "calibration", 42, 3),
            (7680, 4320, "square", "calibration", 42, 6),
            (1920, 1080, "8:7", "calibration", 42, None),
            (2560, 1440, "8:7", "calibration", 42, None),
            (3840, 2160, "8:7", "calibration", 42, 3),
            (7680, 4320, "8:7", "calibration", 42, 6),
            (1920, 1080, "square", "grid", 0, None),
            (3840, 2160, "square", "grid", 0, 3),
            (7680, 4320, "square", "grid", 0, None),
            (1920, 1080, "square", "motion", 35, None),
            (3840, 2160, "square", "motion", 35, 3),
            (3840, 2160, "square", "motion", 36, None),
            (7680, 4320, "square", "motion", 35, None),
            (3840, 2160, "8:7", "motion", 35, None),
            (1920, 1080, "square", "native", 0, None),
            (2560, 1440, "square", "native", 0, None),
            (3840, 2160, "square", "native", 0, 3),
            (7680, 4320, "square", "native", 0, None),
            (3840, 2160, "8:7", "native", 0, None),
        ]
        # Second identical 4K capture to prove run-to-run bit-exact determinism.
        with tempfile.TemporaryDirectory() as tmp:
            tmp_dir = Path(tmp)
            for w, h, aspect, scene, tick, pstep in matrix:
                ar_tag = "1x1" if aspect == "square" else "8x7"
                tag = f"offscreen-{w}x{h}-{ar_tag}-{scene}-t{tick}"
                bmp_path = (ev_dir if args.keep_bmps else tmp_dir) / f"{tag}.bmp"
                png_path = (ev_dir / f"{tag}.png") if pstep is not None else None
                cmd = [
                    str(exe),
                    "--offscreen-size", f"{w}x{h}",
                    "--aspect", aspect,
                    "--scene", scene,
                    "--no-hud",
                    "--deterministic-ticks", str(tick),
                    "--capture-bmp", str(bmp_path),
                ]
                proc = _run(cmd, exe.parent)
                if proc.returncode != 0:
                    print(f"FAIL render {tag}: {proc.stderr.strip()}", file=sys.stderr)
                    any_failure = True
                    continue
                rep = crf.check_bmp(
                    bmp_path,
                    aspect=aspect,
                    scene=scene,
                    expected_size=(w, h),
                    preview_png=png_path,
                    preview_step=pstep,
                )
                rep["tag"] = tag
                rep["tick"] = tick
                rep["preview_png"] = png_path.name if png_path is not None else None
                fidelity_results.append(rep)
                key = f"{scene}-t{tick}"
                hash_by_scene_tick.setdefault(key, set()).add(str(rep["reconstructed_256x224_sha256"]))
                status = "OK" if rep["ok"] else "FAIL"
                if not rep["ok"]:
                    any_failure = True
                vp = rep["viewport"]
                print(
                    f"  [{status}] {tag}: scale={vp['scale']}x vp={vp['x']},{vp['y']} "
                    f"{vp['width']}x{vp['height']} dar_err={rep['dar_error']:.6f} "
                    f"sha={str(rep['reconstructed_256x224_sha256'])[:12]}"
                    + (f" issues={rep['issues']}" if rep["issues"] else "")
                )
                if not args.keep_bmps and bmp_path.exists():
                    bmp_path.unlink()

            # Determinism repeat capture on 3840x2160 calibration t42.
            rep_bmp = tmp_dir / "repeat-4k.bmp"
            proc = _run(
                [
                    str(exe), "--offscreen-size", "3840x2160", "--aspect", "square",
                    "--scene", "calibration", "--no-hud", "--deterministic-ticks", "42",
                    "--capture-bmp", str(rep_bmp),
                ],
                exe.parent,
            )
            if proc.returncode == 0:
                r2 = crf.check_bmp(rep_bmp, aspect="square", scene="calibration", expected_size=(3840, 2160))
                hash_by_scene_tick.setdefault("calibration-t42", set()).add(str(r2["reconstructed_256x224_sha256"]))
            else:
                any_failure = True

        for key, hashes in sorted(hash_by_scene_tick.items()):
            if len(hashes) != 1:
                print(f"FAIL cross-resolution hash drift for {key}: {sorted(hashes)}", file=sys.stderr)
                any_failure = True
            else:
                print(f"  [OK] invariance {key}: single sha256={next(iter(hashes))}")

    bench_results: list[dict[str, object]] = []
    if not args.skip_live:
        # (tag, mode, w, h, hz, vsync, aspect, scene, capture_hud_png)
        runs: list[tuple[str, str, int, int, int, int, str, str, bool]] = [
            ("win-1080p-vs1-cal", "windowed", 1920, 1080, 0, 1, "square", "calibration", False),
            ("win-720p-vs1-cal", "windowed", 1280, 720, 0, 1, "square", "calibration", True),
            ("win-720p-vs0-cal", "windowed", 1280, 720, 0, 0, "square", "calibration", False),
            ("bdr-4k-vs1-1x1-cal", "borderless", 0, 0, 0, 1, "square", "calibration", True),
            ("bdr-4k-vs1-8x7-cal", "borderless", 0, 0, 0, 1, "8:7", "calibration", False),
            ("bdr-4k-vs1-1x1-mot", "borderless", 0, 0, 0, 1, "square", "motion", True),
            ("bdr-4k-vs2-1x1-cal", "borderless", 0, 0, 0, 2, "square", "calibration", False),
            ("bdr-4k-vs0-1x1-cal", "borderless", 0, 0, 0, 0, "square", "calibration", False),
            ("fs-1080p-60hz-vs1", "fullscreen", 1920, 1080, 60, 1, "square", "calibration", False),
            ("fs-1080p-120hz-vs1", "fullscreen", 1920, 1080, 120, 1, "square", "calibration", False),
            ("fs-1440p-60hz-vs1", "fullscreen", 2560, 1440, 60, 1, "square", "calibration", False),
            ("fs-1440p-120hz-vs1", "fullscreen", 2560, 1440, 120, 1, "square", "calibration", False),
            ("fs-4k-60hz-vs1", "fullscreen", 3840, 2160, 60, 1, "square", "calibration", False),
            ("fs-4k-75hz-vs1", "fullscreen", 3840, 2160, 75, 1, "square", "calibration", False),
            ("fs-4k-100hz-vs1", "fullscreen", 3840, 2160, 100, 1, "square", "calibration", False),
            ("fs-4k-120hz-vs1", "fullscreen", 3840, 2160, 120, 1, "square", "motion", False),
        ]
        with tempfile.TemporaryDirectory() as tmp:
            tmp_dir = Path(tmp)
            for tag, mode, w, h, hz, vsync, aspect, scene, cap_png in runs:
                out_json = bench_dir / f"{tag}.json"
                # Use slightly fewer measured frames for 60Hz/vs2 to keep runtime snappy (~2s each).
                n_meas = 120 if (hz == 60 or vsync == 2) else args.measured_frames
                cmd = [
                    str(exe),
                    "--mode", mode,
                    "--aspect", aspect,
                    "--scene", scene,
                    "--vsync-interval", str(vsync),
                    "--warmup-frames", str(args.warmup_frames),
                    "--max-frames", str(args.warmup_frames + n_meas),
                    "--benchmark-json", str(out_json),
                ]
                if w > 0 and h > 0:
                    cmd += ["--width", str(w), "--height", str(h)]
                if hz > 0:
                    cmd += ["--refresh-hz", str(hz)]
                cap_bmp = tmp_dir / f"{tag}.bmp"
                if cap_png:
                    cmd += ["--capture-bmp", str(cap_bmp)]
                proc = _run(cmd, exe.parent)
                if proc.returncode != 0 or not out_json.is_file():
                    print(f"FAIL bench {tag}: rc={proc.returncode} {proc.stderr.strip()}", file=sys.stderr)
                    any_failure = True
                    continue
                data = json.loads(out_json.read_text(encoding="utf-8"))
                data["tag"] = tag
                bench_results.append(data)
                if cap_png and cap_bmp.is_file():
                    png_out = ev_dir / f"live-{tag}.png"
                    crf.check_bmp(cap_bmp, aspect=aspect, scene=scene, check_margins=False, preview_png=png_out)
                    cap_bmp.unlink()
                print(
                    f"  [BENCH] {tag}: {data['output_width']}x{data['output_height']}@{data['display_refresh_hz']:.0f}Hz "
                    f"vs={data['actual_vsync']} n={data['measured_frames']} fps={data['fps']:.1f} "
                    f"p50={data['p50_ms']:.2f}ms p95={data['p95_ms']:.2f}ms p99={data['p99_ms']:.2f}ms "
                    f"max={data['max_ms']:.2f}ms over1.5x={data['over_budget_count']}"
                )

    summary = {
        "schema_version": 1,
        "info": info,
        "ok": not any_failure,
        "fidelity_count": len(fidelity_results),
        "fidelity": fidelity_results,
        "hash_invariance": {k: sorted(v) for k, v in sorted(hash_by_scene_tick.items())},
        "benchmark_count": len(bench_results),
        "benchmarks": bench_results,
    }
    (bench_dir / "summary.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
    print(f"Summary saved to {bench_dir / 'summary.json'} (ok={not any_failure})")
    return 0 if not any_failure else 1


if __name__ == "__main__":
    raise SystemExit(main())

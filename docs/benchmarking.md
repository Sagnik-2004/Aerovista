# Laptop benchmark route

Use a **Release** build on the laptop being evaluated. Plug it into power,
choose the intended OS power/GPU mode, close unrelated heavy work, and let
compilation finish before measuring. Do not compare a run made during a build
with an idle-machine result. Record the renderer string: an integrated GPU is
not the same as llvmpipe CPU software rendering.

## Repeatable environment samples

```bash
python3 tools/benchmark.py --binary build/aerovista --output benchmark-results
```

The default route runs the same 737 runway/chase workload in daylight (14:00),
dusk (17:55), night (22:00), then seeded night rain. It uses a 1920×1080 output,
Auto quality, 30 warm-up frames and 180 measured frames for each segment.
Auto may change scene resolution; each report records its resulting scale.

For more stable percentiles, use `--frames 600`. For a quick smoke measurement,
use `--frames 30`; 30-frame samples are preliminary and sensitive to outliers.

```bash
# Match the fixed comparison settings used in the repository's CPU samples
python3 tools/benchmark.py --binary build/aerovista \
  --size 1280x720 --render-scale .5 --no-adaptive --frames 180 \
  --output benchmark-results-fixed
```

Compare versions at the same output, scene scale, aircraft, location, camera,
weather seed and driver. Fixed-scale comparisons reveal work reductions;
separate Auto runs show the user's adaptive experience. Keep VSync disabled
for timing comparisons; the benchmark does this automatically.

## Full route segments

```bash
python3 tools/benchmark.py --binary build/aerovista --full \
  --frames 180 --output benchmark-results-full
```

The full route adds hangar walking, moving cruise, dusk cockpit approach,
Cessna cockpit and Beluga night cockpit segments. These are deterministic
scenario starts, not a claim that the short samples complete a continuous
flight. Use `--case cruise`, `--case cockpit`, etc. to repeat one workload.

For a manual continuous check: depart AVC, walk/board, taxi out, take off,
switch views 1–5, follow the map to AVH, approach, land, park and exit. Repeat
at dusk and in rain. Check focus loss, UI keyboard capture, pause/reset,
scroll/RMB camera movement, runway lights, gear/flaps and boarding. The CPU
suite separately verifies complete physics/checkpoint and runway/circuit
journeys without depending on interactive frame rate.

## What the runner records

Each segment writes the exact command, driver, mean/p95/p99/max frame time,
FPS, triangle/draw counts, sampled peak resident memory, total process time,
raw frame CSV and console/application logs. Startup is included only in the
separate process-duration field. The frame benchmark excludes 30 warm-up
frames, advances simulation by a fixed 1/60 s per frame, disables VSync and
uses `glFinish` after each measured frame to include completed GPU work.

CPU stage columns describe submission time, not isolated GPU time. For a
separate diagnosis only:

```bash
python3 tools/benchmark.py --binary build/aerovista --case day \
  --sync-stages --frames 30 --output benchmark-results-diagnostic
```

This mode inserts completion barriers between render stages and reports that
fact in the log. Its throughput is **not comparable** with normal runs. GPU
timer queries in ordinary rendering remain asynchronous; gameplay does not
insert these barriers.

## Targets, not measurements

| Hardware class | Initial target | p95 target |
| --- | --- | --- |
| CPU software renderer | 20 FPS | 50 ms |
| Integrated GPU | 30 FPS | 33.33 ms |
| Dedicated GPU | 60 FPS | 16.67 ms |

These are evaluation targets, not minimum-system guarantees. The runner keeps
`targets_not_measurements` separate from `actual_measurements` in JSON.
The current [performance report](performance.md) states which hardware was
actually measured and whether these targets were met. No dedicated-GPU result
is inferred from a CPU-renderer run.

## Correctness checks

```bash
python3 tools/check_assets.py
ctest --test-dir build --output-on-failure --parallel 2
./build/aerovista_model_gl_tests . tests/models
./build/aerovista_effects_gl_tests . tests/models
./build/aerovista_release_render_gl_tests .
```

The first two need no display. Native OpenGL checks need a working desktop;
headless Linux CI uses Xvfb and Mesa. The render edge checks cover filtered
software sky, odd/minimum render-target sizes, MSAA changes, dusk/night and rain.

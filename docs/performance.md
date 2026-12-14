# Release performance and verification

This release freezes gameplay features and optimizes measured rendering costs.
All results below are actual samples from the available environment unless
explicitly labelled **target**. Integrated- and dedicated-GPU laptop performance
has not been measured here.

## Test environment and method

- AMD Ryzen 5 3450U reported through WSL2; 8 logical CPUs, about 2.8 GiB RAM
  available to the environment.
- **Mesa llvmpipe**, LLVM 21.1.8, CPU software rendering. The processor's product
  name includes Radeon Vega, but that GPU is not exposed as the active renderer.
- CMake **Release**, `-O3 -DNDEBUG`, two compile jobs. Builds finish before final
  throughput measurements. No FPS result from concurrent compilation is used.
- Fixed comparison: 1280×720 output, 640×360 3D scene, Auto's software profile,
  explicit `.5` scene scale, adaptation disabled, seeded scenario/camera/weather.
- 30 warm-up frames excluded, then 30 measured frames. VSync off; completion at
  each benchmark frame includes submitted graphics work. These are preliminary
  short samples, not statistically stable laptop certification.
- Startup duration and sampled peak resident memory are recorded separately.
  Ordinary gameplay does not use per-frame completion barriers.

The exact final commands, frame traces and hardware metadata are in
[performance/final/summary.json](performance/final/summary.json).
The [Cessna cockpit sample](performance/cockpit-final/summary.json) is recorded separately.
The [benchmark guide](benchmarking.md) describes longer 180/600-frame laptop runs.

## Actual measurements

The table uses the recorded baseline and final JSON reports. The baseline uses the earlier rendering implementation; its
raw timings, commands and memory samples remain under `performance/baseline/`.

| Sample | Mean ms | p95 ms | FPS | Peak sampled RSS MiB | Draw calls | Triangles |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Earlier baseline: day | 160.23 | 198.74 | 6.24 | 1078.0 | 586 | 795,221 |
| Earlier baseline: night-rain | 209.42 | 234.38 | 4.78 | 1088.5 | 580 | 790,617 |
| Final: day | 119.71 | 133.15 | 8.35 | 979.4 | 193 | 216,211 |
| Final: dusk | 150.46 | 178.95 | 6.65 | 974.6 | 194 | 216,661 |
| Final: night | 132.82 | 150.92 | 7.53 | 974.0 | 194 | 216,661 |
| Final: night-rain | 150.55 | 231.86 | 6.64 | 990.2 | 188 | 216,229 |
| Earlier baseline: Cessna cockpit | 202.46 | 271.91 | 4.94 | 1357.4 | 332 | 723,140 |
| Final: Cessna cockpit | 169.69 | 196.97 | 5.89 | 1115.5 | 146 | 347,079 |

The final software samples **do not meet the 20 FPS target**. The daytime
sample improved from 6.24 to 8.35 FPS, and night/rain from 4.78 to 6.64 FPS.
These short before/after samples are sensitive to host scheduling and memory
pressure; they are not a controlled physical-laptop or dedicated-GPU benchmark.
The work-count reductions are directly recorded in the same reports.

A separate [synchronized-stage diagnostic](performance/sync-diagnostic/summary.json)
identifies broad rendering costs.
Those forced barriers change throughput and **are not** an A/B FPS result.
CPU submission-stage timings in ordinary traces are also not isolated GPU times.
A contended/interrupted repeat baseline is excluded, as recorded in
[performance/baseline-repeat/EXCLUDED.md](performance/baseline-repeat/EXCLUDED.md).

## Changes guided by profiling

- Shared immutable CPU models and rigid GPU buffers within compatible contexts;
  private skinned poses and bounded inactive aircraft caches.
- 512 px software world/exterior textures with a 1024 px cockpit cap. Hardware
  profiles retain larger caps. Mipmaps and linear-light downsampling remain.
- Material-ordered opaque model batches and fewer redundant material uniforms.
- Single-batch distant parked-aircraft LODs derived from supplied geometry and
  material colours, reducing both draw calls and transparent glass overdraw.
- Spatially culled airport batches in camera and shadow passes.
- Distant inland terrain LOD retaining all boundary samples; full shore detail
  and the authoritative physics grid are preserved. Regression checks inspect
  seam topology and winding.
- A smaller software forest budget with earlier instanced geometry LOD.
- Software-only filtered half-resolution sky; explicit MSAA uses the normal sky
  path. Unresolved star cells fade rather than shimmer.
- Integrated-driver Auto selection starts at Balanced instead of always using
  the hardware High terrain setting. Dedicated/other hardware keeps High as its
  initial choice. Resolution adaptation retains its delay and quality floors.

No aircraft, weather or gameplay feature was added for this update. Invalid
pointer events and non-finite checkpoint sweeps were fixed; their recovery is
covered by tests.

## Targets — not measured results

| Hardware class | FPS target | p95 frame-time target | Coverage here |
| --- | --- | --- | --- |
| CPU software | 20 | 50 ms | Measured; assess against the actual table |
| Integrated GPU | 30 | 33.33 ms | Not measured |
| Dedicated GPU | 60 | 16.67 ms | Not measured |

Auto cannot guarantee smooth rendering on every CPU-only machine. Software
fallback results do not establish physical-laptop GPU frame rates. Use a real
integrated/dedicated driver where available and run the bundled route on that
machine. The runner stores targets separately from actual measurements.

## Verification and packaging

Final test counts, native-render results, installed-launch checks, resource
hashes and package inventory are recorded in
[performance/verification.json](performance/verification.json).
The suite covers physics, ordered checkpoints, boarding, gear/control rigs,
camera behavior, day/night/dusk/rain, invalid-input recovery, cache lifetime and
LOD budgets. Native OpenGL checks cover odd/minimum render targets, MSAA changes,
software sky, texture orientation and alpha/depth state.

Prepared runtime assets, original notices and required GPL source remain bundled.
Bulky optional authoring inputs, superseded captures, generated builds and caches
are excluded from the final source tree. The shared cockpit is compacted without
changing geometry, image pixels, UVs, normals or control bindings. The original
code has an MIT license; asset terms remain separate.

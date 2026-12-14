# Release preparation — 14 December 2026

Gameplay features frozen. Added measured Release profiling and repeatable laptop
benchmark segments; improved rigid-asset sharing, cache lifetime, distant
parked-aircraft batching, forest/terrain LOD, spatial airport culling and the
software sky path. Fixed nonfinite input/checkpoint handling and integrated-GPU
initial quality selection. Cleaned generated/source-archive clutter, compacted
the shared cockpit losslessly, documented bundled asset permissions, added an
MIT code license and prepared GitHub checks. Actual results and targets are
reported separately in docs/performance.md.

---

## 0.10.2 · World and stability repair

Expanded to a 131 km nonuniform terrain span with submerged edges, irregular
mainland coast and offshore islands. Added a river/estuary, inland lake,
mountain ranges and two physical suspension bridges. Isolated jet/trainer
cockpits into a local depth pass. Replaced pavement overlays with filtered
surface paint and suppressed terrain below asphalt. Preloaded the aircraft,
cached static transforms/draw lists, orphaned smoke buffer uploads and added
frame-time tracing with asynchronous GPU timings. See docs/world_stability.md.

## 0.10.1 · Passenger-aircraft and world expansion

Added the jet/cockpit, AVC/AVH airports, seven town districts, simplified airport
infrastructure and materials. Original controls and trainer retained.

## 0.10.0 · Player and gameplay

Replaced separate spherical aircraft lights with small surface-fitted lenses and prevented exterior lamps appearing alone in the forward HUD. Added a first-person pilot, range-checked boarding, parked-exit guards and separate walking/flight input contexts. Added a shared hollow hangar structure and a paved taxiway to the runway. Added Gameplay HUD/settings and ordered swept checkpoint gates with CSV definitions. The default GUI scenario is now hangar, while explicit practice scenarios and the circuit demo remain available.

## 0.9.0 · Weather and scenery

Fixed imported-tail runway penetration with lower-tail contact constraints and a measured mesh-clearance regression. Added seeded wind/gusts and turbulence moments, optional rain and sky clouds, time presets, navigation/beacon/strobe and runway lights. Added camera culling for terrain, articulated imported primitives, airport, lamps and particles. Added independent terrain grid choices with exact matching surface queries. Weather controls are in the new Weather tab.

## 0.8.0 · Smoke and fog

Added fixed-capacity smoke pools, engine exhaust and airshow modes, wind relaxation and buoyancy, interpolated emission, fading and instanced billboards. Added a shared transparent pass for smoke and glTF glass, premultiplied linear blending, a separate opaque-depth copy for soft intersections and one final exposure pass. Added consistent exponential height fog to the sky and all surface paths. F10/F11 and the Effects inspector control the new features.

## 0.7.0 · Sun shadows

Aircraft-centred orthographic depth mapping, texel-snapped movement, slope and receiver bias, Low/High PCF, F8 quality selection and F9 depth inspection. The World tab exposes shadow controls. Added projection and OpenGL regression checks.

# AeroVista 0.6.0 — Imported models

- Added GLB/glTF loader, node/material/image data, rigid animation and caches.
- Added attributed C172 visual adaptation, inspected scale/pivots and textures.
- Added imported shading, F7/Models inspector and procedural fallbacks.
- Added CPU/GPU model tests; retained flight/ground/world systems.

# AeroVista 0.5.0 — Stage 5 ground systems

- Added stable three-wheel sequential-impulse ground contact and surface queries
  for exact terrain, runway/apron tops, water and the conservative swept hangar.
- Added brakes, parking brake, speed-dependent nose steering, gear interlock,
  shared flap/gear actuator fractions, nose-wheel and rolling-wheel animation.
- Added hard/gear-up/airframe/water/hangar crash handling and clean reset.
- Added runway and approach spawns; retained all Stage 4 airborne starts.
- Kept S throttle-down and added explicit on-screen throttle down/up buttons.
- Added optional feedback circuit pilot and headless full-loop verifier.
- Added ground/loop regression tests and append-only ground telemetry columns.
- Retained Stage 3 renderer/shaders/assets and Stage 2 hierarchy/cameras/time.

# AeroVista 0.4.0 — Stage 4 airborne physics

- Added explainable double-precision 6DOF dynamics with wind-relative airflow,
  lift/drag/thrust/gravity, body moments and quaternion midpoint propagation.
- Added AoA stall transition/recovery, engine-off glide and four airborne starts.
- Added solved cruise trim, throttle/trim/engine controls and animated gear/flap
  aerodynamic fractions; retained direct-transform mode as a separate pose lab.
- Added flight HUD/inspector, SI CSV recording and a window-free physics probe.
- Added training surface/boundary stops; full ground systems remain Stage 5.
- Kept Stage 3 Low/High renderer, shaders, assets, day/night and all cameras.
- Added the fifth CPU suite, 24 graphics scenarios and flight documentation.

# AeroVista 0.3.1 — Stage 3 optimisation

- Added default Low preset and retained High detail preset.
- Reduced Low terrain cells and GPU texture size; R8 road coverage.
- Selected-material terrain shader, cheaper diffuse/tone mapping and sky work.
- Added chunk/frustum culling with the same queried terrain vertices.
- Batched static airport into four draw groups, preserving dynamic night emission.
- Added scene resolution scaling with native-resolution UI and captures.
- Moved normal-matrix inverse to CPU per draw.
- Added real wall-time FPS, warm-up-aware GPU-completed benchmark and report tool.
- Extended CPU tests and graphics checks to cover Low and High.

# AeroVista 0.3.0 — Stage 3

- Added image loading/cache, UVs, colour-space handling, mipmaps and optional
  anisotropic filtering; bundled four CC0 colour maps and original paint.
- Added deterministic island terrain, flattened airport, road surface mask,
  textured runway/apron, coast, water and procedural sky.
- Added shared sun/ambient lighting and arbitrary 24-hour time with cycling,
  twilight, stars, emissive runway/hangar fixtures and one night landing lamp.
- Added exact rendered-triangle terrain height/face-normal queries, bounds flag
  and a visual query marker; no independent smooth-height approximation.
- Added World inspector, scenery presets, CLI options and remappable T/B/N/L/O.
- Retained Stage 2 transformations, pivots, camera rigs, parts, axes and reload.
- Raised preview ceiling from 120m to 3000m for mountain viewpoints; added
  distance-aware orbit depth precision and terrain raster depth bias.
- Added terrain/environment/config tests, expanded render checks, updated
  presentation notes, asset provenance and handoff documentation.

At Stage 3, model import, aerodynamics, contact, shadows and weather were still
pending. Aerodynamics is now implemented above; other stages remain planned.

# Runtime architecture

## Simulation and input

`Application` dispatches separate walking, flight and UI input contexts. `Input`
retains press/release transitions between frames and clears held state on focus
changes. Invalid pointer/scroll values are rejected before reaching the camera.
The 120 Hz `FixedStep` accumulator bounds catch-up work after stalls, so the
renderer does not supply a variable physics timestep.

`FlightSimulation` combines `FlightDynamics`, actuator state and `GroundContact`.
`SurfaceWorld` supplies terrain, runway and scenery collision queries. Flight
state is interpolated into the visible `Aircraft` rig. Seated airborne motion
is passed as swept before/after segments to the ordered `CheckpointCourse`;
invalid sweeps do not advance it. Aircraft selection uses fleet-specific
parameters, gear contacts, boarding geometry and cockpit anchors.

`Player` handles walking, stair support, boarding and parked exit checks.
`AirportPopulation` supplies ambient people; the user controls only the pilot
and selected aircraft. `Weather` feeds wind/turbulence into simulation and
particles. A separate weather clock and integrated drift freeze on pause.
`TimeOfDay` produces one environment state used by world, models, sky and effects.

## Rendering

The main path is shadow casters, opaque sky/terrain/scenery/aircraft, ordered
transparent particles/glass, a local cockpit pass, tone mapping/edge filtering,
then the native-resolution UI. The aircraft and cockpit use interpolated pose;
the cockpit avoids subtracting large world positions. GPU duration queries are
read only when available. Explicit completion barriers are confined to startup
and benchmark/diagnostic modes.

Terrain chunks use frustum and conservative wall occlusion tests. Distant
inland chunks use a coarser mesh that retains every boundary sample, preventing
cracks when adjacent LODs differ. Shore chunks retain full detail. Physics and
height queries continue using the authoritative terrain grid.

Airport geometry is spatially partitioned into material batches; camera and
shadow frusta reject irrelevant batches. Nearby aircraft retain full meshes,
materials and animation. Distant parked aircraft use vertex-coloured static
LODs baked from the supplied geometry/materials into one draw per stand.
These LODs also remove distant transparent-window overdraw. Forests and grass
use bounded instancing and geometry LOD; software rendering has a smaller
forest budget. The software-only sky path shades clouds/atmosphere at half the
scene resolution and filters the HDR background into the scene. It falls back
to the normal path when explicit MSAA is enabled.

`ModelCache` shares immutable CPU assets through weak cross-instance entries.
Rigid GPU resources can be shared within one OpenGL context and texture cap;
skinned character buffers/poses remain private. Aircraft selection trims
inactive caches. Texture caps, area filtering, mipmaps and anisotropy are
retained; source image pixels are not resized on disk for performance profiles.

Opaque depth is copied to separate storage for soft particle intersections.
Smoke, rain, light glows and deferred model glass use premultiplied blending
and depth ordering. Crash aftermath has a bounded independent clock/pool after
flight dynamics stops. Water entry, fragment re-entry, surface fire and delayed
blast are distinct effects with progressive flooding and limited flotation.
These are game approximations, not a fluid solver.

## Runtime resources and packaging

`findResources` checks the executable's adjacent `resources/`, the CMake install
layout under `share/aerovista/`, then an explicit/source-root fallback. CMake
copies bundled assets/config/shaders without a network fetch. Original art
licenses, provenance hashes and required GPL corresponding source are retained.
No authoring ZIP or external model download is required to run.

See [flight equations](flight_physics.md), [ground contact](ground_physics.md),
[benchmark method](benchmarking.md) and [actual results](performance.md).

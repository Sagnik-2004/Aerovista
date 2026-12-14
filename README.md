<div align="center">

# ✈ AeroVista

### Walk to the aircraft. Board the cockpit. Explore the islands.

**C++17 · OpenGL 3.3 · Six aircraft · Six airports · Bundled assets**

[Get started](#installation) · [Controls](#controls) · [Graphics](#graphics-and-hardware) · [Benchmarks](docs/benchmarking.md) · [Licenses](#licenses)

![Etihad A380 and boarding stairs in AeroVista](docs/screenshots/airliner.png)

</div>

AeroVista is a desktop flight-simulation and computer-graphics project set in a
fictional island region. Walk around airports as a uniformed pilot, climb the
boarding stairs, choose an aircraft and fly between coastal, mountain, desert
and alpine airports. Flight, ground contact, checkpoints, weather, lighting and
rendering run in one local application.

**All runtime models, textures, effects and libraries that are vendored by the
project are included.** A normal clone or source ZIP needs no asset downloads,
Git LFS, Blender, Assimp, Python packages or network access during CMake builds.
System development packages must be installed first.

This version freezes gameplay features and focuses on correctness, measured
performance and portable packaging. It is an illustrative simulator, with
simplified flight/crash physics and teaching instruments.

## Explore the region

- Six flyable aircraft: 737, Boeing 757, Etihad A380, Cessna 182 Skylane,
  MiG-29 and Airbus Beluga. The Cessna has fixed landing gear.
- Six airports with different terminals, runways, hangars, crowds and lights.
- A roughly 197 km terrain span, islands, forests, cities, villages, mountains,
  beaches, bridges, rivers and a lake.
- Third-person walking, cockpit/chase/orbit/wing-window/HUD views, boarding
  stairs and a navigation map with selectable departure and destination.
- Day/night and dusk transitions, weather-driven waves, rain, grass and smoke.
- Aircraft control-surface and gear animation, live cockpit instruments,
  aircraft-specific performance and distinct land/building/water aftermath.

The Cessna and MiG use their native interiors. The 757 interior is also used
for the A380 and Beluga because their exterior sources contain no instrumented
interiors. Supported handles/yokes animate in cockpit view; decorative controls
without usable geometry or simulated systems remain static.

## Installation

The supported build path is a Linux desktop with an **OpenGL 3.3 core** driver,
a C++17 compiler and CMake 3.16 or newer. The commands below use Ubuntu/Debian.
A laptop with integrated graphics can run the same project; a dedicated GPU
can use the higher-quality profile. Actual speed depends on the driver and
machine—see the [measured results](docs/performance.md).

### 1. Install dependencies

```bash
sudo apt update
sudo apt install -y build-essential cmake ninja-build \
  libgl1-mesa-dev libglfw3-dev libglm-dev python3
```

Python is used for asset checks and benchmark scripts, not by the game itself.
GLAD, Dear ImGui, stb and cgltf are bundled under `third_party/`.

### 2. Get the project

Clone this repository, or download its source ZIP and extract it. For a clone,
replace the example URL with this repository's actual URL:

```bash
git clone https://github.com/YOUR-USERNAME/AeroVista.git
cd AeroVista
```

### 3. Configure, build and run

Run in the directory containing `CMakeLists.txt`:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
./build/aerovista
```

Use Release for playing and benchmarking. Two parallel compile jobs are a safe
starting point for laptops; increase this only when RAM permits.

For subsequent builds on the **same machine and in the same location**:

```bash
cmake --build build --parallel 2 && ./build/aerovista
```

### Copying to another machine

Copy the source, `assets/`, `shaders/`, `config/`, `third_party/`, tests and tools.
**Omit generated `build/` directories.** CMake caches contain absolute paths.
If an old build was copied anyway, configure a fresh directory:

```bash
cmake -S . -B build-local -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-local --parallel 2
./build-local/aerovista
```

Do not repair portability by editing `CMakeCache.txt` or copying individual
Ninja files. Keep the generated `resources/` folder beside a built executable.

### Optional installation

```bash
cmake --install build --prefix "$HOME/.local"
"$HOME/.local/bin/aerovista"
```

CMake installs runtime data and license notices under `share/aerovista/`.
The installed executable locates that data relative to its own location.

## Your first flight

1. Start in a hangar on foot. Use **W/A/S/D** to walk and **RMB drag** to look.
2. Walk to the boarding stairs. **Enter** boards; you may walk up the stairs
   manually. Cessna/MiG entry uses their aircraft-specific boarding point.
3. After boarding, view **1** is the cockpit. **Tab** starts/stops the engine.
4. Set flaps with **F**, release the parking brake with **P**, and increase
   throttle gradually with **W**. Use **Q/E** for taxi steering and **H** to brake.
5. Use the arrow keys to rotate/lift off. **Down arrow pulls the nose up**;
   **Up arrow pushes it down**. Raise retractable landing gear with **G**.
6. Choose a destination in the Gameplay panel and follow its map/route guidance.
7. After landing, stop, apply the parking brake and shut down the engine before
   using **Enter** to exit. Use **R** to respawn when needed.

Jet engines spool up gradually. Use modest taxi power. The MiG has gentler
keyboard response, but full afterburner still gives much higher performance.

## Controls

Bindings live in [`config/controls.ini`](config/controls.ini). **F5** reloads
that file. UI text-entry fields capture keyboard input; release RMB before
interacting with the panel. Losing window focus clears held controls.

### Pilot and aircraft

| Input | Action |
| --- | --- |
| W / S | Walk forward/back on foot; increase/decrease throttle aboard |
| A / D | Strafe on foot; turn the camera aboard |
| Left Shift | Sprint on foot |
| Q / E | Turn the pilot on foot; rudder / nose-wheel steering aboard |
| RMB + drag | Look around / orbit the camera |
| Enter | Board at the boarding point/stairs; exit a safely parked aircraft |
| Tab | Toggle engine; toggle propeller in preview mode |
| Down / Up arrow | Pitch nose up / nose down |
| Left / Right arrow | Roll left / right |
| H | Hold wheel brakes |
| P | Toggle parking brake |
| Z / C | Throttle idle / full |
| I / K / V | Trim up / down / reset |
| G | Retractable gear up/down; Cessna 182 gear stays fixed |
| F | Cycle flap detents: up / intermediate / full |
| Space | Pause / resume |
| R | Respawn/reset |
| Esc | Quit |

### Views and environment

| Input | Action |
| --- | --- |
| 1 | Cockpit; supported internal controls and displays follow flight state |
| 2 | Chase |
| 3 | Orbit |
| 4 | Wing-window seat |
| 5 | Forward HUD |
| Mouse wheel / Home / End | Zoom chase/orbit views |
| U / J | Look up / down |
| L | Aircraft lights |
| O | Toggle day/night cycling |
| F1 | Show/hide panel |
| F5 | Reload key bindings |
| F6 | Toggle demonstration pilot |
| F10 / F11 | Smoke / fog |
| F12 | Save a screenshot under `captures/` |

### Inspection controls

| Input | Action |
| --- | --- |
| F2 / X | Wireframe / axes |
| T / B / N | Textures / lighting / normal visualization |
| F7 | Imported model / procedural fallback |
| F8 / F9 | Cycle shadow quality / display shadow map |
| M | Flight physics / pose-preview mode |
| Page Up / Page Down | Raise/lower aircraft in pose preview |

The map remains in the Gameplay panel. Choose **Terrain relief**,
**Navigation chart** or **Night chart**; use its zoom/pan/follow controls and
select the departure/destination before starting the journey.

## Graphics and hardware

**Auto** is the recommended default. It preserves the window/UI resolution and
adjusts the 3D scene resolution with a delay between changes to avoid oscillation.
It identifies common software and integrated drivers; an explicit quality
option overrides that initial choice.

| Driver/profile | Initial rendering policy |
| --- | --- |
| CPU/software renderer | Low shaders, 512 px world/exterior texture cap, readable 1024 px cockpit cap, no MSAA/sun shadows, smaller forest budget and earlier distant aircraft LOD |
| Common integrated GPU | Balanced profile, 1024 px textures and reduced initial scene scale |
| Dedicated/other hardware GPU | High profile, up to 2048 px textures, higher geometry/shadow budgets and native initial scene scale |

All profiles keep the 3D world. Mipmaps, filtered textures, frustum/occlusion
culling, instanced grass/forests and bounded particles remain active. Distant
inland terrain uses seam-preserving LOD; shores retain full detail. The software
sky is filtered from half scene resolution. Parked
planes use a single-batch distant representation; nearby and flyable models
retain their full rigs. Immutable assets are shared, and switching aircraft
trims inactive caches. Transparent distant glass is baked into the opaque LOD.

CPU-only **software** rendering is considerably slower than an integrated GPU.
Auto cannot guarantee a target frame rate on every laptop. If performance is
poor, first check that the OS is using its graphics driver rather than llvmpipe.

```bash
# Automatic choice; 1080p window/UI output by default
./build/aerovista --quality auto

# Smaller output for a constrained machine
./build/aerovista --quality auto --size 1280x720

# Manually request higher quality on a capable GPU
./build/aerovista --quality high --render-scale 1 --msaa 4
```

Use the Graphics panel to inspect the driver, scene size and timing data.
`--render-scale` explicitly fixes scene scale and disables Auto resolution
changes. `--no-adaptive` also disables those changes. Run `--help` for all options.

## Useful launches

```bash
./build/aerovista --aircraft c182 --scenario runway --camera cockpit
./build/aerovista --aircraft mig29 --scenario cruise --camera chase
./build/aerovista --aircraft a380 --airport AVS --scenario hangar
./build/aerovista --aircraft beluga --time 22:00 --weather rain
./build/aerovista --airport AVC --destination AVH --scenario runway
```

Airport codes: **AVC** Coast, **AVH** Highland, **AVT** Tabletop, **AVS** Seaside,
**AVD** Desert and **AVI** Icefield.

<details>
<summary>More screenshots</summary>

![Illuminated shared cockpit at night](docs/screenshots/cockpit-night.png)

![Water impact, debris, splash and dark smoke](docs/screenshots/water-impact.png)

</details>

## Tests and laptop benchmarks

```bash
python3 tools/check_assets.py
ctest --test-dir build --output-on-failure --parallel 2

# Day, dusk, night and night/rain; actual measurements saved separately from targets
python3 tools/benchmark.py --binary build/aerovista --output benchmark-results

# Add walking, cruise, approach and different cockpit workloads
python3 tools/benchmark.py --binary build/aerovista --full --output benchmark-results-full
```

The CPU suite covers flight integration, ground contact, runway/circuit and
checkpoint journeys, boarding, aircraft rigs, camera behavior, input recovery,
day/night/dusk/rain, asset caches and LOD budgets. It needs no graphical display.
Native OpenGL checks exercise texture orientation, alpha/depth state, shared
buffers and cockpit rendering. See the [benchmark route and method](docs/benchmarking.md)
and [actual performance report](docs/performance.md). Dedicated-GPU targets
are not presented as measured results from the CPU renderer.

## Troubleshooting

| Problem | Check |
| --- | --- |
| Old-machine CMake cache error | Configure a new build directory as described above |
| `Permission denied` when launching | Rebuild locally; inspect `ls -l` and whether the filesystem is mounted `noexec` |
| GLFW / display initialization fails | Start from a graphical Linux desktop or working WSLg session; `--hidden` still requires a display |
| Very low FPS / renderer says llvmpipe | Check OS graphics drivers and GPU selection; install `mesa-utils` and run `glxinfo -B` to inspect the active driver |
| Resources not found | Keep `resources/` beside the executable, use the CMake install layout, or pass `--resource-root /path/to/project` |
| Missing dependencies during configure | Install the development packages, including GLFW, GLM and OpenGL headers |
| Controls appear stuck after UI use | Release held keys, click the 3D view and check edited bindings with F5 |

Native Windows/macOS builds are not validated by this release's measurements.
The renderer requires a working OpenGL 3.3 core implementation.

## Repository layout

```text
assets/       Bundled runtime models, textures, effects, manifests and licenses
cmake/        System dependency discovery; no build-time downloads
config/       Window, controls, flight, weather/time and checkpoint settings
shaders/      OpenGL 3.3 shaders
src/          Application, rendering, flight, world, people and UI code
tests/        CPU and native OpenGL regression checks
third_party/  Vendored GLAD, ImGui, stb and cgltf with upstream licenses
tools/        Asset verification, benchmark runner and optional authoring adapters
docs/         Current architecture/physics notes, screenshots and measurements
```

Generated build directories, captures, caches, logs and bulky original authoring
archives are excluded. Prepared runtime assets are tracked directly in Git;
no submodules, LFS pointers or separate asset-fetch step are required. Optional
asset-authoring tools are described in [`tools/README.md`](tools/README.md).

## Licenses

AeroVista's original source code is licensed under **[MIT](LICENSE)**.
Third-party code and art retain their own licenses; the complete asset bundle
is **not** collectively MIT-licensed.

- FlightGear 737 assets are GPL-2.0; the required corresponding source is bundled.
- The MiG-29 model is CC BY-NC-SA 4.0, including its noncommercial restriction.
- Other upstream models/materials include CC BY 4.0 and CC0 assets.
- The maintainer confirmed redistribution permission for the supplied aircraft
  and explosion files; that confirmation does not relicense them under MIT.

See **[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)** and
[the supplied-asset permission record](assets/licenses/SUPPLIED_ASSETS.md)
for attribution, provenance and separate asset terms.

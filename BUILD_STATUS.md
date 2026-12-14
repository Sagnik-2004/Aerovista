# AeroVista release preparation

Gameplay features are frozen. This update targets measured rendering costs,
input/checkpoint edge cases, portable asset packaging and documentation.

- Original code: MIT; separate third-party asset/code terms remain in
  [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
- Prepared runtime assets and required GPL corresponding source are bundled.
- Source archives, historical captures, caches and generated builds are excluded.
- Normal builds use installed OpenGL/GLFW/GLM packages and vendored libraries;
  no network fetch or separate asset download occurs during configuration/build.
- The latest measurements and verification are in [docs/performance.md](docs/performance.md).
- Repeatable laptop segments and targets are in [docs/benchmarking.md](docs/benchmarking.md).

Use the [README](README.md) for installation and complete controls.

Final audit: 33 CPU tests passed; native OpenGL resize/MSAA, dusk/rain,
texture/cache and transparency checks passed. The installed 1080p Beluga
night/rain launch succeeded from an unrelated directory. The source-tree
audit passes with bundled assets and no generated build directory.

The software renderer remains below the 20 FPS target; integrated/dedicated
GPU targets are unmeasured. See the actual timing tables, not targets, in
docs/performance.md.

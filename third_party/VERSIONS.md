# Frozen source dependencies for Stage 1

- GLAD generator: `glad2==2.0.8`.
- Generation: `python3 -m glad --api gl:core=3.3 --extensions '' --out-path third_party/glad --reproducible c`.
- The generated API is GLAD 2: include `<glad/gl.h>` and call
  `gladLoadGL((GLADloadfunc)glfwGetProcAddress)` after creating a current context.
  It is not the GLAD 1 `<glad/glad.h>` / `gladLoadGLLoader` API.
- Dear ImGui: tag `v1.91.9b`, core sources and GLFW/OpenGL3 backends. The backend is compiled through src/ui/ImGuiOpenGL.cpp with
  IMGUI_IMPL_OPENGL_LOADER_CUSTOM, reusing the project GLAD entry points.
  Bundled upstream source bytes remain unchanged.
- stb: commit `d14d46f6b44456eb88beac58cba833a4135d4c89`, image read/write headers.
- SHA-256 and source URL for each bundled file: `source_manifest.json`.
- GLFW >= 3.3, GLM and optional Assimp: local distro packages, not fetched or
  forcibly version-replaced by this project's build system.

No user needs to rerun the generator or download these sources. Updating a
dependency is an explicit later maintenance operation, with corresponding hash
and licence updates. The generator/Python environment is not part of the game.

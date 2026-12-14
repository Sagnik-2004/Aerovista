// Reuse the OpenGL entry points already loaded by Window through GLAD.
// This also keeps the UI on the same driver in explicit offscreen captures.
#include <glad/gl.h>
#define IMGUI_IMPL_OPENGL_LOADER_CUSTOM
#include "backends/imgui_impl_opengl3.cpp"

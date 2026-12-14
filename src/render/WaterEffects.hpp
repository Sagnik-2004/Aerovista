#pragma once
#include "render/Mesh.hpp"
#include "render/Shader.hpp"
#include <filesystem>
namespace av {
struct RenderFrame;
struct WaterEffectStats {int draws=0,triangles=0;};
class WaterEffects {
public:
    explicit WaterEffects(const std::filesystem::path& root);
    WaterEffectStats draw(const RenderFrame& frame);
private:
    Shader shader_;
    Mesh splash_;
};
}

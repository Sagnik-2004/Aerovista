#pragma once
#include "render/Shader.hpp"
#include "world/TimeOfDay.hpp"
namespace av {
inline void setFogUniforms(Shader& shader, const EnvironmentState& environment) {
    shader.set("uFogDensity",environment.hazeDensity);
    shader.set("uFogFalloff",environment.fogFalloff);
    shader.set("uFogBase",environment.fogBase);
    shader.set("uFogColour",environment.horizon);
}
}

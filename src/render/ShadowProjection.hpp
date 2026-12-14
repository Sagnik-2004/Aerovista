#pragma once
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

namespace av {
// Fixed extents in light space keep the texel footprint independent of camera FOV.
struct ShadowProjection {
    static constexpr float width = 64.f;
    static constexpr float depth = 512.f;
    glm::mat4 matrix{1};
    float texelMetres = 0;
};

inline ShadowProjection fitSunShadow(glm::vec3 focus, glm::vec3 toSun, int resolution) {
    ShadowProjection result;
    result.texelMetres = ShadowProjection::width / resolution;
    // The simulation's sun travels east-west. World Z is well away from its
    // direction throughout the day, including solar noon.
    const auto basis = glm::lookAt(glm::vec3(0), -glm::normalize(toSun), glm::vec3(0,0,1));
    glm::vec3 centre = basis * glm::vec4(focus, 1);
    centre.x = std::round(centre.x / result.texelMetres) * result.texelMetres;
    centre.y = std::round(centre.y / result.texelMetres) * result.texelMetres;
    constexpr float half = ShadowProjection::width * .5f;
    result.matrix = glm::ortho(-half, half, -half, half, -ShadowProjection::depth*.5f,
                               ShadowProjection::depth*.5f) * glm::translate(glm::mat4(1), -centre) * basis;
    return result;
}
}

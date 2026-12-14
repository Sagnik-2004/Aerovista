#pragma once
#include "render/Shader.hpp"
#include <array>
namespace av {
struct LocalLightSample {
    int count=0;std::array<glm::vec4,8> positions{},colours{};
    glm::vec4 firePosition{0};float fireStrength=0;
    bool shadow=false;glm::mat4 projection{1};
    void uniforms(Shader& shader)const;
};
}

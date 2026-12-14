#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <stdexcept>

namespace av {
struct Transform {
    glm::vec3 position{0},scale{1};
    glm::quat rotation{1,0,0,0};
    glm::mat4 matrix() const {
        return glm::translate(glm::mat4(1),position)*glm::mat4_cast(glm::normalize(rotation))*glm::scale(glm::mat4(1),scale);
    }
    void rotate(glm::vec3 axis,float radians,bool worldSpace=false) {
        if(glm::length(axis)<1e-6f) throw std::invalid_argument("Rotation axis is zero");
        const auto delta=glm::angleAxis(radians,glm::normalize(axis));
        rotation=glm::normalize(worldSpace?delta*rotation:rotation*delta);
    }
};
inline Transform interpolate(const Transform& a,const Transform& b,float t) {
    t=std::clamp(t,0.f,1.f);Transform result;
    result.position=glm::mix(a.position,b.position,t);result.scale=glm::mix(a.scale,b.scale,t);
    result.rotation=glm::normalize(glm::slerp(a.rotation,b.rotation,t));return result;
}
}

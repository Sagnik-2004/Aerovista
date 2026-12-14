#pragma once
#include "assets/ModelAsset.hpp"
namespace av {
struct HumanMotion {
    float phase=0,amount=0;bool climbing=false;
    glm::vec2 support{0}; // Left/right tread height relative to the body, metres.
    float duck=0;
};
// A contact/return gait: feet move backwards during stance, lift only during
// recovery, and two-bone IK places the ankles without pendulum-like straight legs.
glm::vec2 humanFootCycle(float phase,bool climbing=false); // forward, lift (metres)
class HumanRig {
public:
    void bind(const ModelAsset& asset);
    std::vector<glm::mat4> pose(const HumanMotion& motion)const;
private:
    const ModelAsset* asset_=nullptr;
    std::vector<glm::mat4> bind_;
    std::unordered_map<std::string,int> nodes_;
    float units_=1;
};
}

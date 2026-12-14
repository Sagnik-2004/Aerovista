#include "assets/CockpitRig.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
namespace av {
std::unordered_map<std::string,glm::mat4> cockpitRigDeltas(const ModelAsset& asset,const CockpitRigState& state,bool cockpitView){
    std::unordered_map<std::string,glm::mat4> out;if(!cockpitView)return out;
    const float roll=std::clamp(state.roll,-1.f,1.f),pitch=std::clamp(state.pitch,-1.f,1.f);
    for(const auto& node:asset.nodes){const auto& name=node.name;
        if(name.rfind("cockpit.yoke.",0)==0)out[name]=glm::translate(glm::mat4(1),{0,0,pitch*.045f})*glm::rotate(glm::mat4(1),-roll*glm::radians(32.f),{0,0,1});
        else if(name.rfind("cockpit.throttle.",0)==0)out[name]=glm::rotate(glm::mat4(1),-std::clamp(state.throttle,0.f,1.f)*glm::radians(38.f),{1,0,0});
        else if(name=="cockpit.flaps")out[name]=glm::translate(glm::mat4(1),{0,.012f*state.flapLever,.045f*state.flapLever});
        else if(name=="cockpit.parkingBrake")out[name]=glm::translate(glm::mat4(1),{0,state.parkingBrake?.025f:0.f,0});
    }
    return out;
}
}

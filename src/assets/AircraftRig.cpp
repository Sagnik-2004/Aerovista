#include "assets/AircraftRig.hpp"
#include <glm/gtc/matrix_transform.hpp>
namespace av {
std::unordered_map<std::string,glm::mat4> aircraftRigDeltas(const ModelAsset& asset,const AircraftRigState& a){
    std::unordered_map<std::string,glm::mat4> out;
    const auto root=asset.nodes.empty()?std::string():asset.nodes[0].name;
    const bool etihad=root.find("Etihad")!=std::string::npos,boeing757=root.find("757")!=std::string::npos;
    const bool cessna=root.find("182")!=std::string::npos,fighter=root.find("MiG")!=std::string::npos,beluga=root.find("Beluga")!=std::string::npos;
    const bool physicalRig=etihad||boeing757||cessna||fighter||beluga;
    const auto rotate=[&](const std::string& name,float angle,glm::vec3 axis){out[name]=glm::rotate(glm::mat4(1),angle,axis);};
    rotate("propeller",a.fan*(cessna?6.f:1.f),{0,0,1});
    for(const auto& node:asset.nodes){const auto& name=node.name;
        if(name.rfind("fan.",0)==0)rotate(name,a.fan,{0,0,1});
        else if(name.rfind("wheel.",0)==0){
            const bool nose=name.find("nose")!=std::string::npos;
            const float ratio=physicalRig?.285f/(cessna?(nose?.176f:.208f):etihad?(nose?.65f:.71f):beluga?(nose?.51f:.63f):fighter?(nose?.27f:.37f):(nose?.44f:.48f)):(nose?1.96f:1.9f);
            auto roll=glm::rotate(glm::mat4(1),-a.wheel*ratio,glm::vec3(1,0,0));
            if(nose)roll=glm::rotate(glm::mat4(1),-a.steering,glm::vec3(0,1,0))*roll;
            out[name]=roll;
        }
    }
    rotate("aileron.left",a.aileron,{1,0,0});rotate("aileron.right",-a.aileron,{1,0,0});
    rotate("flap.left",a.flaps,{1,0,0});rotate("flap.right",a.flaps,{1,0,0});
    rotate("elevator.left",a.elevator,{1,0,0});rotate("elevator.right",a.elevator,{1,0,0});rotate("rudder",a.rudder,{0,1,0});rotate("rudder.left",a.rudder,{0,1,0});rotate("rudder.right",a.rudder,{0,1,0});
    rotate("gear.left",glm::radians(boeing757?100.f:(fighter||beluga)?95.f:78.f)*(cessna?0:a.gear),{0,0,1});rotate("gear.right",-glm::radians(boeing757?100.f:(fighter||beluga)?95.f:78.f)*(cessna?0:a.gear),{0,0,1});
    rotate("gear.body.left",glm::radians(82.f)*(cessna?0:a.gear),{0,0,1});rotate("gear.body.right",-glm::radians(82.f)*(cessna?0:a.gear),{0,0,1});
    rotate("gear.nose",glm::radians(physicalRig?-95.f:a.jet?110.f:-80.f)*(cessna?0:a.gear),{1,0,0});
    out["door.forward.left"]=glm::translate(glm::mat4(1),glm::vec3(a.doorOpen?-.08f:0,0,0))*glm::rotate(glm::mat4(1),a.doorOpen?glm::radians(-155.f):0.f,glm::vec3(0,1,0));
    return out;
}
}

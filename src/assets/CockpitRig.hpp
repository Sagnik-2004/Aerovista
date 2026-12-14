#pragma once
#include "assets/ModelAsset.hpp"
namespace av {
// Actual simulation/actuator state, plus the positions of the pilot's controls.
// Mechanical cabin animation is evaluated only for the cockpit camera.
struct CockpitRigState {
    float pitch=0,roll=0,yaw=0,throttle=0,spool=0,gear=1,flaps=0,trim=0,flapLever=0;
    bool gearDown=true,engineOn=false,parkingBrake=false,lights=true;
};
std::unordered_map<std::string,glm::mat4> cockpitRigDeltas(const ModelAsset&,const CockpitRigState&,bool cockpitView);
}

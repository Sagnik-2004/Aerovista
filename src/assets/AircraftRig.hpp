#pragma once
#include "assets/ModelAsset.hpp"
#include <unordered_map>
namespace av {
struct AircraftRigState {
    float fan=0,aileron=0,elevator=0,rudder=0,gear=0,flaps=0,steering=0,wheel=0;
    bool jet=true,doorOpen=false;
};
// Pure node transforms shared by the renderer and display-independent rig tests.
std::unordered_map<std::string,glm::mat4> aircraftRigDeltas(const ModelAsset& asset,const AircraftRigState& state);
}

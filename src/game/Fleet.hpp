#pragma once
#include "flight/FlightDynamics.hpp"
#include "scene/Transform.hpp"
#include "world/Region.hpp"
#include <array>
namespace av {
struct FleetAircraft {
    const char* id;const char* name;const char* exterior;const char* cockpit;
    int engines;bool jet;glm::vec3 scale;float eyeX,eyeY,eyeZ;
    glm::vec3 door={-1.84f,.110152f,-14.57049f};
    bool stairs=true,fixedGear=false;
};
const std::array<FleetAircraft,6>& aircraftFleet();
int fleetIndex(const std::string& id);
FlightParameters fleetParameters(int index,const std::filesystem::path& root);
Transform fleetPose(int aircraft,int airport);
Transform terminalStandPose(int airport,int gate);
glm::mat4 fleetModelTransform(int index);
glm::vec3 fleetCockpitEye(int index);
struct AirportBridgePart {RegionBox box;bool glass=false;};
std::vector<AirportBridgePart> terminalBoardingBridge(int airport,int gate);
int terminalFleetIndex(int airport,int gate);
std::array<glm::vec3,4> fleetExhausts(int index);
}

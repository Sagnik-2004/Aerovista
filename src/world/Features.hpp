#pragma once
#include "world/Terrain.hpp"
#include "world/Region.hpp"
#include <cmath>
namespace av {
inline double riverCentre(double z){return 4300+1000*std::sin(z*.00018)+450*std::sin(z*.00053);}
struct LakeDefinition {glm::dvec2 centre;glm::dvec2 half;double level;};
inline const LakeDefinition& inlandLake(){static const LakeDefinition l{{-6500,-6000},{2600,1800},120};return l;}
inline bool lakeArea(double x,double z){const auto& l=inlandLake();return std::abs(x-l.centre.x)<l.half.x&&std::abs(z-l.centre.y)<l.half.y;}
struct BridgeDefinition {glm::dvec2 centre;double level=0,halfSpan=340,halfWidth=9,ramp=750,leftHeight=0,rightHeight=0;};
std::vector<BridgeDefinition> prepareBridges(const Terrain& terrain);
bool bridgeSurface(const BridgeDefinition&,double x,double z,double& height,glm::dvec3& normal);
std::vector<RegionBox> bridgeObstacles(const BridgeDefinition&);
}

#pragma once
#include "world/Terrain.hpp"
#include "world/Region.hpp"
#include "effects/Smoke.hpp"
namespace av {
enum class LightMount {Pole,LinearHighBay,UfoHighBay,SealedFlood};
struct WorldLight {
    glm::vec3 position,colour;float range=60,height=8;
    LightMount mount=LightMount::Pole;
    bool ceiling()const{return mount!=LightMount::Pole;}
    bool marker()const{return !ceiling()&&height<2;}
};
std::array<RegionBox,2> lightFixture(const WorldLight& light);
std::vector<WorldLight> hangarCeilingLights(bool expanded);
float lightDistanceWeight(const WorldLight& light,glm::vec3 eye);
std::vector<WorldLight> worldLights(const Terrain& terrain);
struct LightBeacon {glm::vec3 position,colour;float radius=.2f,range=26000;bool runway=false,indoor=false;};
std::vector<LightBeacon> worldLightBeacons(const Terrain& terrain);
void appendNightLights(const std::vector<LightBeacon>& lights,glm::vec3 eye,float night,std::vector<SmokeSprite>& out);
std::vector<RegionBox> lightObstacles(const Terrain& terrain);
}

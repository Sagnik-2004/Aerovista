#pragma once
#include "world/Terrain.hpp"
namespace av {
struct SceneryBuilding {glm::vec3 centre,half,colour;bool detail=false,roof=false;};
std::vector<SceneryBuilding> worldBuildings(const Terrain& terrain);
}

#pragma once
#include "world/Terrain.hpp"
namespace av {
struct SceneryPatch {Geometry nearMesh,farMesh;glm::vec3 minimum{1e9f},maximum{-1e9f};bool vegetation=false;};
std::vector<SceneryPatch> sceneryGeometry(const Terrain& terrain);
}

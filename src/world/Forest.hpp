#pragma once
#include "world/Surface.hpp"
#include <array>
#include <glm/gtc/constants.hpp>
namespace av {
enum class TreeSpecies {Oak,Birch,Pine,SnowPine,Palm,Acacia,Count};
struct TreeInstance {glm::vec4 position;glm::vec4 colourYaw;};
struct ForestPatch {glm::vec3 minimum{1e9f},maximum{-1e9f};std::array<std::vector<TreeInstance>,6> trees;};
TreeSpecies treeSpecies(float x,float z,float height);
class Forest {
public:
    explicit Forest(const Terrain& terrain);
    const std::vector<ForestPatch>& patches()const{return patches_;}
    std::size_t count()const{return count_;}
private:std::vector<ForestPatch> patches_;std::size_t count_=0;
};
}

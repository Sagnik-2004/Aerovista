#pragma once
#include "world/Surface.hpp"
#include <map>
#include <stdexcept>
namespace av {
struct GrassInstance {glm::vec4 placement{0},orientation{0,1,0,0},variation{1};};
class GrassField {
public:
    explicit GrassField(const Terrain& terrain,int grid=12):terrain_(terrain),world_(&terrain),grid_(grid){if(grid<4||grid>24)throw std::invalid_argument("Grass tile density budget exceeded");}
    bool eligible(float x,float z)const;
    void nearby(glm::vec3 eye,float radius,std::size_t budget,std::vector<GrassInstance>& output);
    std::size_t cachedTiles()const{return tiles_.size();}
private:
    std::vector<GrassInstance> tile(int x,int z)const;
    const Terrain& terrain_;SurfaceWorld world_;
    int grid_=12;
    std::map<std::pair<int,int>,std::vector<GrassInstance>> tiles_;
};
}

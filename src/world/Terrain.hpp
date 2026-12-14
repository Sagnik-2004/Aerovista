#pragma once
#include "render/Geometry.hpp"
#include <cstdint>
namespace av {
struct TerrainSample {float height=0;glm::vec3 normal{0,1,0};bool inside=false;};
class Terrain {
public:
    explicit Terrain(int cells=256,float extent=4096.f,std::uint32_t seed=47);
    TerrainSample sample(float x,float z)const;
    const Geometry& geometry()const{return geometry_;}
    int cells()const{return cells_;}
    float extent()const{return extent_;}
    float spacing()const{return coreExtent_/coreCells_;}
    float coreExtent()const{return coreExtent_;}
    int coreCells()const{return coreCells_;}
    int outerCells()const{return outerCells_;}
    float coordinate(int i)const{return axis_.at(i);}
    bool expanded()const{return extent_>8192;}
    std::vector<unsigned char> navigationMap(int resolution=768)const;
    static constexpr float seaLevel=-8.f;
private:
    float generate(float x,float z)const;
    float at(int x,int z)const{return heights_[static_cast<std::size_t>(z)*(cells_+1)+x];}
    int cells_,coreCells_,outerCells_;float extent_,coreExtent_;std::uint32_t seed_;
    std::vector<float> axis_;
    std::vector<float> heights_;
    Geometry geometry_;
};
// Rasterise a road mask over the exact terrain surface, rather than a second
// ribbon mesh that could float or intersect a different terrain triangulation.
std::vector<unsigned char> makeRoadMask(int resolution,float extent);
}

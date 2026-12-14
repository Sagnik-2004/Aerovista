#pragma once
#include "world/Surface.hpp"
#include <vector>
namespace av {
enum class AirportRole {Visitor,Passenger,GroundCrew,AirportStaff};
struct AirportPerson {
    glm::vec3 feet{0},direction{0,0,-1};float phase=0,height=1.75f;
    glm::vec3 shirt{.3f},trousers{.04f};
    AirportRole role=AirportRole::Passenger;
    bool female=false,child=false,walking=false,baggage=false;
    int family=-1,id=0;
};
class AirportPopulation {
public:
    explicit AirportPopulation(const Terrain& terrain):world_(&terrain),expanded_(terrain.expanded()){}
    void sample(double seconds,glm::vec3 eye,std::vector<AirportPerson>& out)const;
private:
    SurfaceWorld world_;bool expanded_;
};
}

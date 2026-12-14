#include "game/BoardingStairs.hpp"
#include "game/Fleet.hpp"
namespace av {
BoardingStairs fleetBoardingStairs(int index,const Transform& aircraft,const SurfaceWorld& world){return boardingStairs(aircraft,world,aircraftFleet().at(index).door);}
std::vector<BoardingStairs> nearbyBoardingStairs(glm::vec3 feet,const Transform& active,const SurfaceWorld& world,int index,int homeAirport){
    std::vector<BoardingStairs> out;out.reserve(5);
    if(aircraftFleet()[index].stairs){auto stairs=fleetBoardingStairs(index,active,world);if(stairs.valid)out.push_back(stairs);}
    if(!world.expanded())return out;
    const auto add=[&](int f,const Transform& pose){if(glm::length(glm::vec2(pose.position.x-feet.x,pose.position.z-feet.z))>75)return;auto stairs=fleetBoardingStairs(f,pose,world);if(stairs.valid)out.push_back(stairs);};
    for(int a=0;a<int(regionAirports().size());++a){const auto& airport=regionAirports()[a];if(glm::length(glm::vec2(airport.centre)-glm::vec2(feet.x,feet.z))>950)continue;
        for(int f=0;f<6;++f)if(aircraftFleet()[f].stairs&&(a!=homeAirport||f!=index))add(f,fleetPose(f,a));
    }return out;
}
}

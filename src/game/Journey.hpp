#pragma once
#include <algorithm>
#include "flight/FlightSimulation.hpp"
#include "world/Region.hpp"
namespace av {
class Journey {
public:
    void setDestination(int destination){if(destination_!=destination){destination_=std::clamp(destination,0,5);reset();}}
    int destination()const{return destination_;}
    void reset(){departed_=complete_=false;}
    void update(const FlightSimulation& sim,bool parking,bool engine,double throttle){
        const auto& p=sim.state().position;const auto floor=sim.world().sample(p.x,p.z);
        if(!sim.ground().crashed&&!sim.ground().onGround&&p.y-floor.height>15)departed_=true;
        const auto& a=regionAirports()[destination_];
        const bool destination=regionRunway(a,p.x,p.z)||regionPavement(a,p.x,p.z);
        if(departed_&&destination&&sim.ground().onGround&&!sim.ground().crashed&&
           sim.systems().gear>.97&&glm::length(sim.state().velocity)<.2&&parking&&!engine&&throttle<=.02)complete_=true;
    }
    bool departed()const{return departed_;}bool complete()const{return complete_;}
    double distance(glm::dvec3 p)const{return glm::length(regionAirports()[destination_].centre-glm::dvec2(p.x,p.z));}
    double bearing(glm::dvec3 p)const{
        const auto delta=regionAirports()[destination_].centre-glm::dvec2(p.x,p.z);
        return std::fmod(glm::degrees(std::atan2(delta.x,-delta.y))+360.,360.);
    }
private:int destination_=1;bool departed_=false,complete_=false;
};
}

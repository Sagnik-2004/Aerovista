#pragma once
#include "flight/FlightSimulation.hpp"
#include "game/BoardingStairs.hpp"
#include "scene/Transform.hpp"
#include <string>
#include <array>

namespace av {
struct ParkedState {
    bool onGround=false,parkingBrake=false,engineOn=true,crashed=false;
    double groundSpeed=0,throttle=0,gear=1;
};
ParkedState parkedState(const FlightSimulation& simulation,bool parkingBrake,bool engineOn,double throttle);
class Player {
public:
    void setExpanded(bool enabled){expanded_=enabled;}
    void setTransport(bool enabled){transport_=enabled;}
    void setAircraftContext(int index,int homeAirport){aircraftIndex_=index;homeAirport_=homeAirport;}
    int homeAirport()const{return homeAirport_;}
    bool stairSurface(glm::vec3 point,const SurfaceWorld& world,const Transform& aircraft,float& height)const;
    void reset(glm::vec3 airportOffset=glm::vec3(0));
    void seat() {onFoot_=false;velocity_={0,0,0};}
    void place(glm::vec3 feet){position_=previous_=feet;displayHeight_=previousDisplayHeight_=feet.y;velocity_={0,0,0};onFoot_=true;boarding_=false;}
    bool onFoot() const {return onFoot_;}
    bool boarding()const{return boarding_;}
    void look(float yaw,float pitch);
    void walk(double dt,glm::vec2 input,bool sprint,const SurfaceWorld& world,const Transform& aircraft);
    glm::vec3 feet(float alpha=1) const;
    glm::vec3 eye(float alpha=1) const {return feet(alpha)+glm::vec3(0,1.68f,0);}
    glm::vec3 direction() const;
    float stride()const{return stride_;}
    float movement()const{return movement_;}
    glm::vec3 walkingDirection()const{return walkingDirection_;}
    const std::string& message() const {return message_;}
    std::string prompt(const Transform& aircraft,const ParkedState& parked,const SurfaceWorld& world) const;
    bool interact(const Transform& aircraft,const ParkedState& parked,const SurfaceWorld& world);
    static std::string exitBlocker(const ParkedState& parked);
private:
    bool nearDoor(const Transform& aircraft,const SurfaceWorld& world) const;
    bool blocked(glm::vec3 from,glm::vec3 to,const SurfaceWorld& world,const Transform& aircraft) const;
    Surface walkingSurface(glm::vec3 point,const SurfaceWorld& world,const Transform& aircraft)const;
    bool transport_=false,expanded_=false;int aircraftIndex_=0,homeAirport_=0;
    bool onFoot_=false;
    glm::vec3 velocity_{0};
    glm::vec3 previous_{32,.015f,24.5f},position_{32,.015f,24.5f};
    float yaw_=90,pitch_=0;
    float stride_=0;
    float movement_=0;glm::vec3 walkingDirection_{1,0,0};
    float displayHeight_=.015f,previousDisplayHeight_=.015f;
    bool boarding_=false;
    std::array<glm::vec3,6> boardingPath_{};
    int boardingLeg_=0;
    std::string message_;
};
}

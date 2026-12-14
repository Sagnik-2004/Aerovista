#include "game/Player.hpp"
#include "game/BoardingStairs.hpp"
#include "game/Fleet.hpp"
#include <algorithm>
#include <cmath>
namespace av {
ParkedState parkedState(const FlightSimulation& sim,bool brake,bool engine,double throttle) {
    return {sim.ground().onGround,brake,engine,sim.ground().crashed,
            glm::length(sim.state().velocity),throttle,sim.systems().gear};
}
void Player::reset(glm::vec3 airportOffset) {
    onFoot_=true;position_=previous_={32,.015f,24.5f};
    if(transport_)position_=previous_={118,.015f,24.5f};else if(expanded_)position_=previous_={32,.015f,-275.5f};
    position_+=airportOffset;previous_=position_;
    displayHeight_=previousDisplayHeight_=position_.y;
    velocity_={0,0,0};yaw_=90;pitch_=0;stride_=0;movement_=0;walkingDirection_={1,0,0};boarding_=false;message_.clear();
}
void Player::look(float yaw,float pitch) {
    yaw_=std::remainder(yaw_+yaw,360.f);
    pitch_=std::clamp(pitch_+pitch,-75.f,75.f);
}
glm::vec3 Player::direction() const {
    const float yaw=glm::radians(yaw_),pitch=glm::radians(pitch_);
    return {std::sin(yaw)*std::cos(pitch),std::sin(pitch),-std::cos(yaw)*std::cos(pitch)};
}
glm::vec3 Player::feet(float alpha) const {alpha=std::clamp(alpha,0.f,1.f);auto p=glm::mix(previous_,position_,alpha);p.y=glm::mix(previousDisplayHeight_,displayHeight_,alpha);return p;}
bool Player::stairSurface(glm::vec3 point,const SurfaceWorld& world,const Transform& aircraft,float& height)const{
    bool found=false;float best=-1e9f;
    for(const auto& stairs:nearbyBoardingStairs(point,aircraft,world,aircraftIndex_,homeAirport_)){float h=0;if(stairs.surface(point,h)&&h>best){best=h;found=true;}}
    if(found)height=best;
    return found;
}
Surface Player::walkingSurface(glm::vec3 point,const SurfaceWorld& world,const Transform& aircraft)const{
    auto surface=world.sample(point.x,point.z,point.y+.5f);float height=0;
    if(stairSurface(point,world,aircraft,height)&&height>=surface.height&&height<=point.y+.23f){surface.height=height;surface.normal={0,1,0};surface.valid=true;surface.kind=SurfaceKind::Apron;}
    return surface;
}
bool Player::blocked(glm::vec3 from,glm::vec3 to,const SurfaceWorld& world,const Transform& aircraft) const {
    for(const auto& stairs:nearbyBoardingStairs(from,aircraft,world,aircraftIndex_,homeAirport_))if(stairs.blocksStep(from,to))return true;
    if(world.obstacle(glm::dvec3(from+glm::vec3(0,.85f,0)),
                      glm::dvec3(to+glm::vec3(0,.85f,0)),.32))return true;
    const auto surface=walkingSurface(to,world,aircraft);
    if(!surface.valid||surface.kind==SurfaceKind::Water||surface.normal.y<.60||std::abs(surface.height-from.y)>.35)return true;
    // The measured platform is allowed to meet the real tapered nose; a broad
    // fuselage capsule must not stop the pilot short of its doorway.
    for(const auto& stairs:nearbyBoardingStairs(to,aircraft,world,aircraftIndex_,homeAirport_)){float tread=0;
        if(stairs.surface(to,tread)&&std::abs(tread-surface.height)<.02f&&stairs.local(to).x<=BoardingStairs::doorX-.25f)return false;}
    // A conservative walking collision capsule around the fuselage.
    const auto local=glm::vec3(glm::inverse(aircraft.matrix())*glm::vec4(to,1));
    if(aircraftIndex_==4)return std::abs(local.x)<1.5f&&local.z> -18.f&&local.z<17.f;
    return transport_?(std::abs(local.x)<2.1f&&local.z> -19.5f&&local.z<19.f):
                      (std::abs(local.x)<.92f && local.z> -2.2f && local.z<3.4f);
}
void Player::walk(double dt,glm::vec2 input,bool sprint,const SurfaceWorld& world,const Transform& aircraft) {
    previous_=position_;
    previousDisplayHeight_=displayHeight_;
    if(boarding_){
        const auto delta=boardingPath_[boardingLeg_+1]-position_;const float length=glm::length(delta);
        const float distance=static_cast<float>(dt)*1.65f;
        if(length<=distance+.02f){position_=boardingPath_[++boardingLeg_];if(boardingLeg_==5){boarding_=false;onFoot_=false;message_="Boarded via stairs. Start engine (Tab), release parking brake (P), then taxi.";}}
        else position_+=delta*(distance/length);
        if(boarding_){const auto stairs=fleetBoardingStairs(aircraftIndex_,aircraft,world);float tread=0;if(stairs.surface(position_,tread))position_.y=tread;}
        if(glm::length(glm::vec2(delta.x,delta.z))>.001f)yaw_=glm::degrees(std::atan2(delta.x,-delta.z));
        movement_=glm::mix(movement_,1.f,1-std::exp(-static_cast<float>(dt)*10));
        walkingDirection_={std::sin(glm::radians(yaw_)),0,-std::cos(glm::radians(yaw_))};
        stride_+=glm::length(glm::vec2(position_.x-previous_.x,position_.z-previous_.z))*8.5f;
        displayHeight_=glm::mix(displayHeight_,position_.y,1-std::exp(-static_cast<float>(dt)*18));
        return;
    }
    if(glm::length(input)>1)input=glm::normalize(input);
    const float yaw=glm::radians(yaw_);float speed=sprint?3.8f:1.55f;
    if(transport_){float tread=0;if(fleetBoardingStairs(aircraftIndex_,aircraft,world).surface(position_,tread)&&std::abs(tread-position_.y)<.4f)speed=sprint?2.f:1.45f;}
    const auto forward=glm::vec3(std::sin(yaw),0,-std::cos(yaw));
    const auto right=glm::vec3(std::cos(yaw),0,std::sin(yaw));
    const auto desired=(forward*input.y+right*input.x)*speed;
    const float response=glm::length(input)>.01f?7.5f:11.f;
    velocity_=glm::mix(velocity_,desired,1-std::exp(-static_cast<float>(dt)*response));
    if(glm::length(velocity_)<.004f)velocity_={0,0,0};
    const auto delta=velocity_*static_cast<float>(dt);
    // Axis sliding preserves movement along a wall without tunnelling through it.
    for(int axis:{0,2}) {
        auto next=position_;next[axis]+=delta[axis];
        if(!blocked(position_,next,world,aircraft))position_=next;else velocity_[axis]=0;
    }
    const auto floor=walkingSurface(position_,world,aircraft);
    position_.y=static_cast<float>(floor.height);
    displayHeight_=glm::mix(displayHeight_,position_.y,1-std::exp(-static_cast<float>(dt)*18));
    const float travelled=glm::length(glm::vec2(position_.x-previous_.x,position_.z-previous_.z));
    movement_=glm::mix(movement_,std::clamp(travelled/static_cast<float>(std::max(dt,.0001))/1.5f,0.f,1.f),1-std::exp(-static_cast<float>(dt)*12));
    if(travelled>.0001f){const auto target=glm::normalize(glm::vec3(position_.x-previous_.x,0,position_.z-previous_.z));const auto blended=glm::mix(walkingDirection_,target,1-std::exp(-static_cast<float>(dt)*14));walkingDirection_=glm::length(blended)>.01f?glm::normalize(blended):target;}
    if(travelled>.0001f)stride_+=travelled*4.5f;
}
std::string Player::exitBlocker(const ParkedState& p) {
    if(p.crashed)return "Reset the crashed aircraft before exiting.";
    if(!p.onGround||p.gear<.97)return "Exit requires the aircraft on its landing gear.";
    if(p.groundSpeed>.20)return "Stop the aircraft before exiting.";
    if(p.throttle>.02)return "Set throttle to idle (Z).";
    if(p.engineOn)return "Shut down the engine (Tab).";
    if(!p.parkingBrake)return "Set parking brake (P).";
    return {};
}
bool Player::nearDoor(const Transform& aircraft,const SurfaceWorld& world) const {
    if(transport_){const auto stairs=fleetBoardingStairs(aircraftIndex_,aircraft,world);return stairs.valid&&glm::length(position_-stairs.platform())<1.25f&&std::abs(position_.y-stairs.platform().y)<.35f;}
    for(float side:{-1.f,1.f}) {
        auto source=aircraftIndex_==0?glm::vec3(-1.1f,0,-.45f):aircraftFleet()[aircraftIndex_].door;source.x=side*std::abs(source.x);auto door=glm::vec3(aircraft.matrix()*glm::vec4(source,1));
        const auto delta=glm::vec2(door.x-position_.x,door.z-position_.z);
        if(glm::length(delta)<=2.3f &&
           !world.obstacle(glm::dvec3(position_+glm::vec3(0,.9f,0)),glm::dvec3(door),.15))return true;
    }
    return false;
}
std::string Player::prompt(const Transform& aircraft,const ParkedState& p,const SurfaceWorld& world) const {
    if(onFoot_) {
        if(boarding_)return "Climbing boarding stairs...";
        if(transport_){const auto stairs=fleetBoardingStairs(aircraftIndex_,aircraft,world);if(stairs.valid&&glm::length(position_-stairs.bottom())<2.f)return exitBlocker(p).empty()?"Enter - climb boarding stairs":"Aircraft must be safely parked before boarding.";}
        if(nearDoor(aircraft,world))return exitBlocker(p).empty()?"Enter - board aircraft":"Aircraft must be safely parked before boarding.";
        return transport_?"Walk to the foot of the mobile boarding stairs at the forward left door.":"Walk through the open hangar to the cockpit side.";
    }
    const auto blocked=exitBlocker(p);
    return blocked.empty()?"Enter - exit aircraft":blocked;
}
bool Player::interact(const Transform& aircraft,const ParkedState& parked,const SurfaceWorld& world) {
    const auto reason=exitBlocker(parked);
    if(!reason.empty()){message_=reason;return false;}
    if(onFoot_) {
        if(boarding_){message_="Climbing boarding stairs...";return false;}
        if(transport_&&!nearDoor(aircraft,world)){
            const auto stairs=fleetBoardingStairs(aircraftIndex_,aircraft,world);
            if(!stairs.valid||glm::length(position_-stairs.bottom())>=2){message_="Move to the foot of the mobile boarding stairs.";return false;}
            const auto upper=stairs.point({BoardingStairs::topX,stairs.height,BoardingStairs::doorZ});
            boardingPath_={position_,stairs.bottom(),stairs.firstTread(),upper,stairs.platform(),stairs.point({BoardingStairs::doorX+.2f,stairs.height,BoardingStairs::doorZ})};
            for(std::size_t i=1;i<boardingPath_.size();++i)if(world.obstacle(glm::dvec3(boardingPath_[i-1]+glm::vec3(0,1,0)),glm::dvec3(boardingPath_[i]+glm::vec3(0,1,0)),.25)){message_="The boarding stairs are obstructed.";return false;}
            boardingLeg_=0;boarding_=true;message_="Climbing the boarding stairs.";return true;
        }
        if(!nearDoor(aircraft,world)){message_="Move closer to a cockpit door.";return false;}
        if(transport_){const auto stairs=fleetBoardingStairs(aircraftIndex_,aircraft,world);boardingPath_[4]=position_;boardingPath_[5]=stairs.point({BoardingStairs::doorX+.2f,stairs.height,BoardingStairs::doorZ});boardingLeg_=4;boarding_=true;message_="Entering through the forward passenger door.";return true;}
        onFoot_=false;message_="Boarded. Start engine (Tab), release parking brake (P), then taxi.";
        return true;
    }
    if(transport_){
        const auto stairs=fleetBoardingStairs(aircraftIndex_,aircraft,world);
        if(!stairs.valid){message_="No safe boarding stairs can be deployed here.";return false;}
        const auto next=stairs.platform();
        if(world.obstacle(glm::dvec3(next+glm::vec3(0,.9f,0)),glm::dvec3(next+glm::vec3(0,.9f,0)),.3)){message_="The stairs platform is obstructed.";return false;}
        position_=previous_=next;displayHeight_=previousDisplayHeight_=next.y;const auto facing=stairs.bottom()-next;yaw_=glm::degrees(std::atan2(facing.x,-facing.z));pitch_=-8;onFoot_=true;boarding_=false;
        walkingDirection_=glm::normalize(glm::vec3(facing.x,0,facing.z));
        message_="Aircraft parked. Walk down the boarding stairs.";return true;
    }
    for(float side:{-1.f,1.f}) {
        auto exit=aircraftIndex_==0?glm::vec3(side*1.8f,0,-.45f):aircraftFleet()[aircraftIndex_].door;
        if(aircraftIndex_!=0)exit.x=side*(std::abs(exit.x)+.7f/aircraft.scale.x);
        auto next=glm::vec3(aircraft.matrix()*glm::vec4(exit,1));
        const auto floor=world.sample(next.x,next.z);
        if(!floor.valid||floor.kind==SurfaceKind::Water)continue;
        next.y=static_cast<float>(floor.height);
        auto entry=aircraftIndex_==0?glm::vec3(side*.8f,0,-.45f):aircraftFleet()[aircraftIndex_].door;entry.x=side*std::abs(entry.x);
        const auto start=glm::vec3(aircraft.matrix()*glm::vec4(entry,1));
        if(world.obstacle(glm::dvec3(start),glm::dvec3(next+glm::vec3(0,.9f,0)),.32))continue;
        if(blocked(next,next,world,aircraft))continue;
        position_=previous_=next;
        displayHeight_=previousDisplayHeight_=next.y;
        const auto look=aircraft.position-next;yaw_=glm::degrees(std::atan2(look.x,-look.z));pitch_=-10;
        onFoot_=true;message_="Aircraft parked. You are on foot.";
        return true;
    }
    message_="Both cockpit exits are obstructed.";
    return false;
}
}

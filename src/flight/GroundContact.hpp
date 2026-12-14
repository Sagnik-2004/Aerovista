#pragma once
#include "flight/FlightDynamics.hpp"
#include "world/Surface.hpp"
#include <array>
namespace av {
struct GroundControls {bool gearDown=true,parkingBrake=false;int flapDetent=0;double brake=0,steering=0;};
struct AircraftSystems {double gear=1,flaps=0,steeringDeg=0,wheelAngle=0;bool gearDown=true,gearInhibited=false;};
struct GroundReport {
    bool onGround=false,crashed=false,onRunway=false,tailContact=false;
    int contacts=0,takeoffs=0,landings=0;
    double normalForce=0,lastTouchdownSpeed=0,maxPenetration=0,brake=0;
    glm::dvec3 reaction{0};
    glm::dvec3 impactPoint{0},impactNormal{0,1,0},impactVelocity{0};bool impactWater=false;
    bool impactStructure=false;glm::dvec3 structureCentre{0},structureHalf{0};
    std::string reason;
};
class GroundContact {
public:
    explicit GroundContact(const Terrain* t=nullptr):world_(t){}
    void reset(bool ground=false);
    void resolve(FlightDynamics& flight,const FlightState& before,double dt,const AircraftSystems& systems,const GroundControls& controls);
    const GroundReport& report()const{return report_;}
    const SurfaceWorld& world()const{return world_;}
    void crash(const std::string& reason){report_.crashed=true;report_.reason=reason;}
    static constexpr double wheelDepth=1.095;
private:
    SurfaceWorld world_;GroundReport report_;
    bool departed_=false,wasGround_=false;
    double clearTime_=0;
};
}

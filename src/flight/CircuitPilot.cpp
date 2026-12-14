#include "flight/CircuitPilot.hpp"
#include <algorithm>
#include <cmath>
namespace av {
namespace {double wrap(double a){return std::remainder(a,360.);}}
PilotCommand CircuitPilot::update(const FlightSimulation& sim){
    if(sim.parameters().transport())return transport(sim);
    PilotCommand out;auto& u=out.flight;auto& g=out.ground;u.trim=0;u.engineOn=true;g.gearDown=true;g.flapDetent=1;
    const auto t=sim.telemetry(u);const auto& s=sim.state();const auto& p=sim.parameters();const auto& report=sim.ground();
    double targetPitch=0,targetBank=0;
    if(report.crashed){phase_="Crashed";u.throttle=0;g.brake=1;return out;}
    if(report.landings>0){
        phase_="Rollout";u.throttle=0;g.brake=1;g.flapDetent=2;
        if(t.groundSpeed<.15){done_=true;phase_="Parked / loop complete";g.parkingBrake=true;}
        targetPitch=0;u.yaw=std::clamp(wrap(-t.headingDeg)*.07-s.position.x*.04,-.5,.5);
    }else if(leg_==0){
        phase_="Takeoff";u.throttle=1;
        g.flapDetent=2;targetPitch=t.tas<27?0:10;
        u.yaw=std::clamp(wrap(-t.headingDeg)*.06-s.position.x*.05,-.5,.5);
        if(s.position.y>4&&s.position.z<-100)leg_=1;
    }else{
        // Wide right-hand circuit stays east of the mountain ridge.
        const glm::dvec2 waypoints[]={{900,-350},{1100,1000},{0,2300},{0,1500},{0,-220}};
        const int index=std::min(leg_-1,4);const auto target=waypoints[index];
        const glm::dvec2 delta=target-glm::dvec2(s.position.x,s.position.z);
        if(index<4&&glm::length(delta)<150)++leg_;
        const bool final=leg_>=4;
        phase_=final?"Approach":"Circuit";
        const double heading=final&&s.position.z<1900?glm::degrees(std::atan2(-s.position.x*.6,-(-500.))):glm::degrees(std::atan2(delta.x,-delta.y));
        // Final uses a look-ahead point on the runway centreline, not a pose snap.
        const double desired=final&&s.position.z<1900?glm::degrees(std::atan2(-s.position.x,400.)):heading;
        targetBank=std::clamp(wrap(desired-t.headingDeg)*.8,-25.,25.);
        double height=leg_>=3?160.:170.;
        if(final)height=1.105+std::max(0.,s.position.z-80)*.075;
        const double gamma=std::clamp((final?glm::degrees(std::atan2(-.075*std::max(0.,-s.velocity.z),std::max(t.tas,5.))):0.)+(height-s.position.y)*.12,-7.,9.);
        const double speed=final?32.:40.;
        g.gearDown=final||s.position.y<8;g.flapDetent=final?2:(s.position.y<60?2:0);
        const double cl=2*p.mass*p.gravity/std::max(100.,t.density*t.tas*t.tas*p.area*std::cos(glm::radians(targetBank)));
        const double alpha=glm::degrees((cl-p.cl0-p.flapLift*sim.systems().flaps)/p.clAlpha);
        targetPitch=std::clamp(alpha+gamma,-8.,15.);
        const double k=1/(glm::pi<double>()*p.efficiency*(p.span*p.span/p.area));
        const double cd=p.cd0+k*cl*cl+p.flapDrag*sim.systems().flaps+p.gearDrag*sim.systems().gear;
        const double drag=.5*t.density*t.tas*t.tas*p.area*cd;
        const double maxThrust=std::min(p.staticThrust,p.powerWatts*p.propEfficiency/std::max(t.tas,15.))*std::pow(t.density/p.density0,.7);
        u.throttle=std::clamp((drag+p.mass*p.gravity*std::sin(glm::radians(gamma)))/maxThrust+.05*(speed-t.tas),0.,1.);
        u.yaw=std::clamp(t.betaDeg*.04+targetBank*.006,-.5,.5);
        if(final&&s.position.y<6){phase_="Flare";targetPitch=4;u.throttle=0;}
    }
    u.pitch=std::clamp((p.pitchStability*glm::radians(t.alphaDeg)-p.pitchBias)/p.elevatorPower+.055*(targetPitch-t.pitchDeg)-.045*t.bodyRatesDeg.x,-1.,1.);
    u.roll=std::clamp(.065*(targetBank-t.bankDeg)-.045*t.bodyRatesDeg.y,-1.,1.);
    g.steering=u.yaw;return out;
}
PilotCommand CircuitPilot::transport(const FlightSimulation& sim){
    PilotCommand out;auto& u=out.flight;auto& g=out.ground;
    const auto& s=sim.state();const auto& p=sim.parameters();const auto t=sim.telemetry(u);const auto& report=sim.ground();
    u.engineOn=true;g.gearDown=true;
    double pitch=0,bank=0;
    if(report.crashed){phase_="Crashed";u.throttle=0;u.engineOn=false;g.brake=1;return out;}
    if(taxi_==-2)taxi_=s.position.x>120&&s.position.x<200&&s.position.z<60?0:-1;
    if(taxi_>=0){
        const glm::dvec2 points[]={{90,22},{86,110},{86,1000},{86,1280},{0,1280},{0,1100}};
        const auto delta=points[std::min(taxi_,5)]-glm::dvec2(s.position.x,s.position.z);
        if(glm::length(delta)<28&&taxi_<5)++taxi_;
        const auto goal=points[std::min(taxi_,5)]-glm::dvec2(s.position.x,s.position.z);
        const double heading=glm::degrees(std::atan2(goal.x,-goal.y));
        u.yaw=std::clamp(wrap(heading-t.headingDeg)*.035-t.bodyRatesDeg.z*.08,-1.,1.);
        g.steering=u.yaw;g.flapDetent=1;
        const double speed=taxi_==5&&glm::length(goal)<45?0:5.;
        u.throttle=std::clamp(.045+.035*(speed-t.groundSpeed),0.,.22);
        if(t.groundSpeed>speed+.3)g.brake=.5;
        phase_="Taxi: hangar to runway";
        if(taxi_==5&&t.groundSpeed<.25){taxi_=-1;leg_=0;}
        return out;
    }
    if(report.landings>0){
        phase_="Destination rollout";u.throttle=0;g.brake=1;g.flapDetent=2;
        u.yaw=std::clamp(wrap(-t.headingDeg)*.05-(s.position.x-10000)*.025,-.5,.5);
        if(t.groundSpeed<.15){done_=true;phase_="Destination parked";u.engineOn=false;g.parkingBrake=true;}
    }else if(leg_==0){
        phase_="Jet takeoff";u.throttle=1;g.flapDetent=1;
        pitch=t.tas<70?0:6;
        u.yaw=std::clamp(wrap(-t.headingDeg)*.04-s.position.x*.02,-.4,.4);
        if(!report.onGround&&s.position.y>25)leg_=1;
    }else{
        const glm::dvec2 points[]={{0,-2500},{5500,2000},{10000,3000},{10000,-2500},{10000,-6100}};
        const int index=std::min(leg_-1,4);
        auto delta=points[index]-glm::dvec2(s.position.x,s.position.z);
        if(index<4&&glm::length(delta)<(index==0?650.:(index==3?1400.:2500.)))++leg_;
        const bool final=leg_>=5;
        const double desired=final?glm::degrees(std::atan2((10000-s.position.x)*.75,1000.)):glm::degrees(std::atan2(delta.x,-delta.y));
        bank=std::clamp(wrap(desired-t.headingDeg)*.8,final?-15.:-28.,final?15.:28.);
        const double height=final?98.034+std::max(0.,s.position.z+6100)*.055:leg_>=4?410.:650.;
        double gamma=std::clamp((height-s.position.y)*.035+(final?-3.15:0),-6.,7.);
        const double speed=final?72.:leg_>=4?85.:105.;
        g.gearDown=leg_>=4||s.position.y<80;g.flapDetent=final?2:leg_>=4?1:(s.position.y<120?1:0);
        const double cl=2*p.mass*p.gravity/std::max(100.,t.density*t.tas*t.tas*p.area*std::cos(glm::radians(bank)));
        const double alpha=glm::degrees((cl-p.cl0-p.flapLift*sim.systems().flaps)/p.clAlpha);
        pitch=std::clamp(alpha+gamma,-6.,17.);
        const double k=1/(glm::pi<double>()*p.efficiency*(p.span*p.span/p.area));
        const double cd=p.cd0+k*cl*cl+p.flapDrag*sim.systems().flaps+p.gearDrag*sim.systems().gear;
        const double drag=.5*t.density*t.tas*t.tas*p.area*cd;
        const double maxThrust=p.jetThrust*std::pow(t.density/p.density0,.7)*std::max(.55,1-t.tas*.001);
        u.throttle=std::clamp((drag+p.mass*p.gravity*std::sin(glm::radians(gamma)))/maxThrust+.025*(speed-t.tas),0.,1.);
        u.yaw=std::clamp(t.betaDeg*.03+bank*.002,-.4,.4);
        phase_=final?"Highland final approach":"Mainland route "+std::to_string(leg_);
        const double agl=s.position.y-sim.world().sample(s.position.x,s.position.z).height;
        if(final&&agl<16){
            phase_="Jet flare";u.throttle=0;
            const double sink=-std::clamp((agl-3.02)*.15,.9,2.);
            const double acceleration=std::clamp((sink-s.velocity.y)*.7,-1.5,2.5);
            const double desiredCL=2*p.mass*(p.gravity+acceleration)/std::max(100.,t.density*t.tas*t.tas*p.area);
            pitch=std::clamp(glm::degrees((desiredCL-p.cl0-p.flapLift*sim.systems().flaps)/p.clAlpha)+glm::degrees(std::atan2(s.velocity.y,std::max(t.tas,1.))),-1.,8.5);
        }
    }
    u.pitch=std::clamp((p.pitchStability*glm::radians(t.alphaDeg)-p.pitchBias)/p.elevatorPower+.10*(pitch-t.pitchDeg)-.08*t.bodyRatesDeg.x,-1.,1.);
    u.roll=std::clamp(.12*(bank-t.bankDeg)-.15*t.bodyRatesDeg.y,-1.,1.);
    g.steering=u.yaw;return out;
}
}

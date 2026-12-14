#include "game/Player.hpp"
#include "game/Checkpoints.hpp"
#include "flight/CircuitPilot.hpp"
#include <iostream>
#include <stdexcept>
#include <cmath>
namespace {
void check(bool value,const char* message) {if(!value)throw std::runtime_error(message);}
}
int main() {
    try {
        av::CheckpointCourse course({
            {{0,100,-100},{0,0,-1},80,60},
            {{0,100,-200},{0,0,-1},80,60},
            {{0,100,-300},{0,0,-1},80,60}});
        check(course.advance({0,100,0},{0,100,-450})==3&&course.complete(),"Fast sweep skipped ordered gates");
        check(course.advance({0,100,0},{0,100,-450})==0,"Completed gates counted twice");
        course.reset();
        check(course.advance({0,100,-450},{0,100,0})==0,"Reverse traversal counted");
        check(course.advance({50,100,0},{50,100,-450})==0,"Aperture miss counted");
        check(course.advance({0,100,-350},{0,100,-150})==0,"Future gate counted out of order");
        course.reset();
        check(course.advance({0,100,-100},{0,100,-150})==0,"Spawn on plane counted as a crossing");
        course.advance({0,100,-150},{0,100,0});
        check(course.advance({0,100,0},{0,100,-100})==0,"Ending exactly on gate plane counted early");
        check(course.advance({0,100,-100},{0,100,-101})==1,"Armed endpoint crossing missed");

        av::Terrain terrain(128);
        av::FlightSimulation sim({},&terrain);
        sim.spawn("hangar");
        av::GroundControls ground;
        ground.parkingBrake=true;
        auto input=sim.initialInputs();
        check(!input.engineOn&&input.throttle==0&&sim.state().position.x==48,"Hangar spawn wrong");
        for(int tick=0;tick<240;++tick)sim.step(1./120.,input,ground);
        check(!sim.ground().crashed&&sim.ground().onGround,"Aircraft collides inside open hangar");
        check(!sim.world().obstacle({33,2,22},{48,2,22},.3),"Open doorway is a solid collision box");
        check(sim.world().obstacle({48,2,22},{60,2,22},.3),"Back wall lacks collision");
        check(sim.world().obstacle({48,2,22},{48,2,40},.3),"Side wall lacks collision");
        av::Transform pose;
        pose.position=glm::vec3(sim.state().position);pose.rotation=glm::quat(sim.state().orientation);
        av::Player player;
        player.reset();
        auto parked=av::parkedState(sim,true,false,0);
        check(!player.interact(pose,parked,sim.world()),"Boarding worked from outside interaction range");
        // Walk until the measured door is within reach; gait speed is 1.55 m/s.
        for(int tick=0;tick<1400&&player.feet().x<46.2f;++tick)player.walk(1./120.,{0,1},false,sim.world(),pose);
        check(player.interact(pose,parked,sim.world())&&!player.onFoot(),"Walking route or boarding failed");
        auto unsafe=parked;unsafe.groundSpeed=1;
        check(!player.interact(pose,unsafe,sim.world())&&!player.onFoot(),"Exit while moving succeeded");
        unsafe=parked;unsafe.engineOn=true;
        check(!player.interact(pose,unsafe,sim.world()),"Exit with engine running succeeded");
        unsafe=parked;unsafe.parkingBrake=false;
        check(!player.interact(pose,unsafe,sim.world()),"Exit without parking brake succeeded");
        unsafe=parked;unsafe.onGround=false;
        check(!player.interact(pose,unsafe,sim.world()),"Airborne exit succeeded");
        check(player.interact(pose,parked,sim.world())&&player.onFoot(),"Safe parked exit failed");
        check(player.interact(pose,parked,sim.world()),"Reboarding failed");

        // Test-only controller uses the same throttle, rudder and brake inputs.
        const glm::dvec2 route[]={{34,22},{23,36},{23,82},{23,150},{23,205},{23,236},{18,250},{3,250},{0,225}};
        std::size_t next=0;
        ground.parkingBrake=false;input.engineOn=true;
        while(next<std::size(route)&&sim.state().seconds<220&&!sim.ground().crashed) {
            const auto delta=route[next]-glm::dvec2(sim.state().position.x,sim.state().position.z);
            if(glm::length(delta)<3){++next;continue;}
            const auto telemetry=sim.telemetry(input);
            const double desired=glm::degrees(std::atan2(delta.x,-delta.y));
            const double error=std::remainder(desired-telemetry.headingDeg,360.);
            input.yaw=std::clamp(error*.065,-1.,1.);ground.steering=input.yaw;
            input.throttle=std::clamp(.12+.10*(3.2-telemetry.groundSpeed),0.,.35);
            ground.brake=telemetry.groundSpeed>4.2?.4:0;
            sim.step(1./120.,input,ground);
        }
        check(next==std::size(route)&&!sim.ground().crashed&&sim.ground().onRunway,"Hangar-to-runway taxi failed");
        input.throttle=0;ground.brake=1;
        for(int tick=0;tick<360;++tick)sim.step(1./120.,input,ground);
        check(sim.telemetry(input).groundSpeed<.15,"Taxi rollout failed to stop");
        std::cout<<"Taxi end: x="<<sim.state().position.x<<" z="<<sim.state().position.z
                 <<" hdg="<<sim.telemetry(input).headingDeg<<" t="<<sim.state().seconds<<"\n";
        av::CircuitPilot pilot;
        while(!pilot.done()&&!sim.ground().crashed&&sim.state().seconds<650) {
            const auto command=pilot.update(sim);
            input=command.flight;ground=command.ground;
            sim.step(1./120.,input,ground);
        }
        if(!pilot.done()||sim.ground().crashed||sim.ground().takeoffs!=1||sim.ground().landings!=1)
            throw std::runtime_error("Taxi-to-flight-to-landing loop failed: "+sim.ground().reason+
                " x="+std::to_string(sim.state().position.x)+" z="+std::to_string(sim.state().position.z)+
                " hdg="+std::to_string(sim.telemetry(input).headingDeg)+" t="+std::to_string(sim.state().seconds)+
                " takeoffs="+std::to_string(sim.ground().takeoffs)+" landings="+std::to_string(sim.ground().landings));
        input.throttle=0;input.engineOn=false;ground.parkingBrake=true;ground.brake=1;
        for(int tick=0;tick<240;++tick)sim.step(1./120.,input,ground);
        pose.position=glm::vec3(sim.state().position);pose.rotation=glm::quat(sim.state().orientation);
        check(player.interact(pose,av::parkedState(sim,true,false,0),sim.world())&&player.onFoot(),
              "Post-landing parked exit failed");
        std::cout<<"PASS: swept ordered gates, walking/boarding, parked exit guards, open hangar, taxi, takeoff, landing and exit\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}

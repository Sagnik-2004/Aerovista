#include "flight/FlightSimulation.hpp"
#include "core/Controls.hpp"
#include <iostream>
#include <cmath>
#include <stdexcept>
namespace {
void check(bool b,const char* message){if(!b)throw std::runtime_error(message);}
void run(av::FlightSimulation& sim,av::FlightInputs u,av::GroundControls g,double seconds){for(int i=0;i<int(seconds*120);++i)sim.step(1./120.,u,g);}
}
int main(){try{
 av::Terrain terrain(128);av::FlightSimulation sim({},&terrain);av::GroundControls g;g.parkingBrake=true;auto u=sim.initialInputs();
 check(sim.spawnInputs().gear==1&&sim.spawnInputs().throttle==0,"Runway initial inputs wrong");
 const auto start=sim.state();run(sim,u,g,60);check(!sim.ground().crashed&&sim.ground().onGround&&sim.ground().contacts==3,"Idle contact unstable");
 check(glm::length(sim.state().position-start.position)<.02&&glm::length(sim.state().velocity)<.05,"Parked drift or bounce");
 u.throttle=1;run(sim,u,g,5);check(glm::length(sim.state().position-start.position)<.05,"Parking brake fails to hold thrust");
 g.gearDown=false;run(sim,u,g,1);check(sim.systems().gear>.99&&sim.systems().gearInhibited,"Ground gear interlock failed");
 sim.spawn("runway");g={};u=sim.initialInputs();u.throttle=.25;run(sim,u,g,8);check(sim.telemetry(u).groundSpeed>3&&!sim.ground().crashed,"Taxi throttle fails");
 u.throttle=0;g.brake=1;run(sim,u,g,6);check(sim.telemetry(u).groundSpeed<.1&&!sim.ground().crashed,"Wheel brakes fail to stop");
 sim.spawn("runway");g={};u=sim.initialInputs();auto s=sim.state();s.velocity={0,0,-5};sim.setState(s);g.steering=.6;u.yaw=.6;run(sim,u,g,3);
 check(sim.state().velocity.x>.3&&sim.telemetry(u).headingDeg>2&&sim.telemetry(u).headingDeg<90,"Right steering sign/authority");
 sim.spawn("runway");g={};u=sim.initialInputs();s=sim.state();s.position={0,2,0};s.velocity={0,-9,0};sim.setState(s);run(sim,u,g,1);check(sim.ground().crashed,"Hard landing not detected");
 const auto frozen=sim.state();run(sim,u,g,1);check(sim.state().seconds==frozen.seconds,"Crash state advances");
 sim.spawn("runway");check(!sim.ground().crashed&&sim.state().seconds==0&&sim.systems().gear==1,"Crash reset fails");
 sim.spawn("cruise");g.gearDown=false;u=sim.initialInputs();s=sim.state();s.position={0,.7,0};s.velocity={0,-2,0};s.orientation={1,0,0,0};sim.setState(s);run(sim,u,g,1);check(sim.ground().crashed,"Gear-up belly strike not detected");
 sim.spawn("runway");g={};u=sim.initialInputs();s=sim.state();s.position={1800,-6.8,0};s.velocity={0,-2,0};sim.setState(s);run(sim,u,g,.5);check(sim.ground().crashed,"Water impact not detected");
 check(sim.world().obstacle({30,3,22},{70,3,22}),"Swept hangar collision missed");check(!sim.world().obstacle({30,15,22},{70,15,22}),"Hangar false positive");
 for(int cells:{128,256}){av::Terrain t(cells);av::SurfaceWorld world(&t);auto a=world.sample(0,0),b=world.sample(30,40),c=world.sample(900,100);check(std::abs(a.height-.01)<1e-8&&a.kind==av::SurfaceKind::Runway,"Runway top query");check(std::abs(b.height-.015)<1e-8&&b.kind==av::SurfaceKind::Apron,"Apron top query");check(std::abs(c.height-t.sample(900,100).height)<1e-5,"Terrain query mismatch");}
 av::Controls controls;check(controls.label("throttle_down")=="S"&&controls.label("brakes")=="H","Throttle down/brake bindings");
 std::cout<<"PASS: parked contact, brake hold/stop, taxi, steering, gear interlock, hard/gear-up/water impact, crash freeze/reset, swept obstacles, exact surfaces and S throttle-down\n";
 return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}

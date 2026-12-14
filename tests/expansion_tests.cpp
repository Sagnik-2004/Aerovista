#include "flight/CircuitPilot.hpp"
#include "game/Journey.hpp"
#include "game/Player.hpp"
#include "game/BoardingStairs.hpp"
#include "assets/ModelAsset.hpp"
#include <iostream>
#include <fstream>
#include <stdexcept>
#include <algorithm>
int main(int argc,char** argv){try{
    bool taxi=false;int cells=512;
    for(int i=1;i<argc;++i){if(std::string(argv[i])=="--taxi")taxi=true;else if(std::string(argv[i])=="--cells"&&i+1<argc)cells=std::stoi(argv[++i]);else throw std::runtime_error("Unknown check option");}
    av::Terrain terrain(cells,32768,47);av::SurfaceWorld world(&terrain);
    for(const auto& airport:av::regionAirports())for(double x:{-20.,0.,20.})for(double z:{-1100.,0.,1100.}){
        const auto p=airport.centre+glm::dvec2(x,z);const auto s=world.sample(p.x,p.y);
        if(s.kind!=av::SurfaceKind::Runway||std::abs(s.height-airport.elevation-.015)>.00001)throw std::runtime_error("Airport surface mismatch");
        if(std::abs(terrain.sample(p.x,p.y).height-airport.elevation)>.0001)throw std::runtime_error("Flattened terrain mismatch");
    }
    auto p=av::FlightParameters::load(std::filesystem::path(EXPANSION_ROOT)/"config/b738.ini");av::FlightSimulation sim(p,&terrain);sim.spawn(taxi?"hangar":"runway");
    av::ModelCache models;const auto model=models.load(std::filesystem::path(EXPANSION_ROOT)/"assets/models/b738/exterior.glb");
    const auto span=model->maximum-model->minimum;
    if(span.x<35||span.x>37||span.z<39||span.z>40)throw std::runtime_error("Transport model scale mismatch");
    models.load(std::filesystem::path(EXPANSION_ROOT)/"assets/models/b738/cockpit.glb");
    av::Player player;player.setTransport(true);
    if(taxi){
        player.reset();av::Transform pose;pose.position=glm::vec3(sim.state().position);pose.rotation=glm::quat(sim.state().orientation);
        const auto target=av::boardingStairs(pose,world).bottom();const auto delta=target-player.feet();
        player.look(glm::degrees(std::atan2(delta.x,-delta.z))-90,0);
        for(int i=0;i<1000&&glm::length(player.feet()-target)>1;++i)player.walk(1./120.,{0,1},true,world,pose);
        if(!player.interact(pose,av::parkedState(sim,true,false,0),world))throw std::runtime_error("737 stairs interaction failed");
        for(int i=0;i<1200&&player.onFoot();++i)player.walk(1./120.,{0,0},false,world,pose);
        if(player.onFoot())throw std::runtime_error("737 stairs boarding did not reach the cockpit");
    }
    if(!taxi)player.seat();
    av::CircuitPilot pilot;av::Journey journey;std::string phase;double peak=0;std::ofstream csv("expansion-"+std::to_string(cells)+(taxi?"-taxi.csv":"-runway.csv"));csv<<"seconds,x,y,z,tas,heading,pitch,bank,phase\n";
    for(int tick=0;tick<120*1000&&!pilot.done()&&!sim.ground().crashed;++tick){
        const auto cmd=pilot.update(sim);sim.step(1./120.,cmd.flight,cmd.ground);journey.update(sim,cmd.ground.parkingBrake,cmd.flight.engineOn,cmd.flight.throttle);
        const auto& s=sim.state();const auto t=sim.telemetry(cmd.flight);peak=std::max(peak,s.position.y);
        if(pilot.phase()!=phase){phase=pilot.phase();std::cout<<s.seconds<<"s "<<phase<<" x="<<s.position.x<<" y="<<s.position.y<<" z="<<s.position.z<<" speed="<<t.tas<<"\n";}
        if(tick%120==0)csv<<s.seconds<<','<<s.position.x<<','<<s.position.y<<','<<s.position.z<<','<<t.tas<<','<<t.headingDeg<<','<<t.pitchDeg<<','<<t.bankDeg<<','<<phase<<'\n';
    }
    av::Transform parkedPose;parkedPose.position=glm::vec3(sim.state().position);parkedPose.rotation=glm::quat(sim.state().orientation);
    if(pilot.done()&&!player.interact(parkedPose,av::parkedState(sim,true,false,0),world))throw std::runtime_error("Destination safe exit failed");
    const auto& g=sim.ground();const auto s=sim.state();
    const bool success=pilot.done()&&!g.crashed&&g.onGround&&g.onRunway&&g.takeoffs==1&&g.landings==1&&journey.complete()&&std::abs(s.position.x-10000)<20&&peak>300;
    std::cout<<(success?"PASS":"FAIL")<<" expanded journey; taxi="<<taxi<<" t="<<s.seconds<<" x="<<s.position.x<<" y="<<s.position.y<<" z="<<s.position.z<<" takeoffs="<<g.takeoffs<<" landings="<<g.landings<<" sink="<<g.lastTouchdownSpeed<<" reason="<<g.reason<<'\n';
    return success?0:1;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

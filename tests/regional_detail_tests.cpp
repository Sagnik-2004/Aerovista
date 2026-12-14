#include "game/Fleet.hpp"
#include "game/CameraRig.hpp"
#include "game/Player.hpp"
#include "game/Journey.hpp"
#include "world/Forest.hpp"
#include "world/Lighting.hpp"
#include "world/SceneryLayout.hpp"
#include "effects/Crash.hpp"
#include <iostream>
#include <algorithm>
#include <set>
#include <stdexcept>
namespace {void check(bool x,const char* m){if(!x)throw std::runtime_error(m);}}
int main(){try{
    av::Terrain terrain(256,32768);av::SurfaceWorld world(&terrain);
    std::set<int> species;av::Forest forest(terrain);for(const auto& patch:forest.patches())for(int i=0;i<6;++i)if(!patch.trees[i].empty())species.insert(i);
    check(forest.count()>10000&&species.size()==6,"Forest distribution or landscape species missing");
    check(av::treeSpecies(54000,22500,220)==av::TreeSpecies::Acacia&&av::treeSpecies(-58000,-45000,700)==av::TreeSpecies::SnowPine,"Arid/alpine vegetation wrong");
    const auto buildings=av::worldBuildings(terrain);check(buildings.size()>5000,"Settlements remain too sparse");
    int towers=0,roofs=0;for(const auto& b:buildings){towers+=b.half.y>70;roofs+=b.roof;}check(towers>20&&roofs>100,"Cities and villages have no distinct houses or skyline");
    check(av::worldLights(terrain).size()>300,"Street/apron lights missing");
    for(int a=0;a<6;++a){check(av::fleetHangars(av::regionAirports()[a]).size()>=21,"Fleet hangars missing");for(int f=0;f<6;++f){const auto pose=av::fleetPose(f,a);const auto surface=world.sample(pose.position.x,pose.position.z);check(surface.kind==av::SurfaceKind::Apron,"Aircraft stand is not paved");check(!world.obstacle(pose.position,pose.position,.5),"Fleet aircraft intersects hangar wall");}}
    check(av::aircraftFleet()[2].engines==4&&av::aircraftFleet()[4].jet,"Four-engine/fighter fleet profiles missing");
    const auto root=std::filesystem::path(DETAIL_ROOT);auto p=av::fleetParameters(2,root);check(p.mass>200000&&p.bodyScale.x>1.5&&p.jetThrust>900000,"Widebody dynamics not distinct");
    for(int f=0;f<6;++f){av::FlightSimulation sim(av::fleetParameters(f,root),&terrain);sim.spawnAtAirport("hangar",0);const auto pose=av::fleetPose(f,0);auto state=sim.state();state.position=pose.position;state.orientation=pose.rotation;sim.setState(state);auto input=sim.initialInputs();input.engineOn=false;input.throttle=0;av::GroundControls controls;controls.parkingBrake=true;
        for(int i=0;i<240;++i)sim.step(1./120.,input,controls);check(!sim.ground().crashed&&sim.ground().onGround,"Selected fleet airframe cannot stand safely on its own landing gear");
        sim.spawnAtAirport("runway",0);controls={};controls.flapDetent=1;input=sim.initialInputs();input.engineOn=true;input.throttle=1;
        for(int tick=0;tick<120*90&&sim.state().position.y<65&&!sim.ground().crashed;++tick){const auto telemetry=sim.telemetry(input);const auto& params=sim.parameters();const double pitch=telemetry.tas>(params.transport()?68:25)?6:0;input.pitch=std::clamp((params.pitchStability*glm::radians(telemetry.alphaDeg)-params.pitchBias)/params.elevatorPower+.10*(pitch-telemetry.pitchDeg)-.08*telemetry.bodyRatesDeg.x,-1.,1.);sim.step(1./120.,input,controls);}
        if(sim.ground().crashed||sim.state().position.y<65)throw std::runtime_error(std::string("Fleet takeoff failed: ")+av::aircraftFleet()[f].id+" "+sim.ground().reason);
    }
    check((av::fleetModelTransform(1)*glm::vec4(0,0,-1,0)).z<0,"Boeing 757 source nose does not face the flight direction");
    av::CameraRig camera;camera.setMode(av::CameraMode::WindowSeat);camera.setAirframe(true,{1,1,1});const auto plane=av::fleetPose(0,0);camera.update(.016f,plane,plane,true);check(glm::length(camera.eye()-plane.position)<10&&glm::length(camera.target()-camera.eye())>.9,"Wing window viewpoint invalid");
    av::Journey route;route.setDestination(3);check(route.distance({40500,16,12200})<.01,"Destination selection does not change navigation");
    av::ObstacleHit wall;check(world.trace({160,12,105},{160,12,40},.12,wall)&&glm::length(wall.normal)>.9,"Wall impact lacks a swept contact and normal");
    av::GroundReport impact;impact.impactPoint=wall.point;impact.impactNormal=wall.normal;impact.impactStructure=true;impact.structureCentre=wall.centre;impact.structureHalf=wall.half;
    av::CrashSequence crash;crash.begin(plane,{0,-1,-78},impact,true);const auto pinned=crash.parts()[0].position;const auto originalDebris=crash.structure();
    for(int i=0;i<100;++i)crash.step(1.f/120,world,{0,0,0});check(glm::length(crash.parts()[0].position-pinned)<.01&&crash.building(),"Aircraft does not lodge during structural impact");
    for(int i=0;i<360;++i)crash.step(1.f/120,world,{0,0,0});float fallen=0;for(std::size_t i=0;i<originalDebris.size();++i)fallen=std::max(fallen,originalDebris[i].position.y-crash.structure()[i].position.y);check(fallen>2&&crash.damageRadius()>0,"Structural debris does not fall under gravity");
    world.clearDamage();impact.impactStructure=false;impact.impactWater=true;impact.impactPoint={18000,-8,20000};av::Transform waterPlane;waterPlane.position={18000,-4,20000};crash.reset();crash.begin(waterPlane,{0,-25,-78},impact,true);std::vector<av::SmokeSprite> effects;
    crash.step(.05f,world,{0,0,0});crash.sprites(effects);check(std::none_of(effects.begin(),effects.end(),[](const auto& p){return p.emissive>0;}),"Water impact immediately ignites");
    check(std::any_of(effects.begin(),effects.end(),[](const auto& p){return p.kind==5||p.kind==6;}),"Water spray/waves missing");
    for(int i=0;i<480;++i)crash.step(1.f/120,world,{0,0,0});effects.clear();crash.sprites(effects);check(std::any_of(effects.begin(),effects.end(),[](const auto& p){return p.emissive>0;}),"Severe water impact has no delayed fuel ignition");check(crash.parts()[0].position.y<waterPlane.position.y&&effects.size()<256,"Sinking or bounded water effects failed");
    av::CrashSequence gentle;const auto widebody=av::fleetPose(2,0);gentle.begin(widebody,{0,-1,-4},impact,true);gentle.step(1.f/120,world,{0,0,0});
    check(!gentle.fragmented()&&glm::length(gentle.parts()[3].position-(gentle.parts()[0].position+gentle.parts()[0].rotation*(av::CrashSequence::centre(3,true)*widebody.scale)))<.001f,"Gentle widebody impact loses the intact scaled airframe");
    std::cout<<"PASS: six biome tree species, populated settlements, lights, five aircraft at six airports, wing view, selectable route, lodged structural impacts, falling debris and distinct water aftermath\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}

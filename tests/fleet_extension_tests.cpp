#include "game/Fleet.hpp"
#include "game/Player.hpp"
#include "assets/AircraftRig.hpp"
#include "effects/Crash.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
namespace {void check(bool v,const std::string& m){if(!v)throw std::runtime_error(m);}int node(const av::ModelAsset& a,const std::string& name){for(std::size_t i=0;i<a.nodes.size();++i)if(a.nodes[i].name==name)return int(i);throw std::runtime_error("Missing component: "+name);}bool same(const glm::mat4& a,const glm::mat4& b){for(int i=0;i<4;++i)if(glm::length(a[i]-b[i])>.0001f)return false;return true;}}
int main(){try{
 const std::filesystem::path root=EXTENSION_ROOT;av::ModelCache cache;av::Terrain terrain(256,32768);av::SurfaceWorld world(&terrain);
 check(av::aircraftFleet().size()==6&&av::fleetIndex("c182")==3&&av::fleetIndex("mig29")==4&&av::fleetIndex("beluga")==5,"Fleet replacements/selection missing");
 for(int f:{3,4,5}){const auto asset=cache.load(root/av::aircraftFleet()[f].exterior);const auto bind=av::modelWorldMatrices(*asset);av::AircraftRigState state;state.gear=1;state.jet=f!=3;
  const auto retracted=av::modelWorldMatrices(*asset,0,-1,av::aircraftRigDeltas(*asset,state));check(same(bind[node(*asset,"airframe")],retracted[node(*asset,"airframe")]),"Gear retract moves the body");
  if(f==3){check(av::fleetParameters(f,root).fixedGear,"Skylane fixed gear not enforced");for(std::size_t n=0;n<asset->nodes.size();++n)check(same(bind[n],retracted[n]),"Fixed gear moves when G is requested");}
  else for(const char* name:{"gear.left","gear.right","gear.nose"})check(!same(bind[node(*asset,name)],retracted[node(*asset,name)]),"A gear assembly does not retract");
  state={};state.fan=.6f;state.flaps=.4f;state.aileron=.3f;state.elevator=.2f;state.rudder=.25f;
  const auto animated=av::modelWorldMatrices(*asset,0,-1,av::aircraftRigDeltas(*asset,state));
  for(const char* name:{"flap.left","flap.right","aileron.left","aileron.right","elevator.left","elevator.right"})check(!same(bind[node(*asset,name)],animated[node(*asset,name)]),"Control surface is not animated");
  if(f==3)check(!same(bind[node(*asset,"propeller")],animated[node(*asset,"propeller")]),"C182 propeller static");
  if(f==5)for(const char* name:{"fan.left","fan.right"})check(!same(bind[node(*asset,name)],animated[node(*asset,name)]),"Cargo engine fan static");
  if(f==4){node(*asset,"rudder.left");node(*asset,"rudder.right");check(std::any_of(asset->materials.begin(),asset->materials.end(),[](const auto& m){return m.name=="AeroVista.FighterHUD"&&m.alpha==av::ModelAlpha::Blend;}),"Fighter HUD is opaque");}
  if(f==3)check(std::any_of(asset->materials.begin(),asset->materials.end(),[](const auto& m){return m.name=="AeroVista.PFD";}),"C182 live screen missing");
  for(int airport=0;airport<6;++airport){const auto pose=av::fleetPose(f,airport);av::FlightSimulation sim(av::fleetParameters(f,root),&terrain);sim.spawnAtAirport("hangar",airport);auto s=sim.state();s.position=pose.position;s.orientation=pose.rotation;sim.setState(s);auto input=sim.initialInputs();input.engineOn=false;input.throttle=0;av::GroundControls controls;controls.parkingBrake=true;
   for(int tick=0;tick<480;++tick)sim.step(1./120,input,controls);check(!sim.ground().crashed&&sim.ground().onGround&&!sim.ground().tailContact,std::string(av::aircraftFleet()[f].name)+" cannot stand on its gear at "+av::regionAirports()[airport].code);
   check(pose.position.y+asset->minimum.y>=av::regionAirports()[airport].elevation-.05f,"Imported airframe penetrates the apron");
   if(f==5){const auto stairs=av::fleetBoardingStairs(f,pose,world);check(stairs.valid&&std::abs(stairs.height-3.55f)<.02f,"Cargo boarding stairs height wrong");
    av::Player player;player.setTransport(true);player.setExpanded(true);player.setAircraftContext(5,airport);player.place(stairs.bottom());av::ParkedState parked;parked.onGround=parked.parkingBrake=true;parked.engineOn=false;check(player.interact(pose,parked,world),"Cargo stairs boarding failed");for(int tick=0;tick<2000&&player.onFoot();++tick)player.walk(1./120,{0,0},false,world,pose);check(!player.onFoot(),"Cargo stairs fail to reach cabin");}
  }
 }
 // Every gate bridge is anchored at the measured door and stays outside the
 // fuselage/wing volumes while approaching from the port side.
 for(int a=0;a<6;++a)for(int gate=0;gate<av::airportStyle(a).gates;++gate){const auto pose=av::terminalStandPose(a,gate);const int f=av::terminalFleetIndex(a,gate);const auto inverse=glm::inverse(pose.matrix());const auto door=pose.position+pose.rotation*(av::aircraftFleet()[f].door*pose.scale);bool docked=false;
  for(const auto& part:av::terminalBoardingBridge(a,gate)){const auto& b=part.box;docked|=std::abs(b.centre.x-door.x)<.5&&std::abs(b.centre.z-door.z)<2.4;
   // A corridor never crosses the longitudinal centre of the aircraft.
   for(int i=0;i<=8;++i){const auto p=glm::vec3(b.centre+glm::dvec3((i/8.-.5)*b.half.x*2,0,0));const auto local=glm::vec3(inverse*glm::vec4(p,1));check(!(std::abs(local.x)<1.4f&&std::abs(local.z)<14.f),"Jet bridge passes through fuselage");}
  }check(docked,"Jet bridge misses forward door");
 }
 const auto fighter=av::fleetParameters(4,root),airliner=av::fleetParameters(0,root);av::FlightDynamics fast(fighter),slow(airliner);av::FlightState cruise;cruise.position={0,15000,0};cruise.velocity={0,0,-350};cruise.engineSpool=1;cruise.orientation=glm::angleAxis(.08,glm::dvec3(1,0,0));av::FlightInputs full;full.throttle=1;full.engineOn=true;full.gear=0;
 const auto ff=fast.forces(cruise,full),sf=slow.forces(cruise,full);check(glm::length(ff.thrust)>glm::length(ff.drag)&&glm::length(ff.lift)>fighter.mass*fighter.gravity,"Fighter lacks high-altitude performance");check(glm::length(sf.thrust)<glm::length(sf.drag),"Airliner unexpectedly matches fighter high-altitude speed");
 av::SmokeEmitter emitter;emitter.fighter=emitter.customExhaust=emitter.engineOn=true;emitter.exhaust=av::fleetExhausts(4);emitter.pose=av::fleetPose(4,0);std::vector<av::SmokeSprite> sprites;
 for(float throttle:{0.f,.25f,.5f,.75f,1.f}){emitter.throttle=throttle;sprites.clear();av::appendFighterExhaust(emitter,2,sprites);check(sprites.size()==6,"Fighter nozzle effect budget/count wrong");check(std::all_of(sprites.begin(),sprites.end(),[](const auto& p){return (p.kind==11||p.kind==10)&&p.opacity>=0&&p.opacity<=1&&p.radius>0;}),"Invalid nozzle effect");}
 check(av::fighterExhaustColour(0).r>.8f&&av::fighterExhaustColour(.5f).g>.6f&&av::fighterExhaustColour(.75f).b>.9f&&av::fighterExhaustColour(1).r>.4f,"Throttle colour gradient missing");emitter.engineOn=false;sprites.clear();av::appendFighterExhaust(emitter,2,sprites);check(sprites.empty(),"Stopped fighter still has flames");
 av::GroundReport report;report.impactPoint={5000,70,5000};report.impactNormal={0,1,0};auto pose=av::fleetPose(2,0);pose.position={5000,70,5000};av::CrashSequence crash;crash.begin(pose,{0,-45,-80},report,true);for(int tick=0;tick<360;++tick)crash.step(1.f/120,world,{1,0,0});sprites.clear();crash.sprites(sprites);int secondary=0;float largest=0,smallest=1e9;
 for(const auto& p:sprites)if(p.kind==8&&p.seed>=500&&p.seed<510){++secondary;largest=std::max(largest,p.radius);smallest=std::min(smallest,p.radius);}check(secondary>=5&&largest>smallest&&sprites.size()<256,"Size-scaled component mushroom explosions missing or unbounded");
 std::cout<<"PASS: six aircraft, native cockpits, fixed/retractable gear, control rigs, 18 new-aircraft stands, cargo boarding, separated jet bridges, fighter altitude/exhaust colours and scaled fragment explosions\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}

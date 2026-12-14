#include "assets/AircraftRig.hpp"
#include "game/Fleet.hpp"
#include "game/Player.hpp"
#include "game/CameraRig.hpp"
#include "world/Lighting.hpp"
#include "effects/Crash.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>
namespace {
void check(bool v,const std::string& m){if(!v)throw std::runtime_error(m);}
bool same(const glm::mat4& a,const glm::mat4& b){for(int i=0;i<4;++i)if(glm::length(a[i]-b[i])>1e-5f)return false;return true;}
}
int main(){try{
 const std::filesystem::path root=BOARDING_ROOT;av::Terrain terrain(256,32768);av::SurfaceWorld world(&terrain);av::ModelCache cache;
 for(int f:{1,2}){const auto asset=cache.load(root/av::aircraftFleet()[f].exterior);const auto bind=av::modelWorldMatrices(*asset);av::AircraftRigState state;state.gear=1;
  const auto retract=av::modelWorldMatrices(*asset,0,-1,av::aircraftRigDeltas(*asset,state));int movingGear=0;
  for(std::size_t i=0;i<asset->nodes.size();++i){const auto& node=asset->nodes[i];bool gear=false;for(int j=int(i);j>=0;j=asset->nodes[j].parent)gear|=asset->nodes[j].name.rfind("gear.",0)==0;
   if(!gear)check(same(bind[i],retract[i]),"Gear retract moves fuselage or engine: "+node.name);else movingGear+=!same(bind[i],retract[i]);
  }check(movingGear>=3,"Not all gear assemblies retract");
  state={};state.fan=.85f;state.aileron=.3f;state.elevator=.25f;state.rudder=.35f;state.flaps=.5f;
  const auto posed=av::modelWorldMatrices(*asset,0,-1,av::aircraftRigDeltas(*asset,state));int fans=0,controls=0;
  for(std::size_t i=0;i<asset->nodes.size();++i){const auto& n=asset->nodes[i];const bool fan=n.name.rfind("fan.",0)==0,control=n.name.rfind("flap.",0)==0||n.name.rfind("aileron.",0)==0||n.name.rfind("elevator.",0)==0||n.name=="rudder";
   if(fan||control){check(!same(bind[i],posed[i]),"Control/fan is static: "+n.name);check(glm::length(bind[i][3]-posed[i][3])<.0001f,"Hinge moves while rotating");fans+=fan;controls+=control;}
   if(n.name=="airframe")check(same(bind[i],posed[i]),"Flight controls move the hull");
  }check(fans==(f==2?4:2)&&controls==7,"Native fan/control rig incomplete");
  const auto physical=glm::scale(glm::mat4(1),av::aircraftFleet()[f].scale)*av::fleetModelTransform(f);check(same(physical,glm::mat4(1)),"Rig rotations are distorted by nonuniform body scale");
  // Independently intersect the closed source door with a horizontal ray at
  // sill height. This catches docking to a guessed 737 door on another asset.
  const auto d=av::aircraftFleet()[f].door*av::aircraftFleet()[f].scale;float nearest=1e6f;
  for(std::size_t n=0;n<asset->nodes.size();++n)for(int pi:asset->nodes[n].primitives){const auto& p=asset->primitives[pi];for(std::size_t k=0;k+2<p.indices.size();k+=3){glm::vec3 v[3];for(int j=0;j<3;++j)v[j]=bind[n]*glm::vec4(p.vertices[p.indices[k+j]].position,1);
    const glm::vec3 ray(1,0,0),origin(-6,d.y+.02f,d.z);const auto e1=v[1]-v[0],e2=v[2]-v[0],h=glm::cross(ray,e2);const float det=glm::dot(e1,h);if(std::abs(det)<1e-8f)continue;
    const auto s=origin-v[0],q=glm::cross(s,e1);const float u=glm::dot(s,h)/det,w=glm::dot(ray,q)/det,t=glm::dot(e2,q)/det;
    if(u>=0&&w>=0&&u+w<=1&&t>=0)nearest=std::min(nearest,origin.x+t);
  }}check(std::abs(nearest-d.x)<.08f,"Stair docking point misses actual source fuselage at door sill");
 }
 check(av::fleetIndex("b752")==1&&av::fleetIndex("a320")==1,"Replacement selection aliases failed");
 const auto cockpit=cache.load(root/"assets/models/b757/cockpit.glb");check(cockpit->triangles>400000&&cockpit->images.size()>25,"Provided cockpit was not imported completely");
 for(int airport=0;airport<6;++airport)for(int f:{0,1,2,5}){const std::string label=std::string(av::regionAirports()[airport].code)+" "+av::aircraftFleet()[f].id;
  const auto pose=av::fleetPose(f,airport);const auto stairs=av::fleetBoardingStairs(f,pose,world);check(stairs.valid,label+" stairs unavailable");
  av::CameraRig camera;camera.setAirframe(true,pose.scale,av::aircraftFleet()[f].door);auto facing=stairs.platform()-stairs.bottom();facing.y=0;facing=glm::normalize(facing);camera.thirdPersonView(stairs.platform(),facing,.016f,world,&pose);
  check(glm::length(camera.eye()-(stairs.platform()+glm::vec3(0,1.35f,0)))>2.5f,label+" doorway camera collapses onto pilot");
  check(stairs.height/av::BoardingStairs::stepCount(stairs.height)<=.201f,label+" riser too high");
  const auto first=stairs.firstTread();auto groundFirst=first;groundFirst.y=stairs.bottom().y;check(!stairs.blocksStep(stairs.bottom(),first),label+" bottom tread blocked");
  auto under=stairs.local(stairs.upper());under.x-=1;under.y=0;check(stairs.blocksStep(stairs.point(under),stairs.point(under)),label+" pilot can walk through stair chassis");
  const auto cab=av::BoardingStairs::vehicleBodies(stairs.height)[2];check(stairs.vehicleObstacle(stairs.point({cab.centre.x,0,cab.centre.z})),label+" cab has no capsule collision");
  av::Player pilot;pilot.setTransport(true);pilot.setExpanded(true);pilot.setAircraftContext(f,airport);pilot.reset();pilot.place(stairs.bottom());
  const auto direction=stairs.platform()-stairs.bottom();pilot.look(glm::degrees(std::atan2(direction.x,-direction.z))-90,0);
  for(int tick=0;tick<2400&&glm::length(glm::vec2(pilot.feet().x-stairs.platform().x,pilot.feet().z-stairs.platform().z))>.10f;++tick)pilot.walk(1./120,{0,1},false,world,pose);
  check(glm::length(pilot.feet()-stairs.platform())<.20f,label+" manual ascent fails or goes through stairs");
  pilot.look(180,0);for(int tick=0;tick<2400&&pilot.feet().y>stairs.bottom().y+.07f;++tick)pilot.walk(1./120,{0,1},false,world,pose);
  check(std::abs(pilot.feet().y-stairs.bottom().y)<.12f,label+" manual descent fails");
  pilot.place(stairs.bottom());av::ParkedState parked;parked.onGround=parked.parkingBrake=true;parked.engineOn=false;
  check(pilot.interact(pose,parked,world)&&pilot.boarding(),label+" visible boarding unavailable");int ticks=0;
  while(pilot.onFoot()&&ticks++<2500){pilot.walk(1./120,{0,0},false,world,pose);float y=0;if(stairs.surface(pilot.feet(),y))check(pilot.feet().y>=y-.22f,label+" boarding passes underneath treads");}
  check(!pilot.onFoot()&&ticks>200,label+" boarding does not reach cabin");
  check(pilot.interact(pose,parked,world)&&glm::length(pilot.feet()-stairs.platform())<.03f,label+" exit misses platform");
 }
 for(std::size_t i=0;i<av::regionAirports().size();++i){const auto& a=av::regionAirports()[i];const auto fixtures=av::airportRunwayFixtures(a,i);int edge=0,amber=0;
  for(const auto& l:fixtures){edge+=std::abs(std::abs(l.position.x)-a.halfWidth-1)<.01;amber+=l.colour.r>.9f&&l.colour.g>.5f&&l.colour.g<.75f&&l.colour.b<.2f;}
  check(edge>=int(a.halfLength*4/50)-2&&amber>=12,"Runway edge/amber guidance lights missing");
 }
 // Effects stay alive on elevated debris and are still visible well beyond
 // the previous five-second blast / thirty-second ground-only fire.
 av::Transform plane=av::fleetPose(2,0);plane.position={5000,180,5000};av::GroundReport hit;hit.impactPoint={5000,175,4980};hit.impactNormal={0,0,1};hit.impactStructure=true;hit.structureCentre={5000,100,4970};hit.structureHalf={35,100,10};
 av::CrashSequence crash;crash.begin(plane,{0,-5,-90},hit,true);bool airborneFire=false,longBlast=false;
 for(int tick=0;tick<120*55;++tick){crash.step(1.f/120,world,{2,0,0});if(tick%60)continue;std::vector<av::SmokeSprite> p;crash.sprites(p);check(p.size()<256,"Crash sprite budget exceeded");
  for(const auto& v:p){longBlast|=crash.age()>7&&v.kind==8;airborneFire|=v.kind==3&&v.seed>=20&&v.seed<85&&v.position.y>100;}
 }check(airborneFire&&longBlast&&crash.fireStrength()>.1f,"Extended blasts or burning airborne wreckage missing");
 std::cout<<"PASS: isolated gear, native fans/control hinges, source door intersections, supplied cockpit, manual and automatic stairs at 18 stands, amber runway fixtures and extended burning debris\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}

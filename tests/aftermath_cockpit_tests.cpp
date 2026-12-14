#include "assets/CockpitRig.hpp"
#include "assets/AircraftRig.hpp"
#include "game/Fleet.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
namespace {void check(bool b,const char* s){if(!b)throw std::runtime_error(s);}bool same(const glm::mat4& a,const glm::mat4& b){for(int i=0;i<4;++i)if(glm::length(a[i]-b[i])>1e-5)return false;return true;}}
int main(){try{
 const std::filesystem::path root=AFTERMATH_ROOT;av::ModelCache cache;
 const auto beluga=cache.load(root/av::aircraftFleet()[5].exterior);const auto pose=av::modelWorldMatrices(*beluga);int wheels=0;
 for(std::size_t n=0;n<beluga->nodes.size();++n)if(beluga->nodes[n].name.rfind("wheel.",0)==0){++wheels;glm::vec3 lo(1e9),hi(-1e9);
  for(int p:beluga->nodes[n].primitives)for(const auto& v:beluga->primitives[p].vertices){auto at=glm::vec3(pose[n]*glm::vec4(v.position,1));lo=glm::min(lo,at);hi=glm::max(hi,at);}
  check(std::abs(lo.y+5.2f)<.025f,"Beluga tyres do not share the apron contact plane");check(std::abs((hi.y-lo.y)-(hi.z-lo.z))<.04,"Beluga tyre is tilted off its transverse axle");check(hi.x-lo.x<(hi.y-lo.y)*.7f,"Beluga tyre axis is wrong");
 }
 check(wheels==10,"Beluga tyre count differs from four twin-wheel main axles and twin nose tyres");
 const auto cessna=cache.load(root/av::aircraftFleet()[3].exterior);int equipment=0,yokes=0;
 for(const auto& node:cessna->nodes){equipment+=node.name.rfind("ground.",0)==0;yokes+=node.name.rfind("cockpit.yoke.",0)==0;}
 check(equipment>=2&&yokes==3,"Cessna chocks/RBF equipment or complete yoke not separated");
 for(int f=0;f<6;++f){const auto cockpit=cache.load(root/av::aircraftFleet()[f].cockpit);av::CockpitRigState state;state.roll=.75;state.pitch=.6;state.throttle=.8;state.flapLever=1;state.parkingBrake=true;
  check(av::cockpitRigDeltas(*cockpit,state,false).empty(),"Cabin controls animate outside cockpit camera");const auto deltas=av::cockpitRigDeltas(*cockpit,state,true);const auto bind=av::modelWorldMatrices(*cockpit),moving=av::modelWorldMatrices(*cockpit,0,-1,deltas);
  for(std::size_t n=0;n<cockpit->nodes.size();++n)if(deltas.count(cockpit->nodes[n].name))check(!same(bind[n],moving[n]),"Supported cockpit handle does not animate");
  const auto material=[&](const char* name){for(const auto& m:cockpit->materials)if(m.name==name)return true;return false;};
  check(material(f==4?"AeroVista.FighterHUD":"AeroVista.PFD"),"Fleet cockpit has no live primary flight display");
  if(f==1||f==2||f==5){check(deltas.size()==6,"Shared large-jet interior is missing native handle bindings");check(material("AeroVista.EICAS")&&material("AeroVista.Systems"),"Large jet is missing live engine/system displays");}
 }
 std::cout<<"PASS: ten aligned Beluga tyres; isolated Cessna ground equipment/yoke; six fleet cockpits with live flight displays and camera-gated supported control handles\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}

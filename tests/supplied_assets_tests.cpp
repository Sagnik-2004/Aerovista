#include "assets/ModelAsset.hpp"
#include "game/Fleet.hpp"
#include "effects/Crash.hpp"
#include "world/Lighting.hpp"
#include "world/TimeOfDay.hpp"
#include <iostream>
#include <stdexcept>
#include <algorithm>
namespace {void check(bool x,const char* m){if(!x)throw std::runtime_error(m);}}
int main(){try{
 const std::filesystem::path root=SUPPLIED_ROOT;av::ModelCache cache;const auto& fleet=av::aircraftFleet()[2];auto model=cache.load(root/fleet.exterior);
 check(av::fleetIndex("a380")==2&&av::fleetIndex("b744")==2,"Widebody selection compatibility broken");
 check(model->triangles>40000&&model->triangles<100000&&model->materials.size()>15&&model->images.empty(),"Supplied colour model missing or unexpectedly heavy");
 const auto span=(model->maximum-model->minimum);
 check(std::abs(span.x-79.55f)<.1f&&std::abs(span.z-73.f)<.1f&&std::abs(span.y-24.33f)<.1f,"Supplied aircraft proportions are wrong");
 for(const auto* name:{"gear.left","gear.right","gear.nose"})check(std::any_of(model->nodes.begin(),model->nodes.end(),[&](const auto& n){return n.name==name;}),"Imported landing gear cannot retract");
 av::Terrain terrain(256,32768);av::SurfaceWorld world(&terrain);
 for(int a=0;a<6;++a){const auto t=av::fleetPose(2,a);check(std::abs(t.position.y+model->minimum.y-av::regionAirports()[a].elevation)<.01f,"Supplied model does not rest on its wheels");}
 av::GroundReport report;report.impactStructure=true;report.impactPoint={160,12,51.5};report.impactNormal={0,0,1};report.structureCentre={160,10,51};report.structureHalf={30,10,.4};
 auto plane=av::fleetPose(2,0);plane.position={160,12,77};av::CrashSequence crash;crash.begin(plane,{0,-1,-85},report,true);
 const auto anchor=crash.buildingFlameAnchor(3);std::vector<av::SmokeSprite> sprites;
 bool textured=false,wallFire=false,mushroom=false;
 for(int tick=0;tick<120*42;++tick){crash.step(1.f/120,world,{2,0,0});if(tick%60)continue;sprites.clear();crash.sprites(sprites);
  check(sprites.size()<256,"Crash particle budget exceeded");
  check(glm::length(anchor-crash.buildingFlameAnchor(3))<.001f,"Building fire falls down with the aircraft");
  float stemWidth=0,capWidth=0;int cap=0;
  for(const auto& p:sprites){check(std::isfinite(p.position.x)&&std::isfinite(p.radius)&&p.opacity>=0&&p.opacity<=1,"Invalid crash sprite");textured|=p.kind==7||p.kind==8;wallFire|=p.kind==3&&p.seed>=160&&p.seed<200;
   if(p.kind==9&&p.seed<45)stemWidth=std::max(stemWidth,glm::length(glm::vec2(p.position.x-report.impactPoint.x,p.position.z-report.impactPoint.z)));
   if(p.kind==9&&p.seed>=50&&p.seed<120){++cap;capWidth=std::max(capWidth,glm::length(glm::vec2(p.position.x-report.impactPoint.x,p.position.z-report.impactPoint.z)));}
  }
  mushroom|=crash.age()>3&&cap>=30&&capWidth>stemWidth*2;
  if(crash.age()>3&&crash.age()<4){std::vector<av::SmokeSprite> reduced;crash.sprites(reduced,false);check(reduced.size()<sprites.size()&&std::any_of(reduced.begin(),reduced.end(),[](const auto& p){return p.kind==8;})&&std::any_of(reduced.begin(),reduced.end(),[](const auto& p){return p.kind==9&&p.seed>=50&&p.seed<120;}),"Software effects lose the blast or mushroom cap");}
 }
 check(crash.fireStrength()>.1f,"Sustained debris fire ends too early");
 check(textured&&wallFire&&mushroom,"Textured explosion, anchored wall flames or mushroom cap missing");
 crash.reset();sprites.clear();crash.sprites(sprites);check(sprites.empty()&&crash.fireStrength()==0,"Reset retains fire");
 report.impactStructure=false;report.impactWater=true;report.impactPoint={18000,-8,20000};plane.position={18000,-4,20000};crash.begin(plane,{0,-20,-80},report,true);
 crash.step(.05f,world,{0,0,0});sprites.clear();crash.sprites(sprites);check(crash.fireStrength()==0&&std::none_of(sprites.begin(),sprites.end(),[](const auto& p){return p.emissive>0;}),"Water impact ignites immediately");
 const auto beacons=av::worldLightBeacons(terrain);check(beacons.size()>av::worldLights(terrain).size(),"Runway/approach beacons are missing");
 const std::vector<av::LightBeacon> isolated={{{0,1,0},{1,.8f,.6f},.2f,36000,true}};
 float previous=2;for(float d:{100.f,1000.f,5000.f,15000.f}){sprites.clear();av::appendNightLights(isolated,{0,1,d},1,sprites);check(sprites.size()==1&&sprites[0].kind==10&&sprites[0].opacity>0&&sprites[0].opacity<previous,"Night lights disappear or brighten discontinuously at distance");previous=sprites[0].opacity;}
 av::TimeOfDay clock;for(float hour:{19.f,23.f,2.f,5.f}){clock.setHour(hour);sprites.clear();av::appendNightLights(isolated,{0,1,5000},clock.evaluate().night,sprites);check(!sprites.empty(),"Lights go off during night hours");}
 clock.setHour(12);sprites.clear();av::appendNightLights(isolated,{0,1,100},clock.evaluate().night,sprites);check(sprites.empty(),"Dusk lights remain on at midday");
 std::cout<<"PASS: supplied widebody proportions/gear at six airports; bounded textured blasts, mushroom plumes, anchored building fires, delayed water ignition; continuous dusk-to-dawn beacons\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}

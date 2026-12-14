#include "core/Input.hpp"
#include "core/FixedStep.hpp"
#include "game/Checkpoints.hpp"
#include "render/Quality.hpp"
#include "world/TimeOfDay.hpp"
#include "world/Weather.hpp"
#include "assets/ModelAsset.hpp"
#include "render/AircraftLOD.hpp"
#include "render/TerrainLOD.hpp"
#include <map>
#include "game/Fleet.hpp"
#include <limits>
#include <iostream>
#include <stdexcept>
namespace {void check(bool b,const char* s){if(!b)throw std::runtime_error(s);}}
int main(){try{
 const auto nan=std::numeric_limits<double>::quiet_NaN();av::Input input;
 input.cursorEvent(10,10);input.cursorEvent(nan,3);input.cursorEvent(400,400);check(input.mouseDx()==0&&input.mouseDy()==0,"Invalid cursor event creates a jump");input.cursorEvent(402,399);check(input.mouseDx()==2&&input.mouseDy()==-1,"Cursor does not recover after invalid input");input.scrollEvent(nan);input.scrollEvent(std::numeric_limits<double>::infinity());check(input.scroll()==0,"Invalid scroll reaches camera");input.scrollEvent(1e300);check(std::isfinite(input.scroll()),"Scroll accumulation overflows");
 av::CheckpointCourse course({av::CheckpointGate({0,100,-100},{0,0,-1},100,100)});check(course.advance({0,100,0},{nan,100,-200})==0&&course.next()==0,"Nonfinite sweep completes checkpoints");check(course.advance({0,100,0},{0,100,-200})==1,"Checkpoint does not recover from rejected sweep");
 bool rejected=false;try{av::FixedStep clock(std::numeric_limits<double>::denorm_min(),8);}catch(const std::invalid_argument&){rejected=true;}check(rejected,"Unrepresentable fixed timestep accepted");
 check(av::Quality::forRenderer("llvmpipe (LLVM)").textureSize==512,"CPU texture cap missing");check(av::Quality::forRenderer("Intel(R) Iris Xe Graphics").name=="balanced","Integrated GPU uses unbounded high preset");check(av::Quality::forRenderer("AMD Radeon(TM) Graphics").name=="balanced","AMD integrated GPU not recognized");check(av::Quality::forRenderer("NVIDIA GeForce RTX 3080").name=="high","Dedicated GPU loses high preset");check(av::Quality::softwareDriver("Google SwiftShader"),"Software driver detection missing");
 av::TimeOfDay day;day.setHour(12);const auto noon=day.evaluate();day.setHour(0);const auto midnight=day.evaluate();check(noon.night<.001&&midnight.night>.999&&midnight.sunStrength==0,"Day/night lighting classification wrong");
 float prior=0;for(int minute=0;minute<=180;++minute){day.setHour(17+minute/60.);const auto e=day.evaluate();check(e.night>=prior-.0001&&e.night-prior<.05,"Dusk lights flicker or jump");check(std::abs(glm::length(e.sunDirection)-1)<.0001,"Sun direction is invalid");prior=e.night;}
 const auto wet=av::weatherEnvironment(noon,av::WeatherSettings::preset("rain"));check(wet.sunStrength<noon.sunStrength&&wet.hazeDensity>=noon.hazeDensity,"Rain environment does not attenuate sunlight");
 av::Geometry grid;for(int z=0;z<9;++z)for(int x=0;x<9;++x)grid.vertices.push_back({{float(x),std::sin(x*.2f)*std::cos(z*.3f),float(z)},{0,1,0}});
 const auto coarse=av::terrainChunkLOD(grid,8,8);std::map<std::pair<unsigned,unsigned>,int> edges;
 for(std::size_t t=0;t<coarse.indices.size();t+=3){const auto a=coarse.indices[t],b=coarse.indices[t+1],c=coarse.indices[t+2];check(glm::cross(coarse.vertices[b].position-coarse.vertices[a].position,coarse.vertices[c].position-coarse.vertices[a].position).y>0,"Terrain LOD winding is inverted");for(auto edge:{std::make_pair(a,b),std::make_pair(b,c),std::make_pair(c,a)}){if(edge.first>edge.second)std::swap(edge.first,edge.second);++edges[edge];}}
 int boundary=0;for(const auto& edge:edges)if(edge.second==1){++boundary;const auto p=coarse.vertices[edge.first.first].position,q=coarse.vertices[edge.first.second].position;check(glm::length(glm::vec2(p.x-q.x,p.z-q.z))==1,"Terrain LOD drops an outer seam sample");}check(boundary==32,"Terrain LOD opens cracks or loses a border");
 const std::filesystem::path root=RELEASE_ROOT;av::ModelCache first,second;auto a=first.load(root/"assets/models/c182/aircraft.glb"),b=second.load(root/"assets/models/c182/aircraft.glb");check(a==b&&second.loads()==0,"Immutable model duplicated across caches");std::weak_ptr<const av::ModelAsset> weak=a;first.retain(nullptr);second.retain(nullptr);a.reset();b.reset();check(weak.expired(),"Shared cache retains unloaded aircraft forever");
 av::ModelCache cache;for(int f:{0,2,3,4,5}){auto source=cache.load(root/av::aircraftFleet()[f].exterior);const float cell=f==3?.18f:f==4?.3f:f==2?.9f:.6f;const auto lod=av::parkedAircraftLOD(*source,cell);check(lod.indices.size()/3<source->triangles*.5,"Distant aircraft LOD insufficiently reduces geometry");check(lod.indices.size()>300,"Distant aircraft LOD loses the silhouette");for(const auto& v:lod.vertices)check(std::isfinite(v.position.x)&&std::isfinite(v.normal.x),"LOD contains nonfinite geometry");}
 std::cout<<"PASS: input/checkpoint invalid-state recovery; quality tiers; day/night/dusk/rain; shared and releasable CPU assets; bounded static aircraft LOD\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}

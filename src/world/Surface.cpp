#include "world/Surface.hpp"
#include "world/AirportLayout.hpp"
#include "world/Region.hpp"
#include "game/Fleet.hpp"
#include "world/SceneryLayout.hpp"
#include "world/Lighting.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace av {
SurfaceWorld::SurfaceWorld(const Terrain* terrain):terrain_(terrain){
    for(const auto& b:hangarStructure())boxes_.push_back({b.centre+glm::dvec3(0,0,expanded()?-300:0),b.half});
    if(expanded()){
        for(std::size_t i=0;i<regionAirports().size();++i){
            const auto& a=regionAirports()[i];const auto style=airportStyle(i);
            if(i==0)boxes_.push_back({{a.centre.x+285,a.elevation+9,a.centre.y-380},{50,9,30}});
            const auto hangar=fleetHangars(a);boxes_.insert(boxes_.end(),hangar.begin(),hangar.end());
            const auto airportIndex=std::size_t(&a-regionAirports().data());for(int gate=0;gate<style.gates;++gate)for(const auto& part:terminalBoardingBridge(airportIndex,gate))boxes_.push_back(part.box);
            boxes_.push_back({{a.centre.x+270,a.elevation+style.terminalHeight,a.centre.y-210},{36,style.terminalHeight,style.terminalLength}});
            boxes_.push_back({{a.centre.x+345,a.elevation+style.towerHeight*.5+2,a.centre.y+180},{9,style.towerHeight*.5+2,9}});
        }
        for(const auto& b:worldBuildings(*terrain_))if(!b.detail)boxes_.push_back({glm::dvec3(b.centre),glm::dvec3(b.half)});
    }
    if(expanded())for(const auto& bridge:prepareBridges(*terrain_)){
        bridges_.push_back(bridge);const auto boxes=bridgeObstacles(bridge);boxes_.insert(boxes_.end(),boxes.begin(),boxes.end());
    }
    if(terrain_){const auto lights=lightObstacles(*terrain_);boxes_.insert(boxes_.end(),lights.begin(),lights.end());}
    for(std::size_t i=0;i<boxes_.size();++i){const auto& b=boxes_[i];
        for(int z=static_cast<int>(std::floor((b.centre.z-b.half.z)/256));z<=static_cast<int>(std::floor((b.centre.z+b.half.z)/256));++z)
        for(int x=static_cast<int>(std::floor((b.centre.x-b.half.x)/256));x<=static_cast<int>(std::floor((b.centre.x+b.half.x)/256));++x)cells_[{x,z}].push_back(i);
    }
}
Surface SurfaceWorld::sample(double x,double z,double maxDeckHeight)const{
    if(!std::isfinite(x)||!std::isfinite(z))throw std::invalid_argument("Invalid surface query");
    Surface s;
    if(terrain_){const auto t=terrain_->sample(static_cast<float>(x),static_cast<float>(z));
        s.height=t.height;s.normal=glm::dvec3(t.normal);s.valid=t.inside;
        const auto waterExtent=terrain_->expanded()?150000.:5500.;
        if((!t.inside||s.height<Terrain::seaLevel)&&std::abs(x)<=waterExtent&&std::abs(z)<=waterExtent){s.height=Terrain::seaLevel;s.normal={0,1,0};s.kind=SurfaceKind::Water;s.valid=true;}
    }else{s.valid=true;}
    if(expanded()&&lakeArea(x,z)&&s.height<inlandLake().level){s.height=inlandLake().level;s.normal={0,1,0};s.kind=SurfaceKind::Water;s.valid=true;}
    for(const auto& b:bridges_){double h;glm::dvec3 normal;
        if(bridgeSurface(b,x,z,h,normal)&&h<=maxDeckHeight&&h>s.height){s.height=h;s.normal=normal;s.kind=SurfaceKind::Bridge;s.valid=true;}
    }
    if(terrain_&&terrain_->expanded())for(const auto& a:regionAirports()) {
        if(regionRunway(a,x,z)||regionPavement(a,x,z)){
            s.height=a.elevation+.015;s.normal={0,1,0};s.kind=regionRunway(a,x,z)?SurfaceKind::Runway:SurfaceKind::Apron;s.valid=true;return s;
        }
    }
    if(onRunway(x,z)){s.height=.01;s.normal={0,1,0};s.kind=SurfaceKind::Runway;s.valid=true;}
    else if((x>=12&&x<=50&&z>=-5&&z<=85)||onTaxiway(x,z)||onHangarFloor(x,z)){s.height=.015;s.normal={0,1,0};s.kind=SurfaceKind::Apron;s.valid=true;}
    return s;
}
bool SurfaceWorld::obstacle(glm::dvec3 from,glm::dvec3 to,double radius)const{ObstacleHit hit;return trace(from,to,radius,hit);}
bool SurfaceWorld::trace(glm::dvec3 from,glm::dvec3 to,double radius,ObstacleHit& hit)const{
    const auto delta=to-from;bool found=false;hit.fraction=2;
    const int x0=int(std::floor((std::min(from.x,to.x)-radius)/256)),x1=int(std::floor((std::max(from.x,to.x)+radius)/256));
    const int z0=int(std::floor((std::min(from.z,to.z)-radius)/256)),z1=int(std::floor((std::max(from.z,to.z)+radius)/256));
    for(int z=z0;z<=z1;++z)for(int x=x0;x<=x1;++x){const auto cell=cells_.find({x,z});if(cell==cells_.end())continue;
        for(const auto index:cell->second){const auto& box=boxes_[index];const auto lo=box.centre-box.half-radius,hi=box.centre+box.half+radius;double enter=0,leave=1;glm::dvec3 normal{0};bool intersects=true;
            for(int axis=0;axis<3;++axis){if(std::abs(delta[axis])<1e-10){if(from[axis]<lo[axis]||from[axis]>hi[axis]){intersects=false;break;}}
                else{double a=(lo[axis]-from[axis])/delta[axis],b=(hi[axis]-from[axis])/delta[axis];double sign=-1;if(a>b){std::swap(a,b);sign=1;}if(a>enter){enter=a;normal={0,0,0};normal[axis]=sign;}leave=std::min(leave,b);if(enter>leave){intersects=false;break;}}}
            if(!intersects||enter>hit.fraction)continue;
            const auto point=from+delta*enter;
            if(breach_.w>0&&glm::length(point-glm::dvec3(breach_))+radius<breach_.w)continue;
            hit={point,glm::length(normal)>.1?normal:glm::length(delta)>.001?-glm::normalize(delta):glm::dvec3(0,1,0),box.centre,box.half,enter,box.light};found=true;
        }
    }return found;
}
bool SurfaceWorld::traceLights(glm::dvec3 from,glm::dvec3 to,glm::dquat rotation,const LightContactHull* hull,std::size_t count,ObstacleHit& hit)const{
    if(!count)return false;
    double extent=0;for(std::size_t i=0;i<count;++i)extent=std::max(extent,glm::length(hull[i].centre)+glm::length(hull[i].half));
    const auto inverse=glm::conjugate(rotation);const auto basis=glm::mat3_cast(inverse);
    const int x0=int(std::floor((std::min(from.x,to.x)-extent)/256)),x1=int(std::floor((std::max(from.x,to.x)+extent)/256));
    const int z0=int(std::floor((std::min(from.z,to.z)-extent)/256)),z1=int(std::floor((std::max(from.z,to.z)+extent)/256));
    bool found=false;hit.fraction=2;
    for(int z=z0;z<=z1;++z)for(int x=x0;x<=x1;++x){const auto cell=cells_.find({x,z});if(cell==cells_.end())continue;
        for(auto id:cell->second){const auto& box=boxes_[id];if(!box.light)continue;
            const auto a=inverse*(box.centre-from),b=inverse*(box.centre-to),delta=b-a;
            const auto half=glm::abs(basis[0])*box.half.x+glm::abs(basis[1])*box.half.y+glm::abs(basis[2])*box.half.z;
            for(std::size_t i=0;i<count;++i){
                // Flush runway markers are traversable by tyres; the airframe
                // still strikes them during a belly landing. Raised bollards collide.
                if(hull[i].tyre&&box.half.y<.2)continue;
                const auto p=a-hull[i].centre,r=half+hull[i].half+glm::dvec3(.025);double enter=0,leave=1;glm::dvec3 n(0);bool overlaps=true;
                for(int axis=0;axis<3;++axis){if(std::abs(delta[axis])<1e-10){if(std::abs(p[axis])>r[axis]){overlaps=false;break;}}else{
                    double lo=(-r[axis]-p[axis])/delta[axis],hi=(r[axis]-p[axis])/delta[axis],sign=-1;if(lo>hi){std::swap(lo,hi);sign=1;}
                    if(lo>enter){enter=lo;n={0,0,0};n[axis]=sign;}leave=std::min(leave,hi);if(enter>leave){overlaps=false;break;}
                }}
                if(!overlaps||enter>hit.fraction)continue;
                const auto normal=glm::length(n)>.1?-(rotation*n):glm::length(to-from)>.001?-glm::normalize(to-from):glm::dvec3(0,1,0);
                hit={box.centre+normal*box.half,normal,box.centre,box.half,enter,true};found=true;
            }
        }
    }return found;
}

}

#include "world/Grass.hpp"
#include <algorithm>
#include <cmath>
#include <glm/gtc/constants.hpp>
#include <iterator>
namespace av {
namespace {
float random(std::uint32_t i){i^=i>>16;i*=0x7feb352du;i^=i>>15;i*=0x846ca68bu;i^=i>>16;return (i>>8)/16777216.f;}
float segment(glm::vec2 p,glm::vec2 a,glm::vec2 b){const auto ab=b-a;const float t=std::clamp(glm::dot(p-a,ab)/glm::dot(ab,ab),0.f,1.f);return glm::length(p-a-ab*t);}
}
bool GrassField::eligible(float x,float z)const{
    const auto surface=world_.sample(x,z);
    if(!surface.valid||surface.kind!=SurfaceKind::Terrain||surface.normal.y<.85||surface.height>1800)return false;
    bool airport=false;
    if(terrain_.expanded()){
        for(const auto& a:regionAirports())if(std::abs(x-a.centre.x)<500&&std::abs(z-a.centre.y)<a.halfLength+250){
            airport=true;
            for(const auto offset:{glm::vec2(.7f,0),glm::vec2(-.7f,0),glm::vec2(0,.7f),glm::vec2(0,-.7f)})
                if(regionRunway(a,x+offset.x,z+offset.y)||regionPavement(a,x+offset.x,z+offset.y))return false;
        }
        if(x>41000&&z>7000&&z<39000)return false;
        if(x< -32000&&z< -18000&&surface.height>400)return false;
        for(std::size_t i=0;i<regionTowns().size();++i){const auto q=glm::vec2(x,z)-regionTowns()[i];const float radius=settlementRadius(i);
            if(std::max(std::abs(q.x),std::abs(q.y))<radius+20){
                const float dx=std::abs(std::remainder(q.x,settlementStreet(i))),dz=std::abs(std::remainder(q.y,settlementStreet(i)));if(std::min(dx,dz)<18)return false;
            }
        }
        static const auto road=regionHighway();for(std::size_t i=1;i<road.size();++i)if(segment({x,z},road[i-1],road[i])<22)return false;
    }else{
        airport=std::abs(x)<30&&std::abs(z)<280;
        static const glm::vec2 road[]={{50,40},{180,80},{300,130},{400,230},{540,300},{700,200},{820,80},{900,-80},{940,-240},{920,-450},{780,-650},{580,-750},{350,-650},{220,-480},{140,-320},{90,-120},{60,20}};
        for(std::size_t i=1;i<std::size(road);++i)if(segment({x,z},road[i-1],road[i])<9)return false;
    }
    if(surface.height<2&&!airport)return false;
    return !world_.obstacle({x,surface.height+.2,z},{x,surface.height+.5,z},.85);
}
std::vector<GrassInstance> GrassField::tile(int x,int z)const{
    std::vector<GrassInstance> output;output.reserve(grid_*grid_);
    for(int j=0;j<grid_;++j)for(int i=0;i<grid_;++i){
        const auto key=std::uint32_t(x)*374761393u+std::uint32_t(z)*668265263u+std::uint32_t(j*grid_+i)*2246822519u;
        const float wx=x*16.f+(i+.1f+random(key)*.8f)*(16.f/grid_),wz=z*16.f+(j+.1f+random(key+1)*.8f)*(16.f/grid_);
        if(!eligible(wx,wz))continue;
        const auto surface=world_.sample(wx,wz);float size=.65f+random(key+2)*.75f;
        if(terrain_.expanded())for(const auto& a:regionAirports())if(std::abs(wx-a.centre.x)<500&&std::abs(wz-a.centre.y)<a.halfLength+200){size*=.6f;break;}
        const float tone=.75f+random(key+3)*.45f;
        output.push_back({{wx,static_cast<float>(surface.height)-.008f,wz,size},{glm::vec3(surface.normal),random(key+4)*glm::two_pi<float>()},
                          {.17f*tone,.29f*tone,.055f*tone,random(key+5)*glm::two_pi<float>()}});
    }
    return output;
}
void GrassField::nearby(glm::vec3 eye,float radius,std::size_t budget,std::vector<GrassInstance>& output){
    output.clear();const auto floor=world_.sample(eye.x,eye.z);if(!floor.valid||eye.y-floor.height>95)return;
    const int cx=static_cast<int>(std::floor(eye.x/16)),cz=static_cast<int>(std::floor(eye.z/16)),range=static_cast<int>(std::ceil(radius/16));
    for(auto i=tiles_.begin();i!=tiles_.end();)if(std::abs(i->first.first-cx)>range||std::abs(i->first.second-cz)>range)i=tiles_.erase(i);else ++i;
    for(int z=cz-range;z<=cz+range;++z)for(int x=cx-range;x<=cx+range;++x){
        const auto key=std::make_pair(x,z);auto found=tiles_.find(key);if(found==tiles_.end())found=tiles_.emplace(key,tile(x,z)).first;
        for(const auto& instance:found->second)if(glm::length(glm::vec2(instance.placement.x-eye.x,instance.placement.z-eye.z))<radius)output.push_back(instance);
    }
    std::sort(output.begin(),output.end(),[&](const auto& a,const auto& b){const auto da=glm::vec3(a.placement)-eye,db=glm::vec3(b.placement)-eye;return glm::dot(da,da)<glm::dot(db,db);});
    if(output.size()>budget)output.resize(budget);
}
}

#include "world/Lighting.hpp"
#include "world/Region.hpp"
#include "world/AirportLayout.hpp"
#include <algorithm>
#include <cmath>
namespace av {
std::array<RegionBox,2> lightFixture(const WorldLight& light){
    const auto p=glm::dvec3(light.position);const bool marker=light.marker();
    if(light.ceiling()){
        const glm::dvec3 half=light.mount==LightMount::LinearHighBay?glm::dvec3(1.2,.12,.18):light.mount==LightMount::UfoHighBay?glm::dvec3(.40,.14,.40):glm::dvec3(.44,.15,.32);
        return {{{p+glm::dvec3(0,.45,0),{.035,.37,.035},true},{p+glm::dvec3(0,.14,0),half,true}}};
    }
    return {{{p-glm::dvec3(0,light.height*.5,0),{marker?.04:.12,light.height*.5,marker?.04:.12},true},
             {p+(marker?glm::dvec3(0):glm::dvec3(.45,0,0)),marker?glm::dvec3(.13,.065,.13):glm::dvec3(.65,.12,.30),true}}};
}

std::vector<WorldLight> hangarCeilingLights(bool expanded){
    std::vector<WorldLight> out;
    const auto bay=[&](glm::vec3 centre,glm::vec3 half){
        // The underside of the actual roof defines the suspension height.
        const int rows=half.x>40?3:2,columns=half.z>25?3:2;
        for(int x=0;x<rows;++x)for(int z=0;z<columns;++z){
            const float px=(float(x)/(rows-1)*2-1)*half.x*.55f,pz=(float(z)/(columns-1)*2-1)*half.z*.60f;
            const auto type=x==0?LightMount::LinearHighBay:x==rows-1&&z==0?LightMount::SealedFlood:LightMount::UfoHighBay;
            out.push_back({centre+glm::vec3(px,-half.y-.80f,pz),type==LightMount::SealedFlood?glm::vec3(.86f,.93f,1):glm::vec3(1,.94f,.84f),std::max(28.f,half.x*1.6f),.8f,type});
        }
    };
    if(expanded){
        for(const auto& airport:regionAirports())for(const auto& part:fleetHangars(airport))
            if(part.half.y<.5&&part.half.x>5&&part.half.z>5)bay(glm::vec3(part.centre),glm::vec3(part.half));
    }
    for(const auto& part:hangarStructure())if(part.half.y<.5&&part.half.x>5){
        bay(glm::vec3(part.centre)+glm::vec3(0,0,expanded?-300.f:0.f),glm::vec3(part.half));
    }
    return out;
}

float lightDistanceWeight(const WorldLight& light,glm::vec3 eye){
    const float distance=glm::length(light.position-eye);
    const float visible=1-glm::smoothstep(light.range*.7f+60,light.range*2+180,distance);
    return visible*(light.ceiling()?.3f+.7f*(1-glm::smoothstep(25.f,160.f,distance)):1.f);
}

std::vector<WorldLight> worldLights(const Terrain& terrain){
    std::vector<WorldLight> out=hangarCeilingLights(terrain.expanded());if(!terrain.expanded())return out;
    for(std::size_t airport=0;airport<regionAirports().size();++airport){const auto& a=regionAirports()[airport];const glm::vec3 base(a.centre.x,a.elevation,a.centre.y);
        const glm::vec3 tint=airport==3?glm::vec3(1,.76,.48):airport==5?glm::vec3(.68,.80,1):glm::vec3(.9,.86,.72);
        // The widebody roof crosses the old x=145,z=340 mast. Put that
        // mast, and each hangar's own pole, on the rear service perimeter.
        for(float z:{-400.f,-180.f,80.f,340.f,580.f})for(float x:{145.f,310.f})out.push_back({base+glm::vec3(x==145&&z==340?260.f:x,24,z),tint,125,24});
        for(int slot=0;slot<6;++slot){const auto stand=fleetStand(slot);const float height=slot==5?23.f:slot==2?29.f:slot<3?17.f:8.f;
            out.push_back({base+glm::vec3(260,height,stand.z),{1,.82,.58},slot==5?90.f:slot==2?95.f:70.f,height});}
        for(float z=-a.halfLength+80;z<a.halfLength;z+=240)for(float x:{55.f,105.f})if(!hangarExitLane(x,z))out.push_back({base+glm::vec3(x,.32f,z),{.15,.35,1},16,.32f});
    }
    for(std::size_t t=0;t<regionTowns().size();++t){const auto c=regionTowns()[t];const bool village=settlementKind(t)==SettlementKind::Village;const float radius=settlementRadius(t),spacing=village?320:140;
        for(float z=-radius;z<=radius;z+=spacing)for(float x=-radius;x<=radius;x+=spacing){
            // Place lamps beside the actual street lattice.
            const float wx=c.x+std::round(x/settlementStreet(t))*settlementStreet(t)+7,wz=c.y+std::round(z/settlementStreet(t))*settlementStreet(t)+7;
            const auto h=terrain.sample(wx,wz);if(h.height<2||h.normal.y<.85)continue;
            const float height=village?6:9;out.push_back({{wx,h.height+height,wz},village?glm::vec3(1,.60,.28):glm::vec3(1,.82,.59),village?32.f:48.f,height});
        }
    }return out;
}
std::vector<LightBeacon> worldLightBeacons(const Terrain& terrain){
    std::vector<LightBeacon> out;
    for(const auto& l:worldLights(terrain))out.push_back({l.position+(l.ceiling()?glm::vec3(0):l.marker()?glm::vec3(0,.075f,0):glm::vec3(.5f,-.18f,0)),l.colour,l.ceiling()?.10f:l.marker()?.16f:.42f,l.ceiling()?180.f:l.marker()?18000.f:28000.f,l.marker(),l.ceiling()});
    const auto add=[&](glm::vec3 p,glm::vec3 colour,float radius=.14f){out.push_back({p,colour,radius,36000,true});};
    if(terrain.expanded())for(std::size_t index=0;index<regionAirports().size();++index){const auto& a=regionAirports()[index];const glm::vec3 origin(a.centre.x,a.elevation,a.centre.y);
        for(const auto& lamp:airportRunwayFixtures(a,index))add(origin+lamp.position+glm::vec3(0,lamp.half.y+.02f,0),lamp.colour,lamp.half.x);
    }else{
        for(int i=-10;i<=10;++i)for(float x:{-11.7f,11.7f})add({x,.29f,i*24.f},{.65f,.80f,1});
        for(float z:{-259.f,259.f,-261.f,261.f})for(int i=-4;i<=4;++i)add({i*2.1f,.24f,z},std::abs(z)>260?glm::vec3(1,.02f,.01f):glm::vec3(.02f,1,.08f));
    }return out;
}
void appendNightLights(const std::vector<LightBeacon>& lights,glm::vec3 eye,float night,std::vector<SmokeSprite>& out){
    if(night<=.001f)return;
    for(const auto& l:lights){const float distance=glm::length(l.position-eye);if(distance>=l.range||(l.indoor&&eye.y>l.position.y+.05f))continue;
        const float fade=1-glm::smoothstep(l.range*.65f,l.range,distance);
        SmokeSprite p;p.kind=10;p.position=l.position;p.radius=std::max(l.radius*2.5f,distance*(l.indoor?.001f:.0045f));
        p.opacity=night*fade/std::sqrt(1+distance*distance/(l.runway?1600000.f:8000000.f));
        p.tint=l.colour;p.emissive=l.runway?7.f:5.f;out.push_back(p);
    }
}
std::vector<RegionBox> lightObstacles(const Terrain& terrain){
    std::vector<RegionBox> out;
    const auto add=[&](glm::dvec3 centre,glm::dvec3 half){out.push_back({centre,half,true});};
    // Exactly the same positions and dimensions used by the instanced street lamps.
    for(const auto& light:worldLights(terrain))for(const auto& part:lightFixture(light))out.push_back(part);
    if(terrain.expanded())for(std::size_t index=0;index<regionAirports().size();++index){const auto& a=regionAirports()[index];const glm::dvec3 base(a.centre.x,a.elevation,a.centre.y);
        for(const auto& lamp:airportRunwayFixtures(a,index)){
            add(base+glm::dvec3(lamp.position),glm::dvec3(lamp.half));
            if(lamp.position.y>.2f&&std::abs(lamp.position.x)>a.halfWidth)add(base+glm::dvec3(lamp.position.x,.10f,lamp.position.z),{.12,.10,.12});
        }
    }else{
        for(int i=-10;i<=10;++i)for(double x:{-11.7,11.7})add({x,.135,i*24.},{.11,.135,.11});
        for(double z:{-259.,259.,-261.,261.})for(int x=-4;x<=4;++x)add({x*2.1,.18,z},{.12,.04,.12});
    }
    return out;
}

}

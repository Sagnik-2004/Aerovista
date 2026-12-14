#include "world/Airport.hpp"
#include "world/AirportLayout.hpp"
#include "world/Region.hpp"
#include "world/Lighting.hpp"
#include "game/Fleet.hpp"
#include "render/Mesh.hpp"
#include <glm/gtc/constants.hpp>
#include <algorithm>
#include <cmath>
namespace av {
std::array<Geometry,6> airportGeometry(bool expanded){
    std::array<Geometry,6> groups;const auto unit=boxGeometry();
    auto add=[&](int group,glm::vec3 p,glm::vec3 scale,glm::vec3 colour){
        auto& g=groups[group];const auto base=static_cast<unsigned>(g.vertices.size());
        for(auto v:unit.vertices){v.position=p+v.position*scale;v.tint=colour;
            if(expanded){if(std::abs(v.normal.y)>.5f)v.uv={v.position.x*.20f,v.position.z*.20f};else if(std::abs(v.normal.x)>.5f)v.uv={v.position.z*.095f,v.position.y*.075f};else v.uv={v.position.x*.095f,v.position.y*.075f};}
            g.vertices.push_back(v);}
        for(auto index:unit.indices)g.indices.push_back(base+index);
    };
    const glm::vec3 paint{.75f,.77f,.71f},yellow{.74f,.45f,.05f};
    auto marking=[&](glm::vec3 p,glm::vec3 s,glm::vec3 c){add(4,p,s,c);};
    auto box=[&](glm::vec3 p,glm::vec3 s,glm::vec3 c){add(0,p,s,c);};
    // Sealed flood housings, linear diffusers and finned UFO high bays are
    // baked once. The negative blue channel identifies night-only LED lenses.
    const auto round=cylinderGeometry(16);
    const auto disc=[&](glm::vec3 p,glm::vec3 scale,glm::vec3 colour){auto& g=groups[5];const auto base=static_cast<unsigned>(g.vertices.size());
        for(auto v:round.vertices){v.position=p+v.position*scale;v.normal=glm::normalize(v.normal/scale);v.tint=colour;g.vertices.push_back(v);}
        for(auto i:round.indices)g.indices.push_back(base+i);
    };
    for(const auto& lamp:hangarCeilingLights(expanded)){
        const auto parts=lightFixture(lamp);const auto p=lamp.position;const glm::vec3 metal(.13f,.15f,.17f),lens(lamp.colour.r,lamp.colour.g,-3-lamp.colour.b);
        add(5,glm::vec3(parts[0].centre),glm::vec3(parts[0].half),metal);
        if(lamp.mount==LightMount::UfoHighBay){
            disc(p+glm::vec3(0,.15f,0),{.40f,.12f,.40f},metal);
            disc(p+glm::vec3(0,.02f,0),{.34f,.018f,.34f},lens);
            disc(p+glm::vec3(0,.32f,0),{.20f,.06f,.20f},metal);
            for(int i=0;i<8;++i){const float angle=i*glm::pi<float>()/4;add(5,p+glm::vec3(std::cos(angle)*.28f,.29f,std::sin(angle)*.28f),{.025f,.055f,.025f},{.21f,.23f,.24f});}
        }else{
            const auto half=glm::vec3(parts[1].half);
            add(5,glm::vec3(parts[1].centre),half,metal);
            add(5,p+glm::vec3(0,.005f,0),{half.x-.045f,.018f,half.z-.035f},lens);
            if(lamp.mount==LightMount::SealedFlood){
                for(float side:{-1.f,1.f})add(5,p+glm::vec3(side*.48f,.25f,0),{.025f,.13f,.27f},{.25f,.27f,.29f});
                for(int i=-2;i<=2;++i)add(5,p+glm::vec3(i*.15f,.32f,0),{.025f,.035f,.29f},metal);
            }else for(float x:{-1.f,1.f})add(5,p+glm::vec3(x,.27f,0),{.045f,.05f,.15f},{.30f,.32f,.33f});
        }
    }
    if(expanded){
        for(std::size_t airportIndex=0;airportIndex<regionAirports().size();++airportIndex) {
            const auto& a=regionAirports()[airportIndex];const auto style=airportStyle(airportIndex);
            const glm::vec3 origin(a.centre.x,a.elevation,a.centre.y);
            const bool alpine=a.centre.x< -45000,desert=a.centre.x>45000,shore=a.code==std::string("AVS"),mesa=a.elevation>1000;
            const glm::vec3 palette=alpine?glm::vec3(.78f,.87f,1.f):desert?glm::vec3(1.18f,.98f,.72f):shore?glm::vec3(1.12f,1.12f,1.02f):glm::vec3(1);
            auto b=[&](int g,glm::vec3 p,glm::vec3 s,glm::vec3 c){add(g,origin+p,s,g==0?c*palette:g==1?c*(desert?glm::vec3(1.1f,.98f,.83f):shore?glm::vec3(.95f,1.02f,1.04f):alpine?glm::vec3(.9f,.96f,1):glm::vec3(1)):c);};
            auto line=[&](glm::vec3 p,glm::vec3 s,glm::vec3 c){b(4,p,s,c);};
            const float end=static_cast<float>(a.halfLength),width=static_cast<float>(a.halfWidth);
            b(1,{0,-.03f,0},{width,.045f,end},{1,1,1});
            b(1,{211.5f,-.03f,100},{188.5f,.045f,520},{1,1,1});
            b(1,{86,-.03f,0},{14,.045f,end-90},{1,1,1});
            b(1,{54,-.03f,end-120},{32,.045f,22},{1,1,1});
            for(float x:{-width+1,width-1})line({x,.022f,0},{.09f,.006f,end-5},paint);
            for(float z=-end+80;z<end-60;z+=60)line({0,.024f,z},{.23f,.006f,15},paint);
            for(float z:{-end+35,end-35})for(int i=-5;i<=5;++i)if(i)line({i*3.f,.026f,z},{.8f,.006f,18},paint);
            for(float z:{-end+300,end-300})for(float x:{-9.f,9.f})line({x,.026f,z},{2,.006f,23},paint);
            line({86,.027f,0},{.11f,.005f,end-100},yellow);
            line({54,.027f,end-120},{32,.005f,.11f},yellow);
            line({100,.027f,22},{30,.005f,.11f},yellow);
            for(int stand=0;stand<5;++stand){const float z=-350+stand*72.f;line({177,.027f,z},{48,.005f,.11f},yellow);}
            // Terminal, glazed front, roof beams and projecting jet bridges.
            const float terminalH=style.terminalHeight,terminalL=style.terminalLength;
            // Actual separated wall sections and glass replace coplanar boards.
            b(0,{305.5f,terminalH,-210},{.5f,terminalH,terminalL},style.terminalColour);
            for(float side:{-1.f,1.f})b(0,{270,terminalH,-210+side*terminalL},{35,terminalH,.6f},style.terminalColour);
            b(0,{234,1.5f,-210},{.6f,1.5f,terminalL},style.terminalColour);
            b(2,{234,terminalH+1,-210},{.20f,terminalH-2,terminalL-1},{.10f,.20f,.25f});
            b(0,{270,terminalH*2+.6f,-210},{39,.6f,terminalL+3},style.roofColour);
            for(float z=-210-terminalL;z<-210+terminalL;z+=12)b(0,{233.5f,terminalH,z},{.35f,terminalH,.22f},style.terminalColour);
            for(int gate=0;gate<style.gates;++gate)for(const auto& part:terminalBoardingBridge(airportIndex,gate))
                add(part.glass?2:0,glm::vec3(part.box.centre),glm::vec3(part.box.half),part.glass?glm::vec3(.10,.17,.21):glm::vec3(.52,.54,.52));
            // Tower with a glazed cab and apron lighting masts.
            b(0,{345,style.towerHeight*.5f,180},{5,style.towerHeight*.5f,5},{.49f,.47f,.42f});
            b(2,{345,style.towerHeight+2,180},{8,2,8},{.15f,.24f,.28f});
            b(0,{345,style.towerHeight+4.5f,180},{9,.6f,9},{.26f,.28f,.28f});
            for(const auto& wall:fleetHangars(a))add(0,glm::vec3(wall.centre),glm::vec3(wall.half),{.31f,.34f,.35f});
            for(const auto& lamp:airportRunwayFixtures(a,airportIndex)){
                if(lamp.position.y>.2f&&std::abs(lamp.position.x)>width)b(0,{lamp.position.x,.10f,lamp.position.z},{.12f,.10f,.12f},{.24f,.25f,.23f});
                b(3,lamp.position,lamp.half,lamp.colour);
            }
            // Service road, parking and fuel depot: separate, correctly scaled landmarks.
            b(1,{355,-.03f,-210},{24,.045f,130},{.8f,.8f,.8f});
            for(int j=0;j<18;++j)line({355,.026f,-330+j*14.f},{22,.005f,.08f},paint);
            for(float x:{240.f,265.f})b(0,{x,6,210},{9,6,9},{.62f,.63f,.58f});
            // Hangar numbers, distinct roof accents and a marked fleet service lane.
            for(int slot=0;slot<6;++slot){const auto stand=fleetStand(slot);line({100,.027f,stand.z},{30,.005f,.11f},yellow);
                const glm::vec3 tint=slot==0?glm::vec3(.22,.32,.39):slot==1?glm::vec3(.24,.37,.40):slot==2?glm::vec3(.40,.40,.42):slot==3?glm::vec3(.47,.38,.25):glm::vec3(.44,.25,.20);
                const float roof=slot==5?26.8f:slot==2?33.8f:slot<3?20.8f:9.8f;
                b(0,{stand.x,roof,stand.z},{slot==5?45.f:slot==2?58.f:slot<3?30.f:20.f,.18f,slot==5?34.f:slot==2?55.f:slot<3?29.f:18.f},tint);
            }
            if(airportIndex==0){b(0,{285,9,-380},{50,9,30},style.terminalColour);b(2,{234,10,-380},{.2f,4,25},{.12f,.20f,.24f});}
            if(airportIndex==1||alpine){for(float z:{-210-terminalL,-210+terminalL})b(0,{270,terminalH*2+2,z},{39,2,5},style.roofColour);}
            if(shore){for(int p=0;p<5;++p)b(0,{245+p*12.f,terminalH*2+2,-210},{2,2,terminalL+5},style.roofColour);}
            // Region-specific landmarks make each approach recognisable.
            if(shore){
                for(float z:{-330.f,-90.f}){b(0,{302,10,z},{12,.35f,16},{.82f,.84f,.79f});for(float x:{292.f,312.f})b(0,{x,5,z},{.25f,5,.25f},{.55f,.56f,.51f});}
                b(0,{-70,3,0},{2,3,2},{.9f,.87f,.76f});
            }
            if(alpine){
                b(0,{270,24,-210},{39,1.2f,113},{.75f,.81f,.87f});
                for(float z:{150.f,190.f,230.f})b(0,{310,1.5f,z},{4,1.5f,7},{.92f,.34f,.055f});
            }
            if(mesa){
                for(float z=-end;z<end;z+=35)b(0,{-65,1.2f,z},{.15f,1.2f,.15f},{.59f,.56f,.49f});
                b(0,{-65,2.3f,0},{.10f,.10f,end},{.55f,.53f,.49f});
            }
            if(desert){
                for(float z:{120.f,180.f,240.f}){
                    b(0,{360,4,z},{18,.3f,18},{.11f,.18f,.23f});
                    for(float x:{345.f,375.f})b(0,{x,2,z},{.2f,2,.2f},{.43f,.43f,.37f});
                }
            }
        }
        // Retain the trainer hangar and its walking collision geometry.
        for(const auto& wall:hangarStructure())box(glm::vec3(wall.centre)+glm::vec3(0,0,-300),glm::vec3(wall.half),{.23f,.29f,.31f});
        return groups;
    }
    add(1,{0,-.035f,0},{11,.045f,260},glm::vec3(1));
    // Markings sit a little above the runway, avoiding coplanar z-fighting.
    for(float x:{-10.0f,10.0f}) marking({x,.016f,0},{.06f,.006f,258},paint);
    for(int i=-16;i<=16;++i) marking({0,.018f,static_cast<float>(i*15+8)},{.13f,.006f,3.4f},paint);
    for(float z:{-220.f,220.f}) for(int i=-4;i<=4;++i) if(i!=0) marking({i*1.7f,.02f,z},{.43f,.006f,8},paint);
    // Taxi lane and a small hangar keep the preview spatially readable.
    add(1,{31,-.025f,40},{19,.04f,45},glm::vec3(1));
    marking({23,.015f,40},{.08f,.006f,42},yellow);
    add(1,{48,-.03f,22},{9.5f,.045f,12.5f},glm::vec3(1));
    add(1,{23,-.03f,147.5f},{3.5f,.045f,107.5f},glm::vec3(1));
    add(1,{17,-.03f,250},{6,.045f,6.5f},glm::vec3(1));
    marking({23,.022f,145},{.07f,.005f,105},yellow);
    marking({17,.022f,250},{6,.005f,.07f},yellow);
    for(const auto& wall:hangarStructure())
        box(glm::vec3(wall.centre),glm::vec3(wall.half),{.23f,.29f,.31f});
    for(float z:{16.f,22.f,28.f})add(2,{56.74f,3.8f,z},{.008f,.45f,1.3f},{.9f,.64f,.25f});
    for(int i=-10;i<=10;++i) for(float x:{-11.7f,11.7f}) {
        box({x,.10f,i*24.f},{.09f,.10f,.09f},{.27f,.29f,.25f});
        add(3,{x,.23f,i*24.f},{.11f,.04f,.11f},{.68f,.78f,1.f});
    }
    for(float z:{-259.f,259.f})for(int x=-4;x<=4;++x)
        add(3,{x*2.1f,.18f,z},{.12f,.04f,.12f},{.02f,1.f,.08f});
    for(float z:{-261.f,261.f})for(int x=-4;x<=4;++x)
        add(3,{x*2.1f,.18f,z},{.12f,.04f,.12f},{1.f,.02f,.01f});
    return groups;
}
}

#include "game/AirportPopulation.hpp"
#include <algorithm>
#include <cmath>
namespace av {
void AirportPopulation::sample(double seconds,glm::vec3 eye,std::vector<AirportPerson>& out)const{
    out.clear();
    static const glm::vec3 colours[]={{.16f,.28f,.46f},{.52f,.17f,.12f},{.62f,.55f,.38f},{.12f,.38f,.34f},{.47f,.29f,.46f},{.72f,.74f,.70f}};
    const int airports=expanded_?static_cast<int>(regionAirports().size()):1;
    for(int a=0;a<airports;++a){
        const auto& airport=regionAirports()[a];const glm::vec3 origin=expanded_?glm::vec3(airport.centre.x,airport.elevation,airport.centre.y):glm::vec3(0);
        if(glm::length(glm::vec2(eye.x-origin.x,eye.z-origin.z))>850)continue;
        static const int counts[]={84,60,48,66,60,54};
        const int count=expanded_?counts[a]:28;
        for(int i=0;i<count;++i){
            AirportPerson p;p.id=a*1000+i;p.female=i%3==1;p.child=i==5||i==11||i==23||(i>=28&&i%6==5);
            const int group=(i/6)*6;const bool family=i%6>=3;
            p.family=family?a*1000+group+3:-1;
            const int route=family?group+3:i;
            const bool terminal=i>=14&&expanded_;
            const float speed=family?.85f:1.02f+(route%3)*.08f;
            const float length=terminal?30.f:14.f;
            const float travel=length/speed,period=travel*2+8;
            const float time=std::fmod(static_cast<float>(seconds)+(route*3.17f),period);
            float distance=0;float sign=1;
            if(time<travel){distance=time*speed;p.walking=true;}
            else if(time<travel+4)distance=length;
            else if(time<2*travel+4){distance=length-(time-travel-4)*speed;sign=-1;p.walking=true;}
            const float familySide=family?(i%6-4)*.85f:0;
            glm::vec3 local=terminal?glm::vec3(221.f+familySide,0,-300+(route%4)*43+distance):
                glm::vec3((expanded_?126.f:30.f)+(route%3)*2.0f+familySide,0,(route/3)*6.f+4+distance);
            if(expanded_&&i>=30){
                if(i<54)local={113.f+(route%3)*2.f+familySide,0,-32.f+((route-30)/6)*34.f+distance};
                else if(i<72)local={221.f+familySide,0,-320.f+((route-54)/6)*63.f+distance};
                else local={113.f+(route%3)*2.f+familySide,0,365.f+((route-72)/6)*65.f+distance};
            }
            p.feet=origin+local;p.direction={0,0,sign};
            if(!expanded_)p.feet.z=std::clamp(p.feet.z,2.f,65.f);
            const auto floor=world_.sample(p.feet.x,p.feet.z);
            if(!floor.valid||floor.kind==SurfaceKind::Water||world_.obstacle(glm::dvec3(p.feet+glm::vec3(0,.8f,0)),glm::dvec3(p.feet+glm::vec3(0,.8f,0)),.3))continue;
            p.feet.y=static_cast<float>(floor.height);
            if(glm::length(p.feet-eye)>300)continue;
            p.phase=(time<travel?distance:2*length-distance)*4.5f+(family?.12f*(i%3):0);
            p.height=p.child?(i==5?1.12f:1.31f):p.female?1.64f:1.74f+(i%4)*.025f;
            if(p.child)p.phase*=1.5f;
            p.shirt=colours[(i+a)%6];p.trousers=colours[(i+2)%6]*.19f;
            if(i%7==0){p.role=AirportRole::GroundCrew;p.shirt={.73f,.86f,.035f};p.baggage=false;}
            else if(i%7==1){p.role=AirportRole::AirportStaff;p.shirt={.83f,.88f,.91f};}
            else {p.role=i%4==0?AirportRole::Visitor:AirportRole::Passenger;p.baggage=!p.child&&i%2==0;}
            if(p.child){p.role=AirportRole::Passenger;p.baggage=false;p.female=i!=11;}
            out.push_back(p);
        }
    }
    std::sort(out.begin(),out.end(),[&](const auto& a,const auto& b){return glm::length(a.feet-eye)<glm::length(b.feet-eye);});
}
}

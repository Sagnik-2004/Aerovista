#include "world/Region.hpp"
#include "world/Features.hpp"
#include <algorithm>
#include <cmath>
namespace av {
std::vector<RegionBox> transportHangar(const AirportDefinition& a) {
    const glm::dvec3 p(a.centre.x,a.elevation,a.centre.y);
    return {{p+glm::dvec3(160,10,-7),{30,10,.4}},
            {p+glm::dvec3(160,10,51),{30,10,.4}},
            {p+glm::dvec3(190,10,22),{.4,10,29}},
            {p+glm::dvec3(130,19,22),{.4,1,29}},
            {p+glm::dvec3(160,20.3,22),{30.5,.3,29.5}}};
}
AirportStyle airportStyle(std::size_t i){
    static const AirportStyle styles[]={
        {{.57f,.60f,.62f},{.22f,.27f,.31f},120,15,48,4,true},
        {{.64f,.53f,.39f},{.27f,.29f,.24f},76,9,30,2,true},
        {{.63f,.56f,.46f},{.35f,.29f,.22f},48,7,22,1,true},
        {{.82f,.77f,.62f},{.18f,.40f,.42f},68,6,25,2,false},
        {{.71f,.56f,.36f},{.39f,.29f,.19f},95,10,36,3,true},
        {{.55f,.62f,.68f},{.20f,.26f,.32f},60,9,28,2,true}};
    return styles[i%6];
}
std::vector<RunwayFixture> airportRunwayFixtures(const AirportDefinition& a,std::size_t index){
    std::vector<RunwayFixture> out;const float end=a.halfLength,width=a.halfWidth;
    // Fifty-metre spacing adds a few edge fixtures while retaining a quiet apron.
    for(float z=-end+20;z<end;z+=50)for(float x:{-width-1,width+1}){
        const auto colour=std::abs(z)>end-300?glm::vec3(1,.68f,.10f):glm::vec3(.75f,.84f,1);
        out.push_back({{x,.25f,z},{.13f,.04f,.13f},colour});
    }
    for(float z:{-end,end})for(int i=-6;i<=6;++i)out.push_back({{i*3.f,.20f,z},{.13f,.04f,.13f},{.05f,.8f,.18f}});
    if(airportStyle(index).approachLights)for(int row=1;row<=8;++row)for(int i=-2;i<=2;++i)out.push_back({{i*4.f,.6f,end+row*30.f},{.18f,.12f,.18f},{.95f,.85f,.60f}});
    // Flush amber guidance leads across the taxi connector to the holding line.
    for(float x=width+8;x<=86;x+=12)out.push_back({{x,.055f,end-120},{.10f,.025f,.10f},{1,.68f,.08f}});
    for(float z:{end-134,end-127,end-113,end-106})out.push_back({{width+12,.055f,z},{.10f,.025f,.10f},{1,.68f,.08f}});
    return out;
}
glm::vec3 fleetStand(std::size_t slot){
    static const glm::vec3 stands[]={{160,0,22},{160,0,147},{185,0,287},{160,0,447},{160,0,547},{185,0,383}};
    return stands[slot%6];
}
bool hangarExitLane(double x,double z){
    if(x<40||x>245)return false;
    static const double halfSpan[]={26,26,43,10,10,29};
    for(int i=0;i<6;++i)if(std::abs(z-fleetStand(i).z)<=halfSpan[i])return true;
    return false;
}
std::vector<RegionBox> fleetHangars(const AirportDefinition& a){
    std::vector<RegionBox> walls=transportHangar(a);
    const glm::dvec3 origin(a.centre.x,a.elevation,a.centre.y);
    for(std::size_t i=1;i<6;++i){const auto c=glm::dvec3(fleetStand(i));const double x=i==5?45:i==2?58:i<3?30:20,z=i==5?34:i==2?55:i<3?29:18,h=i==5?26:i==2?33:i<3?20:9;
        for(const auto b:std::vector<RegionBox>{{c+glm::dvec3(0,h*.5,-z),{x,h*.5,.35}},{c+glm::dvec3(0,h*.5,z),{x,h*.5,.35}},{c+glm::dvec3(x,h*.5,0),{.35,h*.5,z}},{c+glm::dvec3(0,h+.3,0),{x+.5,.3,z+.5}}})walls.push_back({origin+b.centre,b.half});
    }
    return walls;
}
bool regionRunway(const AirportDefinition& a,double x,double z) {
    return std::abs(x-a.centre.x)<=a.halfWidth && std::abs(z-a.centre.y)<=a.halfLength;
}
bool regionPavement(const AirportDefinition& a,double x,double z) {
    x-=a.centre.x;z-=a.centre.y;
    return (x>=23&&x<=400&&z>=-420&&z<=620) ||
           (x>=72&&x<=100&&std::abs(z)<=a.halfLength-90) ||
           (x>=a.halfWidth&&x<=100&&std::abs(z-(a.halfLength-120))<=22);
}
float airportFlatten(float x,float z,float h) {
    for(const auto& a:regionAirports()) {
        const bool remote=std::abs(a.centre.x)>12000;
        // The outer lattice is coarser: the entire triangle supporting runway
        // edges must be on the platform even at the reduced terrain setting.
        const float shoulder=remote?1600.f:430.f;
        const float dx=(x-static_cast<float>(a.centre.x))/shoulder;
        const float dz=(z-static_cast<float>(a.centre.y))/static_cast<float>(a.halfLength+(remote?1500:200));
        float d=std::max(std::abs(dx),std::abs(dz));
        if(a.elevation>1000){
            const float angle=std::atan2(dz,dx);
            d=std::sqrt(dx*dx+dz*dz)*(1+.07f*std::sin(angle*5)+.035f*std::cos(angle*9));
        }
        const float t=std::clamp((d-1.f)/(a.elevation>1000?.22f:remote?.65f:.4f),0.f,1.f);
        h=glm::mix(static_cast<float>(a.elevation),h,t*t*(3-2*t));
    }
    return h;
}
std::vector<glm::vec2> regionHighway() {
    return {{340,320},{900,500},{1800,0},{3000,-800},{static_cast<float>(riverCentre(-2200)-1200),-2200},{static_cast<float>(riverCentre(-2200)+1200),-2200},
            {5700,-2800},{7000,-3800},{8200,-4800},{9400,-5700},{10320,-6580}};
}
}

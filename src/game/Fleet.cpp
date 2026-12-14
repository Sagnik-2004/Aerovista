#include "game/Fleet.hpp"
#include <stdexcept>
#include <algorithm>
namespace av {
const std::array<FleetAircraft,6>& aircraftFleet(){
    static const std::array<FleetAircraft,6> fleet={{{"b738","Boeing 737-800 / twin jet","assets/models/b738/exterior.glb","assets/models/b738/cockpit.glb",2,true,{1,1,1},-.51f,1.28f,-17.18f},
        {"b752","Boeing 757-200 / twin jet","assets/models/b757/aircraft.glb","assets/models/b757/cockpit.glb",2,true,{1.08f,1.30f,1.20f},-.509259f,.884615f,-17.166667f,{-1.65963f,-.015385f,-15.433333f}},
        {"b744","Etihad Airbus A380 / four-engine widebody","assets/models/etihad/aircraft.glb","assets/models/b757/cockpit.glb",4,true,{2.275f,2.f,1.844f},-.334066f,.5f,-17.5705f,{-1.17978f,-.38f,-16.404555f}},
        {"trainer","Cessna 182 Skylane / fixed gear","assets/models/c182/aircraft.glb","assets/models/c182/aircraft.glb",1,false,{1.264f,1.18f,1.2f},-.21435f,.374613f,-.063219f,{-.50f,-.2f,.13f},false,true},
        {"sport","MiG-29 / twin-engine fighter","assets/models/mig29/aircraft.glb","assets/models/mig29/aircraft.glb",2,true,{.4f,.7f,.45f},0,1.545615f,-7.083135f,{-1.592654f,.285493f,-6.538638f},false,false},
        {"beluga","Airbus Beluga / heavy cargo","assets/models/beluga/aircraft.glb","assets/models/b757/cockpit.glb",2,true,{1.28f,5.2f/3.034f,1.414f},-.43f,-.058f,-17.68f,{-1.798828f,-.962712f,-14.497878f},true,false}}};return fleet;
}
int fleetIndex(const std::string& id){if(id=="c182")return 3;if(id=="mig29"||id=="mig-29")return 4;if(id=="a380")return 2;if(id=="a320"||id=="b757")return 1;for(std::size_t i=0;i<aircraftFleet().size();++i)if(id==aircraftFleet()[i].id)return static_cast<int>(i);throw std::invalid_argument("Aircraft must be b738, b752, a380, c182, mig29 or beluga (legacy aliases are supported)");}
FlightParameters fleetParameters(int index,const std::filesystem::path& root){
    auto p=FlightParameters::load(root/(aircraftFleet().at(index).jet?"config/b738.ini":"config/flight.ini"));
    p.bodyScale=aircraftFleet()[index].scale;p.engines=aircraftFleet()[index].engines;
    if(index==1){p.mass=85000;p.area=185;p.span=37.76;p.chord=5;p.jetThrust=350000;p.inertia*=2.2;}
    if(index==2){p.mass=235000;p.area=541;p.span=79.55;p.chord=8.4;p.jetThrust=950000;p.inertia*=12.;p.spawnSpeed=135;}
    if(index==3){p.mass=1200;p.powerWatts=172000;p.staticThrust=3000;p.fixedGear=true;p.customWheels=true;p.wheelsMetres={glm::dvec3(-1.37,-1.285,.13),{1.37,-1.285,.13},{0,-1.285,-1.52}};}
    if(index==4){p.fighter=true;p.mass=11500;p.area=38;p.span=11.14;p.chord=3.3;p.jetThrust=200000;p.inertia={85000,180000,65000};p.cl0=.12;p.cd0=.014;p.clAlpha=3.8;p.pitchStability=.8;p.pitchDamping=28;p.elevatorPower=.19;p.aileronPower=.04;p.rollDamping=1.3;p.rudderPower=.028;p.yawDamping=1.25;p.adverseYaw=.005;p.servoSeconds=.40;p.spawnSpeed=125;p.spawnAltitude=2000;p.customWheels=true;p.wheelsMetres={glm::dvec3(-1.61,-2.10,2.15),{1.61,-2.10,2.15},{0,-2.10,-1.45}};}
    if(index==5){p.mass=115000;p.area=260;p.span=45.15;p.chord=6;p.jetThrust=520000;p.inertia*=4.;p.spawnSpeed=125;p.customWheels=true;p.wheelsMetres={glm::dvec3(-3.8,-5.175,1.8),{3.8,-5.175,1.8},{0,-5.175,-21}};}
    p.validate();return p;
}
Transform fleetPose(int index,int airport){const auto& a=regionAirports().at(airport);const auto& f=aircraftFleet().at(index);Transform t;t.scale=f.scale;t.rotation=glm::angleAxis(glm::half_pi<float>(),glm::vec3(0,1,0));
    t.position=glm::vec3(a.centre.x,a.elevation,a.centre.y)+fleetStand(index)+glm::vec3(0,(f.jet?3.034f:1.11f)*f.scale.y,0);return t;
}
int terminalFleetIndex(int airport,int gate){return (airport+gate)%3?1:0;}
Transform terminalStandPose(int airport,int gate){
    const auto& a=regionAirports().at(airport);const auto style=airportStyle(airport);
    const float z=-210-style.terminalLength*.7f+gate*(style.terminalLength*1.4f/std::max(1,style.gates-1));
    Transform t;t.scale=aircraftFleet()[terminalFleetIndex(airport,gate)].scale;t.position={a.centre.x+190,a.elevation+3.034*t.scale.y,a.centre.y+z};
    // All apron aircraft face west toward the taxiway/runway, matching hangars.
    t.rotation=glm::angleAxis(glm::half_pi<float>(),glm::vec3(0,1,0));return t;
}
glm::mat4 fleetModelTransform(int index){
    // Newly rigged assets use physical metres, so rotations never shear under
    // the separate nonuniform scale used by the flight-contact model.
    if(index!=0)return glm::scale(glm::mat4(1),glm::vec3(1)/aircraftFleet()[index].scale);
    return glm::mat4(1);
}
glm::vec3 fleetCockpitEye(int index){
    if(index==1||index==2||index==5)return glm::vec3(0);
    if(index==3||index==4){const auto& f=aircraftFleet()[index];return glm::vec3(f.eyeX,f.eyeY,f.eyeZ)*f.scale;} // supplied interior is seat-centred
    const auto& type=aircraftFleet()[index];return {type.eyeX,type.eyeY,type.eyeZ};
}
}

namespace av {std::array<glm::vec3,4> fleetExhausts(int index){
    std::array<glm::vec3,4> p={glm::vec3(-5.2,-1.3,-1.8),{5.2,-1.3,-1.8},{-10.2,-1.3,1.2},{10.2,-1.3,1.2}};
    if(index==1)p={glm::vec3(-6.8,-1.5,-1.2),{6.8,-1.5,-1.2},{0,0,0},{0,0,0}};
    if(index==2)p={glm::vec3(-14.9,-2.8,-5.2),{14.9,-2.8,-5.2},{-25.64,-1.94,2.5},{25.64,-1.94,2.5}};
    if(index==3)p={glm::vec3(.5,-.45,-1.6),{0,0,0},{0,0,0},{0,0,0}};
    if(index==4)p={glm::vec3(-.79,-.4,7.5),{.79,-.4,7.5},{0,0,0},{0,0,0}};
    if(index==5)p={glm::vec3(-7.95,-2.55,-5.2),{7.95,-2.55,-5.2},{0,0,0},{0,0,0}};
    if(index!=0)for(auto& v:p)v/=aircraftFleet()[index].scale;
    return p;
}}

namespace av {
std::vector<AirportBridgePart> terminalBoardingBridge(int airport,int gate){
    const auto plane=terminalStandPose(airport,gate);const auto& f=aircraftFleet()[terminalFleetIndex(airport,gate)];
    const auto sill=plane.position+plane.rotation*(f.door*plane.scale);
    // Apron aircraft face the runway: route around the wingtip, then approach
    // the forward door from its port side. The narrow boot stops at the skin.
    const glm::dvec3 dock(sill.x,sill.y,sill.z+.10f),elbow(sill.x,sill.y,plane.position.z+25),entry(regionAirports()[airport].centre.x+233.4,sill.y,elbow.z);
    std::vector<AirportBridgePart> out;
    const auto add=[&](glm::dvec3 p,glm::dvec3 half,bool glass=false){out.push_back({{p,half},glass});};
    const auto corridor=[&](glm::dvec3 a,glm::dvec3 b,double width){const auto c=(a+b)*.5;const auto delta=glm::abs(b-a)*.5;const bool alongX=delta.x>delta.z;const auto half=alongX?glm::dvec3(delta.x,.12,width):glm::dvec3(width,.12,delta.z);
        add(c-glm::dvec3(0,.12,0),half);add(c+glm::dvec3(0,2.45,0),{half.x,.10,half.z});
        for(double side:{-1.,1.}){auto wall=c+glm::dvec3(0,1.2,0);wall[alongX?2:0]+=side*width;auto size=half;size.y=1.1;size[alongX?2:0]=.035;add(wall,size,true);}
    };
    corridor(entry,elbow,1.10);const auto approach=glm::dvec3(dock.x,dock.y,dock.z+2.2);corridor(elbow,approach,1.10);corridor(approach,dock,.38);
    const auto& a=regionAirports()[airport];for(auto p:{elbow,(entry+elbow)*.5}){const double h=(p.y-a.elevation)*.5;add({p.x,a.elevation+h,p.z},{.18,h,.18});}
    return out;
}
}

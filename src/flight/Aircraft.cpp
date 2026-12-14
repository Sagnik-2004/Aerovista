#include "flight/Aircraft.hpp"
#include <glm/gtc/constants.hpp>
#include <cmath>
#include <algorithm>
namespace av {
NodeId Aircraft::pivot(const std::string& name,NodeId parent,glm::vec3 p) {Transform t;t.position=p;return scene_.add(name,parent,t);}
void Aircraft::part(const std::string& name,NodeId parent,Shape shape,glm::vec3 p,glm::vec3 scale,glm::vec3 colour,glm::vec3 euler,int visibility) {
    Transform t;t.position=p;t.scale=scale;t.rotation=glm::quat(euler);visuals_.push_back({scene_.add(name,parent,t),shape,colour,visibility});
}
Aircraft::Aircraft() {
    root_=scene_.add("aircraft");
    const glm::vec3 ivory{.78f,.81f,.80f},navy{.015f,.045f,.085f},teal{.015f,.35f,.36f},orange{.9f,.23f,.035f},rubber{.017f,.022f,.028f},metal{.28f,.33f,.37f};
    part("fuselage",root_,Shape::Sphere,{0,.05f,-.1f},{.56f,.52f,2.65f},ivory,{},1);
    part("tail_boom",root_,Shape::Sphere,{0,.03f,1.75f},{.3f,.28f,1.5f},ivory,{},1);
    part("cowling",root_,Shape::Sphere,{0,.1f,-2.45f},{.47f,.43f,.51f},orange,{},1);
    part("canopy",root_,Shape::Sphere,{0,.57f,-.5f},{.44f,.46f,1.04f},navy,{},1);
    part("canopy_roof",root_,Shape::Box,{0,.95f,-.26f},{.025f,.024f,.65f},ivory,{},1);
    const auto left=pivot("wing.left",root_,{0,-.08f,0}),right=pivot("wing.right",root_,{0,-.08f,0});
    part("wing.left.mesh",left,Shape::WingLeft,{0,0,0},{1,1,1},ivory);
    part("wing.right.mesh",right,Shape::Wing,{0,0,0},{1,1,1},ivory);
    for(float side:{-1.f,1.f}) {
        const std::string name=side<0?"left":"right";const auto wing=side<0?left:right;
        part("wing."+name+".stripe",wing,Shape::Box,{side*3.7f,.1f,.24f},{.45f,.035f,.37f},teal);
        part("wing."+name+".light",wing,Shape::Box,{side*4.346f,.055f,.22f},{.007f,.015f,.06f},{.04f,.045f,.05f});
        const auto a=pivot("aileron."+name,wing,{side*3.05f,.1f,.69f});
        part("aileron."+name+".mesh",a,Shape::Box,{0,0,.15f},{.9f,.045f,.15f},teal);
        const auto f=pivot("flap."+name,wing,{side*1.35f,.1f,.87f});
        part("flap."+name+".mesh",f,Shape::Box,{0,0,.15f},{.68f,.045f,.15f},ivory);
        const auto g=pivot("gear."+name,root_,{side*.88f,-.1f,.3f});
        part("gear."+name+".strut",g,Shape::Box,{side*.12f,-.35f,0},{.055f,.35f,.055f},metal);
        part("gear."+name+".wheel",g,Shape::Cylinder,{side*.17f,-.71f,0},{.285f,.11f,.285f},rubber,{0,0,glm::half_pi<float>()});
        part("gear."+name+".hub",g,Shape::Cylinder,{side*.29f,-.71f,0},{.12f,.015f,.12f},metal,{0,0,glm::half_pi<float>()});
        if(side<0){aileronL_=a;flapL_=f;gearL_=g;}else{aileronR_=a;flapR_=f;gearR_=g;}
    }
    gearN_=pivot("gear.nose",root_,{0,-.1f,-1.9f});
    part("gear.nose.strut",gearN_,Shape::Box,{0,-.35f,0},{.045f,.35f,.045f},metal);
    noseSteer_=pivot("gear.nose.steering",gearN_,{0,0,0});
    part("gear.nose.wheel",noseSteer_,Shape::Cylinder,{0,-.755f,0},{.24f,.075f,.24f},rubber,{0,0,glm::half_pi<float>()});
    const auto tail=pivot("tail",root_,{0,.19f,2.2f});
    part("tail.left",tail,Shape::WingLeft,{0,0,0},{.39f,.63f,.58f},teal);
    part("tail.right",tail,Shape::Wing,{0,0,0},{.39f,.63f,.58f},teal);
    elevator_=pivot("elevator",tail,{0,.06f,.59f});
    part("elevator.mesh",elevator_,Shape::Box,{0,0,.14f},{1.30f,.045f,.14f},teal);
    part("fin",root_,Shape::Fin,{0,.24f,2.06f},{1,1,1},teal);
    rudder_=pivot("rudder",root_,{0,.4f,2.88f});
    part("rudder.mesh",rudder_,Shape::Box,{0,.48f,.10f},{.065f,.48f,.10f},orange);
    propeller_=pivot("propeller",root_,{0,.1f,-2.98f});
    part("propeller.spinner",propeller_,Shape::Sphere,{0,0,0},{.18f,.18f,.32f},metal);
    part("propeller.blade",propeller_,Shape::Box,{0,0,0},{.075f,1.05f,.035f},rubber);
    part("propeller.tip_top",propeller_,Shape::Box,{0,.89f,-.002f},{.08f,.15f,.038f},orange);
    part("propeller.tip_bottom",propeller_,Shape::Box,{0,-.89f,-.002f},{.08f,.15f,.038f},orange);
    anchor_=pivot("camera.cockpit",root_,{0,.72f,-.50f});
    const auto cockpit=pivot("cockpit",root_,{0,0,0});
    part("cockpit.dashboard",cockpit,Shape::Box,{0,.40f,-1.06f},{.48f,.17f,.11f},navy,{},2);
    part("cockpit.coaming",cockpit,Shape::Box,{0,.59f,-1.04f},{.50f,.025f,.15f},rubber,{},2);
    part("cockpit.instrument_left",cockpit,Shape::Box,{-.22f,.43f,-.94f},{.13f,.09f,.012f},teal,{},2);
    part("cockpit.instrument_right",cockpit,Shape::Box,{.18f,.43f,-.94f},{.12f,.09f,.012f},metal,{},2);
    part("cockpit.frame_left",cockpit,Shape::Box,{-.47f,.81f,-1.03f},{.025f,.25f,.025f},ivory,{.20f,0,-.2f},2);
    part("cockpit.frame_right",cockpit,Shape::Box,{.47f,.81f,-1.03f},{.025f,.25f,.025f},ivory,{.20f,0,.2f},2);
    reset();
}
void Aircraft::setPose(const Transform& pose){current_.pose=pose;current_.pose.rotation=glm::normalize(pose.rotation);previous_=current_;prepareRender(1);}
void Aircraft::reset(){current_={};current_.pose.position={0,1.12f,0};previous_=current_;propellerRunning=true;gearUp=false;flapDetent=0;selectedNode=root_;prepareRender(1);}
void Aircraft::fixedUpdate(double delta,const PoseCommands& c){
    previous_=current_;const float dt=static_cast<float>(delta);
    current_.pose.rotate({1,0,0},glm::radians(35.f)*c.pitch*dt,worldSpaceRotation);
    current_.pose.rotate({0,1,0},-glm::radians(35.f)*c.yaw*dt,worldSpaceRotation);
    current_.pose.rotate({0,0,-1},glm::radians(45.f)*c.roll*dt,worldSpaceRotation);
    current_.pose.position.y=std::clamp(current_.pose.position.y+c.height*4.f*dt,1.12f,3000.f);
    animateParts(delta,c,propellerRunning?1.:0.);
}
void Aircraft::animateParts(double delta,const PoseCommands& c,double propellerPower){
    const float dt=static_cast<float>(delta);
    current_.propellerTime+=delta*propellerPower;
    const float blend=1.f-std::exp(-10.f*dt);
    current_.aileron=glm::mix(current_.aileron,c.roll*glm::radians(18.f),blend);
    current_.elevator=glm::mix(current_.elevator,-c.pitch*glm::radians(20.f),blend);
    current_.rudder=glm::mix(current_.rudder,c.yaw*glm::radians(20.f),blend);
    current_.gear=glm::mix(current_.gear,gearUp?1.f:0.f,1.f-std::exp(-2.5f*dt));
    current_.flaps=glm::mix(current_.flaps,glm::radians(static_cast<float>(flapDetent)*15.f),1.f-std::exp(-4.f*dt));
}
void Aircraft::fixedFlightUpdate(double dt,const Transform& pose,const PoseCommands& surfaces,float power){
    previous_=current_;current_.pose=pose;
    animateParts(dt,surfaces,power);
}
void Aircraft::resetFlightPose(const Transform& pose,bool gearDown){
    reset();gearUp=!gearDown;current_.gear=gearDown?0:1;current_.pose=pose;previous_=current_;prepareRender(1);
}

void Aircraft::applyGroundVisuals(const AircraftSystems& s){
    current_.gear=static_cast<float>(1-s.gear);current_.flaps=glm::radians(static_cast<float>(30*s.flaps));current_.steering=glm::radians(static_cast<float>(s.steeringDeg));current_.wheelAngle=s.wheelAngle;
}
AircraftVisualState Aircraft::visualState()const{
    const float a=renderAlpha_;auto mix=[&](float x,float y){return glm::mix(x,y,a);};
    AircraftVisualState s;s.propeller=static_cast<float>(std::fmod((previous_.propellerTime+(current_.propellerTime-previous_.propellerTime)*a)*12,glm::two_pi<double>()));s.aileron=mix(previous_.aileron,current_.aileron);s.elevator=mix(previous_.elevator,current_.elevator);s.rudder=mix(previous_.rudder,current_.rudder);s.gear=mix(previous_.gear,current_.gear);s.flaps=mix(previous_.flaps,current_.flaps);s.steering=mix(previous_.steering,current_.steering);s.wheel=static_cast<float>(previous_.wheelAngle+std::remainder(current_.wheelAngle-previous_.wheelAngle,glm::two_pi<double>())*a);return s;
}
void Aircraft::prepareRender(float alpha){
    renderAlpha_=std::clamp(alpha,0.f,1.f);
    alpha=std::clamp(alpha,0.f,1.f);rendered_=interpolate(previous_.pose,current_.pose,alpha);scene_.node(root_).local=rendered_;
    auto angle=[&](NodeId id,float value,glm::vec3 axis){scene_.node(id).local.rotation=glm::angleAxis(value,axis);};
    const auto mix=[&](float a,float b){return glm::mix(a,b,alpha);};
    const double time=previous_.propellerTime+(current_.propellerTime-previous_.propellerTime)*alpha;
    angle(propeller_,static_cast<float>(std::fmod(time*12.0,glm::two_pi<double>())),{0,0,1});
    const float a=mix(previous_.aileron,current_.aileron),g=mix(previous_.gear,current_.gear),f=mix(previous_.flaps,current_.flaps);
    angle(aileronL_,a,{1,0,0});angle(aileronR_,-a,{1,0,0});angle(elevator_,mix(previous_.elevator,current_.elevator),{1,0,0});angle(rudder_,mix(previous_.rudder,current_.rudder),{0,1,0});
    angle(gearL_,g*glm::radians(78.f),{0,0,1});angle(gearR_,-g*glm::radians(78.f),{0,0,1});angle(gearN_,-g*glm::radians(80.f),{1,0,0});
    angle(noseSteer_,-mix(previous_.steering,current_.steering),{0,1,0});
    const float wheel=static_cast<float>(previous_.wheelAngle+std::remainder(current_.wheelAngle-previous_.wheelAngle,glm::two_pi<double>())*alpha);
    for(const char* name:{"gear.left.wheel","gear.right.wheel","gear.nose.wheel"})scene_.node(scene_.find(name)).local.rotation=glm::angleAxis(-wheel,glm::vec3(1,0,0))*glm::angleAxis(glm::half_pi<float>(),glm::vec3(0,0,1));
    angle(flapL_,f,{1,0,0});angle(flapR_,f,{1,0,0});scene_.updateWorld();
}
Transform Aircraft::cockpitAnchor()const{Transform t;t.position=scene_.worldPosition(anchor_);t.rotation=scene_.node(anchor_).worldRotation;return t;}
glm::mat4 Aircraft::selectedFrame()const{const auto& n=scene_.node(selectedNode);return glm::translate(glm::mat4(1),glm::vec3(n.world[3]))*glm::mat4_cast(n.worldRotation);}
}

#include "game/CameraRig.hpp"
#include "world/Surface.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace av {
CameraMode parseCameraMode(const std::string& name){
    if(name=="cockpit")return CameraMode::Cockpit;
    if(name=="chase")return CameraMode::Chase;
    if(name=="orbit")return CameraMode::Orbit;
    if(name=="window")return CameraMode::WindowSeat;
    if(name=="hud")return CameraMode::Hud;
    throw std::invalid_argument("Camera must be cockpit, chase, orbit, hud or window");
}
const char* cameraName(CameraMode mode){switch(mode){case CameraMode::Cockpit:return "Cockpit";case CameraMode::Chase:return "Chase";case CameraMode::Orbit:return "Orbit";case CameraMode::Hud:return "Forward HUD";case CameraMode::WindowSeat:return "Wing window seat";}return "Unknown";}
void CameraRig::setMode(CameraMode mode){if(mode_!=mode){mode_=mode;lookYaw=lookPitch=0;crashFov_=0;snap_=true;}}
void CameraRig::resetView(){orbitYaw=38;orbitPitch=19;orbitDistance=15;chaseYaw=0;chasePitch=15;chaseDistance=12;lookYaw=lookPitch=0;crashFov_=0;snap_=true;}
void CameraRig::turn(float x,float y){
    if(mode_==CameraMode::Orbit){orbitYaw=std::remainder(orbitYaw+x,360.f);orbitPitch=std::clamp(orbitPitch+y,5.f,80.f);}
    else if(mode_==CameraMode::Chase){chaseYaw=std::clamp(chaseYaw+x,-120.f,120.f);chasePitch=std::clamp(chasePitch+y,5.f,65.f);}
    else{lookYaw=std::clamp(lookYaw+x,mode_==CameraMode::WindowSeat?-45.f:-110.f,mode_==CameraMode::WindowSeat?45.f:110.f);lookPitch=std::clamp(lookPitch+y,-55.f,65.f);}
}
void CameraRig::zoom(float amount){if(mode_==CameraMode::Orbit)orbitDistance=std::clamp(orbitDistance+amount,6.f,100000.f);else if(mode_==CameraMode::Chase)chaseDistance=std::clamp(chaseDistance+amount,6.f,180.f);}
void CameraRig::update(float dt,const Transform& aircraft,const Transform& anchor,bool snap){
    walking_=false;crashFov_=0;
    const auto rotation=glm::normalize(glm::dquat(aircraft.rotation));
    if(mode_==CameraMode::Orbit){
        const float yaw=glm::radians(orbitYaw),pitch=glm::radians(orbitPitch);target_=glm::dvec3(aircraft.position);
        eye_=target_+static_cast<double>(orbitDistance)*glm::dvec3(std::sin(yaw)*std::cos(pitch),std::sin(pitch),-std::cos(yaw)*std::cos(pitch));
        eye_.y=std::max(.25,eye_.y);up_={0,1,0};
    }else if(mode_==CameraMode::Chase){
        const float yaw=glm::radians(chaseYaw),pitch=glm::radians(chasePitch);
        auto desired=glm::dvec3(aircraft.position)+rotation*(static_cast<double>(chaseDistance)*glm::dvec3(std::sin(yaw)*std::cos(pitch),std::sin(pitch),std::cos(yaw)*std::cos(pitch)));
        const auto target=glm::dvec3(aircraft.position)+rotation*glm::dvec3(0,.25f,-2.f);desired.y=std::max(.25,desired.y);
        const float blend=snap||snap_?1.f:1.f-std::exp(-8.f*std::clamp(dt,0.f,.25f));
        eye_=glm::mix(eye_,desired,static_cast<double>(blend));target_=glm::mix(target_,target,static_cast<double>(blend));
        const auto smoothedUp=glm::mix(up_,rotation*glm::dvec3(0,1,0),static_cast<double>(blend));
        up_=glm::length(smoothedUp)>.01?glm::normalize(smoothedUp):rotation*glm::dvec3(0,1,0);
    }else if(mode_==CameraMode::WindowSeat){
        const glm::dvec3 seat=(jet_?glm::dvec3(-1.72,1.05,-1.4):glm::dvec3(-.48,.75,-.25))*glm::dvec3(airframeScale_);
        const auto look=glm::normalize(rotation*glm::angleAxis(glm::radians(lookYaw+112.),glm::dvec3(0,1,0))*glm::angleAxis(glm::radians(lookPitch-13.),glm::dvec3(1,0,0)));
        eye_=glm::dvec3(aircraft.position)+rotation*seat;target_=eye_+look*glm::dvec3(0,0,-1);up_=rotation*glm::dvec3(0,1,0);
    }else{
        const auto look=glm::normalize(glm::dquat(anchor.rotation)*glm::angleAxis(glm::radians(static_cast<double>(lookYaw)),glm::dvec3(0,1,0))*glm::angleAxis(glm::radians(static_cast<double>(lookPitch+(mode_==CameraMode::Cockpit?cockpitPitch:0))),glm::dvec3(1,0,0)));
        eye_=glm::dvec3(anchor.position);target_=eye_+look*glm::dvec3(0,0,-1);up_=look*glm::dvec3(0,1,0);
    }
    const glm::dvec3 direction=glm::normalize(target_-eye_);
    if(glm::length(glm::cross(direction,up_))<.001f)up_=std::abs(direction.y)<.95f?glm::dvec3(0,1,0):glm::dvec3(1,0,0);
    up_=glm::normalize(up_);snap_=false;
}
void CameraRig::walkingView(glm::vec3 eye,glm::vec3 direction){
    walking_=true;eye_=glm::dvec3(eye);target_=eye_+glm::dvec3(direction);up_={0,1,0};
}
void CameraRig::beginCrashView(glm::vec3 wreck,float interiorDistance){
    const bool external=walking_||mode_==CameraMode::Orbit||mode_==CameraMode::Chase;
    crashFov_=walking_?65.f:external&&mode_==CameraMode::Chase?58.f:47.f;
    const auto offset=external?eye_-(glm::dvec3(wreck)+glm::dvec3(0,2,0)):eye_-target_;
    const float previous=walking_?static_cast<float>(glm::length(offset)):mode_==CameraMode::Orbit?orbitDistance:chaseDistance;
    // Pull back once, by eight percent. Growing smoke and scattered debris
    // must never overwrite the user's wheel zoom during the aftermath.
    orbitDistance=std::clamp((external?previous:interiorDistance)*1.08f,6.f,100000.f);
    if(glm::length(offset)>.001){
        orbitYaw=glm::degrees(std::atan2(static_cast<float>(offset.x),-static_cast<float>(offset.z)));
        orbitPitch=std::clamp(glm::degrees(std::asin(static_cast<float>(offset.y/glm::length(offset)))),5.f,80.f);
    }
    mode_=CameraMode::Orbit;walking_=false;lookYaw=lookPitch=0;snap_=!external;
}
void CameraRig::crashView(glm::vec3 wreck,float dt,const SurfaceWorld& world){
    mode_=CameraMode::Orbit;walking_=false;
    const glm::dvec3 focus=glm::dvec3(wreck)+glm::dvec3(0,2,0);
    const auto clip=[&](glm::dvec3 eye){
        ObstacleHit hit;const double distance=glm::length(eye-focus);
        if(world.trace(focus,eye,.35,hit)&&distance>.001)eye=glm::mix(focus,eye,std::max(0.,hit.fraction-.4/distance));
        auto previous=focus;
        for(int i=1;i<=48;++i){const auto p=glm::mix(focus,eye,i/48.);const auto floor=world.sample(p.x,p.z);if(floor.valid&&p.y<floor.height+.6)return previous;previous=p;}
        return eye;
    };
    const double yaw=glm::radians(static_cast<double>(orbitYaw)),pitch=glm::radians(static_cast<double>(orbitPitch));
    const auto desired=clip(focus+static_cast<double>(orbitDistance)*glm::dvec3(std::sin(yaw)*std::cos(pitch),std::sin(pitch),-std::cos(yaw)*std::cos(pitch)));
    const double blend=snap_?1:1-std::exp(-7*std::clamp(static_cast<double>(dt),0.,.1));
    eye_=clip(glm::mix(eye_,desired,blend));
    target_=focus;up_={0,1,0};snap_=false;
}
void CameraRig::thirdPersonView(glm::vec3 feet,glm::vec3 direction,float dt,const SurfaceWorld& world,const Transform* aircraft){
    const glm::dvec3 focus=glm::dvec3(feet)+glm::dvec3(0,1.35,0);
    const auto forward=glm::normalize(glm::dvec3(direction));
    const auto right=glm::normalize(glm::cross(forward,glm::dvec3(0,1,0)));
    auto desired=focus-forward*5.2+right*.55+glm::dvec3(0,.85,0);
    const auto inverseAircraft=aircraft?glm::inverse(aircraft->matrix()):glm::mat4(1);
    auto clip=[&](glm::dvec3 end){
        auto last=focus;
        for(int i=1;i<=40;++i){
            const auto p=glm::mix(focus,end,i/40.);
            const auto floor=world.sample(p.x,p.z,p.y);
            if(aircraft){const auto local=glm::vec3(inverseAircraft*glm::vec4(glm::vec3(p),1));
                // The tapered nose is narrower than the centre fuselage. A
                // full-width box incorrectly contains the stairs platform and
                // collapses the third-person camera onto the pilot at L1.
                const float taper=std::sqrt(std::clamp((local.z+20.f)/std::max(.5f,airframeDoor_.z+20.f),0.f,8.f));
                const float radius=jet_?std::min(2.1f,std::abs(airframeDoor_.x)*taper):.92f;
                if(std::abs(local.x)<radius&&std::abs(local.y)<(jet_?2.05f:1.f)&&std::abs(local.z)<(jet_?19.5f:3.4f))return last;
            }
            if(world.obstacle(last,p,.18)||(floor.valid&&p.y<floor.height+.25))return last;
            last=p;
        }
        return end;
    };
    desired=clip(desired);
    if(glm::length(desired-focus)<2)desired=clip(focus+forward*4.5+glm::dvec3(0,1.5,0));
    const double blend=walking_?1-std::exp(-12*std::clamp(static_cast<double>(dt),0.,.25)):1;
    eye_=clip(glm::mix(eye_,desired,blend));target_=focus+forward*.65;up_={0,1,0};walking_=true;
}
glm::mat4 CameraRig::projection(int width,int height)const{
    if(width<=0||height<=0)throw std::invalid_argument("Framebuffer dimensions must be positive");
    const float nearPlane=mode_==CameraMode::WindowSeat?.08f:walking_?.15f:interior()?1.f:mode_==CameraMode::Orbit?std::clamp(orbitDistance*.01f,.1f,20.f):.5f;
    return glm::perspective(glm::radians(walking_?65.f:crashFov_>0?crashFov_:mode_==CameraMode::Orbit?47.f:interior()?65.f:58.f),static_cast<float>(width)/height,nearPlane,180000.f);
}
glm::mat4 CameraRig::viewProjection(int width,int height)const{return projection(width,height)*view();}
glm::mat4 CameraRig::cockpitProjection(int width,int height,glm::vec3 localEye)const{
    if(width<=0||height<=0)throw std::invalid_argument("Invalid cockpit framebuffer");
    const auto look=glm::angleAxis(glm::radians(lookYaw),glm::vec3(0,1,0))*glm::angleAxis(glm::radians(lookPitch+cockpitPitch),glm::vec3(1,0,0));
    const auto direction=look*glm::vec3(0,0,-1),up=look*glm::vec3(0,1,0);
    return glm::perspective(glm::radians(65.f),static_cast<float>(width)/height,.035f,100.f)*glm::lookAt(localEye,localEye+direction,up);
}

}

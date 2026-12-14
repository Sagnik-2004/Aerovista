#pragma once
#include "scene/Transform.hpp"
#include <string>
namespace av {
class SurfaceWorld;
enum class CameraMode{Cockpit,Chase,Orbit,Hud,WindowSeat};
CameraMode parseCameraMode(const std::string& text);
const char* cameraName(CameraMode mode);
class CameraRig{
public:
    void setMode(CameraMode mode);
    CameraMode mode()const{return mode_;}
    void resetView();
    void turn(float horizontal,float vertical);
    void zoom(float amount);
    void update(float dt,const Transform& aircraft,const Transform& cockpit,bool snap=false);
    void walkingView(glm::vec3 eye,glm::vec3 direction);
    void thirdPersonView(glm::vec3 feet,glm::vec3 direction,float dt,const SurfaceWorld& world,const Transform* aircraft=nullptr);
    void beginCrashView(glm::vec3 wreck,float interiorDistance);
    void crashView(glm::vec3 wreck,float dt,const SurfaceWorld& world);
    glm::mat4 viewProjection(int width,int height)const;
    glm::mat4 projection(int width,int height)const;
    glm::dvec3 preciseEye()const{return eye_;}
    glm::mat4 view()const{return glm::mat4(glm::lookAt(eye_,target_,up_));}
    glm::mat4 cockpitProjection(int width,int height,glm::vec3 localEye)const;
    glm::vec3 eye()const{return glm::vec3(eye_);}
    glm::vec3 target()const{return glm::vec3(target_);}
    glm::vec3 up()const{return glm::vec3(up_);}
    bool interior()const{return mode_==CameraMode::Cockpit;}
    bool hidesAircraft()const{return mode_==CameraMode::Hud;}
    void setAirframe(bool jet,glm::vec3 scale,glm::vec3 door={-1.84f,.110152f,-14.57049f}){jet_=jet;airframeScale_=scale;airframeDoor_=door;}
    float orbitYaw=38,orbitPitch=19,orbitDistance=15;
    float chaseYaw=0,chasePitch=15,chaseDistance=12;
    float lookYaw=0,lookPitch=0,cockpitPitch=0;
private:
    bool jet_=true;glm::vec3 airframeScale_{1},airframeDoor_{-1.84f,.110152f,-14.57049f};
    bool walking_=false;CameraMode mode_=CameraMode::Orbit;bool snap_=true;
    float crashFov_=0;
    glm::dvec3 eye_{0,3,-15},target_{0,1,0},up_{0,1,0};
};
}

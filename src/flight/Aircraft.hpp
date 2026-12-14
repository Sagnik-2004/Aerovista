#pragma once
#include "scene/Scene.hpp"
#include "flight/GroundContact.hpp"
#include "render/Shape.hpp"
#include <vector>
namespace av {
class Renderer;
struct PoseCommands {float pitch=0,roll=0,yaw=0,height=0;};
struct AircraftVisualState {float propeller=0,aileron=0,elevator=0,rudder=0,gear=0,flaps=0,steering=0,wheel=0;};
struct VisualPart {NodeId node;Shape shape;glm::vec3 colour;int visibility=3;};
struct AircraftPreviewState {
    Transform pose;
    double propellerTime=0;
    float gear=0,flaps=0,aileron=0,elevator=0,rudder=0;
    double wheelAngle=0;float steering=0;
};
class Aircraft {
public:
    Aircraft();
    void fixedUpdate(double dt,const PoseCommands& commands={});
    void fixedFlightUpdate(double dt,const Transform& pose,const PoseCommands& surfaces,float propellerPower);
    void resetFlightPose(const Transform& pose,bool gearDown=false);
    void applyGroundVisuals(const AircraftSystems& systems);
    float gearFraction()const{return 1-current_.gear;}
    float flapFraction()const{return current_.flaps/glm::radians(30.f);}
    void prepareRender(float alpha);
    AircraftVisualState visualState()const;
    void draw(Renderer& renderer,bool cockpitView) const;
    void reset();
    void setPose(const Transform& pose);
    const Transform& pose() const {return current_.pose;}
    const Transform& renderedPose() const {return rendered_;}
    Transform cockpitAnchor() const;
    const std::vector<VisualPart>& visualParts() const {return visuals_;}
    const Scene& scene() const {return scene_;}
    NodeId root() const {return root_;}
    glm::mat4 selectedFrame() const;
    bool transport=false;
    bool propellerRunning=true,gearUp=false,worldSpaceRotation=false;
    int flapDetent=0;
    NodeId selectedNode=0;
private:
    void animateParts(double dt,const PoseCommands& surfaces,double propellerPower=1);
    NodeId pivot(const std::string& name,NodeId parent,glm::vec3 position);
    void part(const std::string& name,NodeId parent,Shape shape,glm::vec3 position,glm::vec3 scale,glm::vec3 colour,glm::vec3 euler=glm::vec3(0),int visibility=3);
    Scene scene_;std::vector<VisualPart> visuals_;
    NodeId noseSteer_,root_,propeller_,aileronL_,aileronR_,elevator_,rudder_,gearL_,gearR_,gearN_,flapL_,flapR_,anchor_;
    AircraftPreviewState previous_,current_;
    Transform rendered_;float renderAlpha_=1;
};
}

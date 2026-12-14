#include "scene/Scene.hpp"
#include "flight/Aircraft.hpp"
#include "game/CameraRig.hpp"
#include "core/Controls.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
void check(bool c,const char* m){if(!c)throw std::runtime_error(m);}
void near(glm::vec3 a,glm::vec3 b,const char* m,float eps=1e-4f){check(glm::length(a-b)<eps,m);}
void finite(const glm::mat4& m){for(int c=0;c<4;++c)for(int r=0;r<4;++r)check(std::isfinite(m[c][r]),"Non-finite camera matrix");}
template<class F>void rejects(F&& f,const char* m){bool threw=false;try{f();}catch(const std::exception&){threw=true;}check(threw,m);}
}
int main(){
    try{
        av::Scene scene;av::Transform root;root.position={10,2,0};root.scale=glm::vec3(2);root.rotation=glm::angleAxis(glm::half_pi<float>(),glm::vec3(0,1,0));
        const auto parent=scene.add("parent",av::noNode,root);av::Transform local;local.position={1,0,0};const auto child=scene.add("child",parent,local);
        scene.updateWorld();near(scene.worldPosition(child),{10,2,-2},"Parent TRS composition failed");
        rejects([&]{scene.setParent(parent,child);},"Scene cycle was accepted");check(scene.node(parent).parent==av::noNode,"Failed parenting mutated graph");
        const auto later=scene.add("later");scene.node(later).local.position={3,4,5};scene.setParent(child,later);scene.updateWorld();near(scene.worldPosition(child),{4,4,5},"Reparent to later-created node failed");
        rejects([&]{scene.add("child");},"Duplicate node name accepted");
        av::Scene hinges;const auto body=hinges.add("body");av::Transform hinge;hinge.position={2,0,0};const auto pivot=hinges.add("hinge",body,hinge);
        av::Transform tip;tip.position={0,0,1};const auto end=hinges.add("tip",pivot,tip);hinges.node(pivot).local.rotate({1,0,0},glm::half_pi<float>());hinges.updateWorld();
        near(hinges.worldPosition(pivot),{2,0,0},"Pivot moved while rotating");near(hinges.worldPosition(end),{2,-1,0},"Child did not turn around hinge");
        av::Transform localTurn,worldTurn;localTurn.rotation=worldTurn.rotation=glm::angleAxis(glm::half_pi<float>(),glm::vec3(0,1,0));
        localTurn.rotate({1,0,0},glm::half_pi<float>());worldTurn.rotate({1,0,0},glm::half_pi<float>(),true);
        near(localTurn.rotation*glm::vec3(0,0,-1),{0,1,0},"Local quaternion order wrong");near(worldTurn.rotation*glm::vec3(0,0,-1),{-1,0,0},"World quaternion order wrong");
        av::Transform a,b;b.rotation=glm::angleAxis(glm::half_pi<float>(),glm::vec3(0,1,0));b.position={10,0,0};auto half=av::interpolate(a,b,.5f);
        near(half.position,{5,0,0},"Position interpolation failed");check(std::abs(glm::length(half.rotation)-1)<1e-5,"Interpolated quaternion not normalised");
        av::Aircraft aircraft;auto pose=aircraft.pose();pose.position={3,8,7};pose.scale=glm::vec3(1.3f);pose.rotation=glm::quat(glm::radians(glm::vec3(15,60,-45)));aircraft.setPose(pose);
        const auto anchor=aircraft.cockpitAnchor();near(anchor.position,glm::vec3(pose.matrix()*glm::vec4(0,.72f,-.5f,1)),"Cockpit anchor ignores root transform");
        near(anchor.rotation*glm::vec3(0,1,0),pose.rotation*glm::vec3(0,1,0),"Cockpit roll was applied twice");
        const auto gear=aircraft.scene().find("gear.right.wheel");const auto old=aircraft.scene().worldPosition(gear);aircraft.gearUp=true;aircraft.flapDetent=2;
        for(int i=0;i<240;++i)aircraft.fixedUpdate(1./120.);aircraft.prepareRender(1);
        check(glm::length(aircraft.scene().worldPosition(gear)-old)>.4f,"Gear wheel does not follow gear pivot");
        const auto flap=aircraft.scene().node(aircraft.scene().find("flap.left")).local.rotation;
        check(glm::angle(flap)>.4f,"Flap detent does not move local hinge");
        for(int i=0;i<2400;++i)aircraft.fixedUpdate(1./120.,{.3f,.5f,.2f,0});
        check(std::abs(glm::length(aircraft.pose().rotation)-1)<1e-5,"Repeated rotation lost quaternion normalisation");aircraft.prepareRender(1);
        for(auto mode:{av::CameraMode::Cockpit,av::CameraMode::Chase,av::CameraMode::Orbit,av::CameraMode::Hud}){
            av::CameraRig camera;camera.setMode(mode);camera.update(1.f/60,pose,anchor,true);const auto normal=camera.viewProjection(800,600),wide=camera.viewProjection(1600,600);
            finite(normal);finite(wide);check(std::abs(wide[0][0]-.5f*normal[0][0])<1e-5,"Aspect ratio was not updated");
            if(mode==av::CameraMode::Cockpit||mode==av::CameraMode::Hud){near(camera.eye(),anchor.position,"Attached camera offset wrong");near(glm::normalize(camera.target()-camera.eye()),anchor.rotation*glm::vec3(0,0,-1),"Camera forward convention wrong");}
        }
        for(auto euler:{glm::vec3(90,0,0),glm::vec3(0,0,180),glm::vec3(-90,100,90)}){
            pose.rotation=glm::quat(glm::radians(euler));aircraft.setPose(pose);
            for(auto mode:{av::CameraMode::Cockpit,av::CameraMode::Chase,av::CameraMode::Orbit,av::CameraMode::Hud}){av::CameraRig camera;camera.setMode(mode);camera.update(.016f,pose,aircraft.cockpitAnchor(),true);finite(camera.viewProjection(640,360));}
        }
        av::Transform initial;initial.position={0,8,0};av::CameraRig slow,fast;slow.setMode(av::CameraMode::Chase);fast.setMode(av::CameraMode::Chase);
        slow.update(0,initial,initial,true);fast.update(0,initial,initial,true);auto moved=initial;moved.position.x=10;
        for(int i=0;i<30;++i)slow.update(1.f/30,moved,moved);for(int i=0;i<120;++i)fast.update(1.f/120,moved,moved);
        near(slow.eye(),fast.eye(),"Chase damping depends on render rate",.001f);check(slow.eye().x>0&&slow.eye().x<10,"Chase camera overshot");
        const auto file=std::filesystem::temp_directory_path()/("aerovista-controls-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".ini");
        {std::ofstream out(file);out<<"[bindings]\ncamera_orbit=6\nscreenshot=F24\nlook_drag=MOUSE_MIDDLE\n[mouse]\ninvert_y=true\n";}
        auto controls=av::Controls::load(file);av::Input input;input.keyEvent(GLFW_KEY_6,GLFW_PRESS);input.mouseButtonEvent(GLFW_MOUSE_BUTTON_MIDDLE,GLFW_PRESS);
        check(controls.pressed(input,"camera_orbit")&&controls.held(input,"look_drag")&&controls.pressed(input,"look_drag"),"Remapped key/mouse dispatch failed");check(controls.invertLookY,"Invert Y config ignored");input.beginFrame();check(!controls.pressed(input,"look_drag"),"Mouse toggle repeated while held");
        {std::ofstream out(file);out<<"[bindings]\ncamera_cockpit=2\n";}rejects([&]{av::Controls::load(file);},"Duplicate physical key accepted");
        {std::ofstream out(file);out<<"[mouse]\nlook_sensitivity=nan\n";}rejects([&]{av::Controls::load(file);},"NaN mouse sensitivity accepted");
        {std::ofstream out(file);out<<"[bindings]\npause=UNKNOWN_KEY\n";}rejects([&]{av::Controls::load(file);},"Unknown key accepted");std::filesystem::remove(file);
        std::cout<<"PASS: hierarchy, reparent cycles, hinge pivots, local/world quaternion order, interpolation, anchored camera roll, camera aspect/extreme poses, chase damping, configurable input\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}

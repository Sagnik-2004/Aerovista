#include "render/Renderer.hpp"
#include "flight/Aircraft.hpp"
#include "game/Fleet.hpp"
#include "game/BoardingStairs.hpp"
#include "game/CameraRig.hpp"
#include <GLFW/glfw3.h>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
namespace {void check(bool v,const char* m){if(!v)throw std::runtime_error(m);}}
int main(int argc,char** argv){if(argc!=3)return 2;GLFWwindow* window=nullptr;try{
#ifdef GLFW_PLATFORM_NULL
 if(std::getenv("AEROVISTA_HEADLESS"))glfwInitHint(GLFW_PLATFORM,GLFW_PLATFORM_NULL);
#endif
 check(glfwInit(),"GLFW init");if(std::getenv("AEROVISTA_HEADLESS"))glfwWindowHint(GLFW_CONTEXT_CREATION_API,GLFW_OSMESA_CONTEXT_API);
 glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
 constexpr int width=1280,height=720;window=glfwCreateWindow(width,height,"Fleet lighting and exhaust",nullptr,nullptr);check(window,"GL context");glfwMakeContextCurrent(window);check(gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress)),"GLAD");const std::filesystem::path root=argv[1],out=argv[2];std::filesystem::create_directories(out);
 {
  av::Terrain terrain(256,32768);av::SurfaceWorld world(&terrain);av::Renderer renderer(root,terrain,av::Quality::fromName("balanced"));renderer.setRenderScale(1);renderer.setAntialiasing(4);av::Aircraft aircraft;av::RenderFrame frame;frame.hasProjection=true;frame.departureAirport=0;frame.seconds=4;av::TimeOfDay time;av::SmokePool empty(1);
  const auto look=[&](glm::vec3 eye,glm::vec3 target){frame.eye=eye;frame.preciseEye=eye;frame.view=glm::lookAt(eye,target,glm::vec3(0,1,0));frame.projection=glm::perspective(glm::radians(55.f),float(width)/height,.15f,180000.f);frame.viewProjection=frame.projection*frame.view;};
  const auto begin=[&](){renderer.shadowPass(frame,av::ShadowQuality::Off,1,false,aircraft,frame.aircraftVisible,av::fleetModelTransform(frame.fleetIndex),true,-1);renderer.begin(width,height,frame);renderer.terrain();renderer.water();renderer.airport();renderer.scenery();};
  const auto finish=[&](const std::string& name){renderer.finish();renderer.screenshot(out/name,width,height);check(glGetError()==GL_NO_ERROR,"Fleet GL error");};
  for(int f=0;f<6;++f){renderer.configureFleet(f);check(renderer.loadAircraftModel(root/av::aircraftFleet()[f].exterior),"Aircraft asset");frame.fleetIndex=f;frame.aircraft=av::fleetPose(f,0);frame.transport=av::aircraftFleet()[f].jet;frame.aircraftVisible=true;frame.engineOn=false;aircraft.transport=frame.transport;aircraft.resetFlightPose(frame.aircraft,true);aircraft.prepareRender(1);
   const auto physical=glm::translate(glm::mat4(1),frame.aircraft.position)*glm::mat4_cast(frame.aircraft.rotation);
   for(bool night:{false,true}){time.setHour(night?23:14);frame.environment=time.evaluate();const float distance=f==3?12:f==4?18:52;look(physical*glm::vec4(-distance*.27f,distance*.26f,-distance,1),physical*glm::vec4(0,f==5?3:0,0,1));
    const auto stairs=av::fleetBoardingStairs(f,frame.aircraft,world);frame.stairsVisible=av::aircraftFleet()[f].stairs&&stairs.valid;frame.stairsHeight=stairs.height;frame.stairsRoot=stairs.root;
    begin();renderer.importedAircraft(aircraft,av::fleetModelTransform(f),true,-1,-1,false);renderer.boardingVehicle();renderer.transparency(empty,1);finish(std::string(av::aircraftFleet()[f].id)+(night?"-night.png":"-day.png"));
    if(f>=3||night){frame.stairsVisible=false;frame.aircraftVisible=false;const auto& type=av::aircraftFleet()[f];av::CameraRig camera;camera.setMode(av::CameraMode::Cockpit);camera.cockpitPitch=f==3?-8:-10;auto anchor=frame.aircraft;anchor.position+=anchor.rotation*(glm::vec3(type.eyeX,type.eyeY,type.eyeZ)*anchor.scale);camera.update(.016,frame.aircraft,anchor,true);frame.eye=camera.eye();frame.preciseEye=camera.preciseEye();frame.view=camera.view();frame.projection=camera.projection(width,height);frame.viewProjection=frame.projection*frame.view;frame.flightData={145,5200,.06f,.12f};frame.navigationData={75,.7f,90,14000};begin();renderer.transportCockpit(camera.cockpitProjection(width,height,av::fleetCockpitEye(f)),av::fleetCockpitEye(f));finish(std::string(type.id)+(night?"-cockpit-night.png":"-cockpit-day.png"));
     if(f==3&&night){std::vector<unsigned char> before(width*height*3),after(before.size());glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,before.data());frame.flightData={210,12000,-.16f,-.3f};frame.navigationData={145,.9f,175,22000};begin();renderer.transportCockpit(camera.cockpitProjection(width,height,av::fleetCockpitEye(f)),av::fleetCockpitEye(f));finish("c182-live-display-change.png");glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,after.data());std::size_t changed=0;for(std::size_t i=0;i<before.size();++i)changed+=std::abs(int(before[i])-int(after[i]))>8;check(changed>1000,"C182 displays fail to respond to live flight data");}
     frame.aircraftVisible=true;}
   }
  }
  renderer.configureFleet(4);renderer.loadAircraftModel(root/av::aircraftFleet()[4].exterior);frame.fleetIndex=4;frame.aircraft=av::fleetPose(4,0);frame.engineOn=frame.aircraftVisible=true;frame.stairsVisible=false;aircraft.resetFlightPose(frame.aircraft,true);aircraft.prepareRender(1);time.setHour(19.5);frame.environment=time.evaluate();
  const auto physical=glm::translate(glm::mat4(1),frame.aircraft.position)*glm::mat4_cast(frame.aircraft.rotation);look(physical*glm::vec4(-9,3,19,1),physical*glm::vec4(0,0,4,1));
  for(float throttle:{0.f,.3f,.55f,.8f,1.f}){frame.throttle=throttle;av::SmokePool smoke(1024);av::SmokeEmitter emitter;emitter.fighter=emitter.customExhaust=emitter.engineOn=true;emitter.engines=2;emitter.exhaust=av::fleetExhausts(4);emitter.pose=frame.aircraft;emitter.throttle=throttle;av::SmokeSettings settings;
   for(int tick=0;tick<480;++tick)smoke.step(1.f/120,emitter,emitter,settings);begin();renderer.importedAircraft(aircraft,av::fleetModelTransform(4),true,-1,-1,false);renderer.transparency(smoke,1);check(frame.localLights.count>0,"Nozzle glow does not illuminate aircraft");finish("fighter-exhaust-"+std::to_string(int(throttle*100))+".png");}
  frame.engineOn=frame.aircraftVisible=false;frame.fleetIndex=4;time.setHour(14);frame.environment=time.evaluate();look({145,18,-250},{193,5,-281});begin();renderer.transparency(empty,1);finish("separated-terminal-bridges.png");
  look({110,15,400},{185,8,383});begin();renderer.transparency(empty,1);finish("sixth-cargo-hangar.png");
 }
 glfwDestroyWindow(window);glfwTerminate();std::cout<<"PASS: six aircraft day/night exteriors, native and illuminated cockpits, live instruments, five fighter exhaust states, routed jet bridges and sixth cargo hangar\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';if(window)glfwDestroyWindow(window);glfwTerminate();return 1;}}

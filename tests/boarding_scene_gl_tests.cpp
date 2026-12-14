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
 constexpr int width=1280,height=720;window=glfwCreateWindow(width,height,"Boarding and supplied interiors",nullptr,nullptr);check(window,"GL context");glfwMakeContextCurrent(window);check(gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress)),"GLAD");
 const std::filesystem::path root=argv[1],out=argv[2];std::filesystem::create_directories(out);
 {
  av::Terrain terrain(256,32768);av::SurfaceWorld world(&terrain);av::Renderer renderer(root,terrain,av::Quality::fromName("balanced"));renderer.setRenderScale(1);renderer.setAntialiasing(4);av::TimeOfDay clock;clock.setHour(14);av::Aircraft aircraft;aircraft.transport=true;
  av::RenderFrame frame;frame.transport=true;frame.environment=clock.evaluate();frame.hasProjection=true;frame.seconds=3;frame.departureAirport=0;
  const auto worldPass=[&](){renderer.shadowPass(frame,av::ShadowQuality::Off,1,false,aircraft,frame.aircraftVisible,av::fleetModelTransform(frame.fleetIndex),true,-1);renderer.begin(width,height,frame);renderer.terrain();renderer.water();renderer.airport();renderer.scenery();};
  const auto capture=[&](const std::string& name){renderer.finish();renderer.screenshot(out/name,width,height);check(glGetError()==GL_NO_ERROR,"Boarding/cockpit GL error");};
  for(int f=0;f<3;++f){frame.fleetIndex=f;renderer.configureFleet(f);check(renderer.loadAircraftModel(root/av::aircraftFleet()[f].exterior),"Aircraft asset load");frame.aircraft=av::fleetPose(f,0);aircraft.resetFlightPose(frame.aircraft,true);aircraft.prepareRender(1);
   const auto stairs=av::fleetBoardingStairs(f,frame.aircraft,world);check(stairs.valid,"Stairs absent");frame.stairsRoot=stairs.root;frame.stairsHeight=stairs.height;frame.stairsVisible=true;frame.aircraftVisible=true;
   frame.pilotVisible=true;frame.pilotClimbing=true;frame.pilotMovement=1;frame.pilotStride=2;frame.pilotDirection=glm::normalize(stairs.platform()-stairs.bottom());frame.pilotDirection.y=0;frame.pilotDirection=glm::normalize(frame.pilotDirection);
   for(bool platform:{false,true}){auto local=glm::vec3(platform?av::BoardingStairs::doorX-.38f:av::BoardingStairs::lowerX(stairs.height)+av::BoardingStairs::run(stairs.height)*.55f,0,av::BoardingStairs::doorZ);frame.pilotFeet=stairs.point(local);float support=0;check(stairs.surface(frame.pilotFeet,support),"Pilot tread missing");frame.pilotFeet.y=support;frame.pilotSupport={0,0};frame.pilotDuck=platform?1:0;
    const auto right=glm::cross(frame.pilotDirection,glm::vec3(0,1,0));
    for(int foot=0;foot<2;++foot){const auto cycle=av::humanFootCycle(frame.pilotStride+foot*glm::pi<float>(),true);const auto at=frame.pilotFeet+frame.pilotDirection*cycle.x+right*(foot==0?-.11f:.11f);float h=0;if(stairs.surface(at,h))frame.pilotSupport[foot]=std::clamp(h-frame.pilotFeet.y,-.32f,.32f);}
    frame.eye=stairs.point({av::BoardingStairs::doorX-10,stairs.height+2.7f,av::BoardingStairs::doorZ-8});frame.preciseEye=frame.eye;frame.view=glm::lookAt(frame.eye,stairs.point({av::BoardingStairs::topX-1,stairs.height*.75f,av::BoardingStairs::doorZ}),glm::vec3(0,1,0));frame.projection=glm::perspective(glm::radians(55.f),float(width)/height,.15f,180000.f);frame.viewProjection=frame.projection*frame.view;
    worldPass();renderer.importedAircraft(aircraft,av::fleetModelTransform(f),true,-1,-1,false);renderer.boardingVehicle();renderer.pilot();av::SmokePool empty(1);renderer.transparency(empty,1);capture(std::string(av::aircraftFleet()[f].id)+(platform?"-door-platform.png":"-climbing-stairs.png"));
   }
   frame.pilotVisible=false;frame.aircraftVisible=false;frame.stairsVisible=false;
   av::CameraRig camera;camera.setMode(av::CameraMode::Cockpit);camera.cockpitPitch=-10;auto anchor=frame.aircraft;const auto& type=av::aircraftFleet()[f];anchor.position+=anchor.rotation*(glm::vec3(type.eyeX,type.eyeY,type.eyeZ)*anchor.scale);camera.update(.016f,frame.aircraft,anchor,true);
   frame.eye=camera.eye();frame.preciseEye=camera.preciseEye();frame.view=camera.view();frame.projection=camera.projection(width,height);frame.viewProjection=frame.projection*frame.view;worldPass();renderer.transportCockpit(camera.cockpitProjection(width,height,av::fleetCockpitEye(f)),av::fleetCockpitEye(f));capture(std::string(type.id)+"-cockpit-game.png");
  }
 }
 glfwDestroyWindow(window);glfwTerminate();std::cout<<"PASS: three correctly docked active jet stairs with climbing pilot and fleet-selected cockpits render in the complete scene\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';if(window)glfwDestroyWindow(window);glfwTerminate();return 1;}}

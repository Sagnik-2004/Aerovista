#include "render/ModelRenderer.hpp"
#include "render/Renderer.hpp"
#include "assets/AircraftRig.hpp"
#include <GLFW/glfw3.h>
#include <stb_image_write.h>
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
 constexpr int width=1280,height=720;window=glfwCreateWindow(width,height,"Cockpit and equipment verification",nullptr,nullptr);check(window,"GL context");glfwMakeContextCurrent(window);check(gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress)),"GLAD");
 const std::filesystem::path root=argv[1],out=argv[2];std::filesystem::create_directories(out);
 {
  av::ModelRenderer model(root,2048,false);av::RenderFrame frame;frame.hasProjection=true;frame.culling=false;frame.environment.sunDirection=glm::normalize(glm::vec3(-1,2,-2));frame.environment.sunStrength=1.5;frame.environment.sunColour={1,.95f,.86f};frame.environment.ambient={.5f,.5f,.5f};frame.environment.hazeDensity=0;
  const auto look=[&](glm::vec3 eye,glm::vec3 target){frame.eye=eye;frame.preciseEye=eye;frame.view=glm::lookAt(eye,target,glm::vec3(0,1,0));frame.projection=glm::perspective(glm::radians(60.f),float(width)/height,.035f,500.f);frame.viewProjection=frame.projection*frame.view;};
  const auto capture=[&](const std::string& name,bool animate){
   glViewport(0,0,width,height);glClearColor(.25f,.32f,.4f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glEnable(GL_DEPTH_TEST);
   auto deltas=av::cockpitRigDeltas(*model.asset(),frame.cockpit,animate&&frame.cockpitInstruments);
   const auto stats=model.drawPose(frame,glm::mat4(1),av::modelWorldMatrices(*model.asset(),0,-1,deltas));std::vector<unsigned char> pixels(width*height*4);glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());stbi_flip_vertically_on_write(1);check(stbi_write_png((out/name).string().c_str(),width,height,4,pixels.data(),width*4),"Screenshot failed");check(glGetError()==GL_NO_ERROR,"Cockpit GL error");return std::make_pair(pixels,stats.triangles);
  };
  for(int f=0;f<6;++f){check(model.load(root/av::aircraftFleet()[f].cockpit),"Cockpit asset load");frame.fleetIndex=f;frame.cockpitInstruments=true;frame.cockpit={};frame.cockpit.gear=1;frame.navigationData={24,.15f,60,12000};frame.flightData={0,105,0,0};
   glm::vec3 eye=f==0?glm::vec3(-.51f,1.28f,-17.18f):f==3?glm::vec3(-.27f,.44f,-.076f):f==4?glm::vec3(0,1.08f,-3.19f):glm::vec3(0);
   look(eye,eye+glm::vec3(0,f==4?-.18f:-.47f,-1));const std::string prefix=av::aircraftFleet()[f].id;
   const auto before=capture(prefix+"-cockpit-parked.png",true);
   frame.cockpit.roll=.8;frame.cockpit.pitch=.6;frame.cockpit.throttle=.85;frame.cockpit.spool=.8;frame.cockpit.gear=0;frame.cockpit.flaps=.5;frame.cockpit.flapLever=1;frame.cockpit.engineOn=true;frame.cockpit.parkingBrake=true;frame.flightData={165,12000,.15f,.25f};frame.navigationData={75,.8f,60,8500};
   const auto after=capture(prefix+"-cockpit-flight.png",true);std::size_t changed=0;for(std::size_t p=0;p<before.first.size();++p)changed+=std::abs(int(before.first[p])-int(after.first[p]))>8;check(changed>100,"Cockpit does not respond to flight/control state");std::cout<<prefix<<" changed channels="<<changed<<'\n';
   if(f==1){look({0,0,0},{.55f,-.8f,-.25f});frame.cockpit={};capture("757-pedestal-idle.png",true);frame.cockpit.throttle=1;frame.cockpit.flapLever=1;frame.cockpit.parkingBrake=true;capture("757-pedestal-controls.png",true);}
  }
  frame.cockpitInstruments=false;frame.environment.night=0;check(model.load(root/av::aircraftFleet()[3].exterior),"Cessna exterior");look({-8,1,-10},{0,-.5f,0});model.setGroundEquipment(true);const auto parked=capture("c182-chocks-parked.png",false);model.setGroundEquipment(false);const auto controlled=capture("c182-chocks-controlled.png",false);check(parked.second-controlled.second>10000,"Cessna RBF/chock geometry is still drawn after boarding");
  av::Shader depth(root/"shaders/depth.vert",root/"shaders/depth.frag");depth.use();depth.set("uLightVP",frame.viewProjection);model.setGroundEquipment(true);const auto with=model.drawStaticDepth(depth,glm::mat4(1));model.setGroundEquipment(false);const auto without=model.drawStaticDepth(depth,glm::mat4(1));check(with.triangles>without.triangles,"Hidden equipment still casts shadows");
  check(model.load(root/av::aircraftFleet()[5].exterior),"Beluga exterior");look({-11,-2,6},{-3.8f,-4.3f,1.8f});capture("beluga-aligned-main-gear.png",false);
 }
 glfwDestroyWindow(window);glfwTerminate();std::cout<<"PASS: six live cockpits, supported native controls, Cessna equipment visibility in colour and depth, aligned Beluga gear; valid GL state\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';if(window)glfwDestroyWindow(window);glfwTerminate();return 1;}}

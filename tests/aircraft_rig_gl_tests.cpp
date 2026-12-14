#include "render/ModelRenderer.hpp"
#include "render/Renderer.hpp"
#include "assets/AircraftRig.hpp"
#include <GLFW/glfw3.h>
#include <stb_image_write.h>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <stdexcept>
namespace {void check(bool v,const char* m){if(!v)throw std::runtime_error(m);}}
int main(int argc,char** argv){if(argc!=3)return 2;GLFWwindow* window=nullptr;try{
#ifdef GLFW_PLATFORM_NULL
 if(std::getenv("AEROVISTA_HEADLESS"))glfwInitHint(GLFW_PLATFORM,GLFW_PLATFORM_NULL);
#endif
 check(glfwInit(),"GLFW init");if(std::getenv("AEROVISTA_HEADLESS"))glfwWindowHint(GLFW_CONTEXT_CREATION_API,GLFW_OSMESA_CONTEXT_API);
 glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
 constexpr int width=1280,height=720;window=glfwCreateWindow(width,height,"Aircraft component verification",nullptr,nullptr);check(window,"GL context");glfwMakeContextCurrent(window);check(gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress)),"GLAD");
 const std::filesystem::path root=argv[1],out=argv[2];std::filesystem::create_directories(out);
 {
  av::ModelRenderer model(root,2048,false);av::RenderFrame frame;frame.hasProjection=true;frame.culling=false;frame.environment.sunDirection=glm::normalize(glm::vec3(-1,2,-2));frame.environment.sunStrength=1.5;frame.environment.sunColour={1,.95f,.86f};frame.environment.ambient={.5f,.5f,.5f};frame.environment.hazeDensity=0;
  const auto capture=[&](const char* path,const char* name,glm::vec3 eye,glm::vec3 target,bool ortho=false,bool moving=false){check(model.load(root/path),"Asset load failed");frame.eye=eye;frame.preciseEye=eye;frame.view=glm::lookAt(eye,target,glm::vec3(0,1,0));frame.projection=ortho?glm::ortho(-8.f,8.f,-4.5f,4.5f,.1f,100.f):glm::perspective(glm::radians(60.f),float(width)/height,.035f,500.f);frame.viewProjection=frame.projection*frame.view;
   glViewport(0,0,width,height);glClearColor(.25f,.32f,.4f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glEnable(GL_DEPTH_TEST);av::AircraftRigState state;state.gear=moving?1:0;state.fan=moving?1.1f:0;state.aileron=moving?.3f:0;state.elevator=moving?.3f:0;state.rudder=moving?.3f:0;state.flaps=moving?.5f:0;model.drawPose(frame,glm::mat4(1),av::modelWorldMatrices(*model.asset(),0,-1,av::aircraftRigDeltas(*model.asset(),state)));std::vector<unsigned char> pixels(width*height*4);glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());stbi_flip_vertically_on_write(1);check(stbi_write_png((out/name).string().c_str(),width,height,4,pixels.data(),width*4),"Screenshot failed");check(glGetError()==GL_NO_ERROR,"Aircraft GL error");};
  capture("assets/models/c182/aircraft.glb","c182-front.png",{-11,4,-13},{0,0,0});
  capture("assets/models/c182/aircraft.glb","c182-controls.png",{-11,4,-13},{0,0,0},false,true);
  capture("assets/models/c182/aircraft.glb","c182-cockpit.png",{-.27f,.44f,-.076f},{-.27f,.29f,-1.076f});
  capture("assets/models/mig29/aircraft.glb","mig29-front.png",{-15,6,-20},{0,0,0});
  capture("assets/models/mig29/aircraft.glb","mig29-gear-up.png",{-15,-8,-18},{0,0,0},false,true);
  capture("assets/models/mig29/aircraft.glb","mig29-cockpit.png",{0,1.08f,-3.19f},{0,.9f,-4.19f});
  capture("assets/models/beluga/aircraft.glb","beluga-front.png",{-50,15,-65},{0,2,0});
  capture("assets/models/beluga/aircraft.glb","beluga-gear-up.png",{-40,-20,-40},{0,0,0},false,true);
  capture("assets/models/etihad/aircraft.glb","etihad-source-front.png",{-48,8,-62},{0,0,-6});
  capture("assets/models/etihad/aircraft.glb","etihad-door-calibration.png",{-25,1,-28},{0,1,-28},true);
  capture("assets/models/b757/aircraft.glb","757-source-front.png",{-32,6,-42},{0,0,-3});
  capture("assets/models/b757/aircraft.glb","757-door-calibration.png",{-25,.6f,-17},{0,.6f,-17},true);
  capture("assets/models/etihad/aircraft.glb","etihad-fan-close.png",{-14.94f,-2.8f,-19},{-14.94f,-2.8f,-12.17f});
  capture("assets/models/etihad/aircraft.glb","etihad-fan-rotated.png",{-14.94f,-2.8f,-19},{-14.94f,-2.8f,-12.17f},false,true);
  capture("assets/models/etihad/aircraft.glb","etihad-gear-down.png",{-30,-25,-35},{0,-3,0});
  capture("assets/models/etihad/aircraft.glb","etihad-gear-up-controls.png",{-30,-25,-35},{0,-3,0},false,true);
  capture("assets/models/b757/aircraft.glb","757-gear-down.png",{-20,-15,-24},{0,-2,0});
  capture("assets/models/b757/aircraft.glb","757-gear-up-controls.png",{-20,-15,-24},{0,-2,0},false,true);
  capture("assets/models/b757/cockpit.glb","757-source-cockpit.png",{0,0,0},{0,-.176f,-1});
  capture("assets/models/b757/cockpit.glb","757-pedestal.png",{0,0,0},{.55f,-.8f,-.25f});
  capture("assets/models/beluga/aircraft.glb","beluga-main-gear-close.png",{-11,-2,6},{-3.8f,-4.3f,1.8f});
 }
 glfwDestroyWindow(window);glfwTerminate();std::cout<<"PASS: prepared aircraft and source cockpit render with valid OpenGL state\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';if(window)glfwDestroyWindow(window);glfwTerminate();return 1;}}

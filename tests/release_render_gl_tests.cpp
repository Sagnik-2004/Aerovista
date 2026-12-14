#include "render/Renderer.hpp"
#include "flight/Aircraft.hpp"
#include <GLFW/glfw3.h>
#include <iostream>
#include <stdexcept>
namespace{void check(bool b,const char* m){if(!b)throw std::runtime_error(m);}}
int main(int argc,char** argv){if(argc!=2)return 2;GLFWwindow* window=nullptr;try{
 check(glfwInit(),"GLFW init");glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
 window=glfwCreateWindow(800,600,"Release resize/dusk/rain checks",nullptr,nullptr);check(window,"GL context");glfwMakeContextCurrent(window);check(gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress)),"GLAD");
 {av::Terrain terrain(256,32768);av::Renderer renderer(argv[1],terrain,av::Quality::forRenderer("llvmpipe"));av::Aircraft plane;av::RenderFrame frame;frame.aircraft=av::fleetPose(0,0);frame.aircraftVisible=false;frame.eye=frame.aircraft.position+glm::vec3(40,12,70);frame.preciseEye=frame.eye;frame.hasProjection=true;frame.view=glm::lookAt(frame.eye,frame.aircraft.position,glm::vec3(0,1,0));av::TimeOfDay clock;av::SmokePool none(1);
  for(const auto size:{glm::ivec2(640,360),glm::ivec2(641,361),glm::ivec2(800,600),glm::ivec2(1,1)})for(int samples:{0,2,0}){renderer.setAntialiasing(samples);renderer.setRenderScale(.75f);frame.projection=glm::perspective(glm::radians(60.f),float(size.x)/size.y,.15f,180000.f);frame.viewProjection=frame.projection*frame.view;
   clock.setHour(18);frame.environment=clock.evaluate();renderer.shadowPass(frame,av::ShadowQuality::Off,1,false,plane,false,glm::mat4(1),false,-1);renderer.begin(size.x,size.y,frame);renderer.terrain();renderer.water();renderer.airport();renderer.finish();check(glGetError()==GL_NO_ERROR,"Resize/MSAA switch leaks GL state or framebuffer errors");check(renderer.sceneWidth()>=1&&renderer.sceneHeight()>=1,"Zero scene target");}
  renderer.setAntialiasing(0);renderer.setRenderScale(.5f);frame.projection=glm::perspective(glm::radians(60.f),640.f/360,.15f,180000.f);frame.viewProjection=frame.projection*frame.view;
  for(float hour:{14.f,17.5f,18.f,18.5f,22.f}){clock.setHour(hour);frame.environment=clock.evaluate();frame.weather=av::WeatherSettings::preset(hour>21?"rain":"calm");frame.environment=av::weatherEnvironment(frame.environment,frame.weather);frame.weatherSeconds=3;renderer.shadowPass(frame,av::ShadowQuality::Off,1,false,plane,false,glm::mat4(1),false,-1);renderer.begin(640,360,frame);renderer.terrain();renderer.water();renderer.airport();renderer.scenery();renderer.transparency(none,1);renderer.finish();check(glGetError()==GL_NO_ERROR,"Dusk/night/rain render error");if(hour>21)check(renderer.rainVisible()>0,"Night rain disappeared");}
 }
 glfwDestroyWindow(window);glfwTerminate();std::cout<<"PASS: software sky, odd/minimum target sizes, MSAA on/off resize, day/dusk/night and rain; valid native OpenGL state\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';if(window)glfwDestroyWindow(window);glfwTerminate();return 1;}}

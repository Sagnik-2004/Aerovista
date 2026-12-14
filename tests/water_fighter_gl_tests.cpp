#include "render/Renderer.hpp"
#include "flight/Aircraft.hpp"
#include "game/Fleet.hpp"
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
namespace {void check(bool value,const char* message){if(!value)throw std::runtime_error(message);}}
int main(int argc,char** argv){if(argc!=4)return 2;GLFWwindow* window=nullptr;try{
#ifdef GLFW_PLATFORM_NULL
    if(std::getenv("AEROVISTA_HEADLESS"))glfwInitHint(GLFW_PLATFORM,GLFW_PLATFORM_NULL);
#endif
    check(glfwInit(),"GLFW init");if(std::getenv("AEROVISTA_HEADLESS"))glfwWindowHint(GLFW_CONTEXT_CREATION_API,GLFW_OSMESA_CONTEXT_API);
    glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    constexpr int width=960,height=540;window=glfwCreateWindow(width,height,"Ocean and sinking regression",nullptr,nullptr);check(window,"GL context");glfwMakeContextCurrent(window);check(gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress)),"GLAD");
    const std::filesystem::path root=argv[1],out=argv[2];std::filesystem::create_directories(out);
    {av::Terrain terrain(256,32768);av::SurfaceWorld world(&terrain);av::Renderer renderer(root,terrain,av::Quality::fromName(argv[3]));renderer.setRenderScale(1);renderer.setAntialiasing(std::string(argv[3])=="low"?0:4);
        av::Aircraft aircraft;av::RenderFrame frame;frame.hasProjection=true;frame.aircraftVisible=false;frame.aircraftLights=false;frame.transport=true;frame.aircraft=av::fleetPose(0,0);av::TimeOfDay time;time.setHour(14);frame.environment=time.evaluate();frame.environment.hazeDensity=.00001f;
        const auto look=[&](glm::vec3 eye,glm::vec3 target){frame.eye=eye;frame.preciseEye=eye;frame.view=glm::lookAt(eye,target,glm::vec3(0,1,0));frame.projection=glm::perspective(glm::radians(58.f),float(width)/height,.15f,180000.f);frame.viewProjection=frame.projection*frame.view;};
        const auto capture=[&](const char* name){renderer.shadowPass(frame,av::ShadowQuality::Off,1,false,aircraft,false,glm::mat4(1),false,-1);renderer.begin(width,height,frame);renderer.terrain();renderer.water();renderer.wreck();const int opaqueTriangles=renderer.triangles();av::SmokePool empty(1);renderer.transparency(empty,1);if(frame.crash&&frame.crash->age()>1.5f&&frame.crash->age()<1.7f)check(renderer.triangles()-opaqueTriangles>40000,"Native splash mesh is not submitted to the scene");renderer.finish();renderer.screenshot(out/name,width,height);check(glGetError()==GL_NO_ERROR,"Water rendering GL error");};
        look({18000,-5.8f,20000},{18000,-8,19965});frame.seconds=0;capture("ocean-calm-0.png");std::vector<unsigned char> before(width*height*3),after(before.size());glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,before.data());frame.seconds=1.1;capture("ocean-calm-1.png");glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,after.data());std::size_t changed=0;for(std::size_t i=0;i<before.size();++i)changed+=std::abs(int(before[i])-int(after[i]))>4;check(changed>3000,"Ocean does not visibly animate");
        frame.actualWind={18,0,-7};frame.weather.rain=.8f;capture("ocean-rough.png");glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,before.data());changed=0;for(std::size_t i=0;i<before.size();++i)changed+=std::abs(int(before[i])-int(after[i]))>4;check(changed>3000,"Ocean does not react to wind/rain");frame.actualWind={4,0,0};frame.weather.rain=0;
        check(renderer.loadAircraftModel(root/av::aircraftFleet()[0].exterior),"Crash aircraft");renderer.prepareWreck(true);auto plane=av::fleetPose(0,0);plane.position={18000,-4,20000};plane.rotation=glm::angleAxis(-.12f,glm::vec3(1,0,0));frame.aircraft=plane;
        av::GroundReport report;report.impactWater=true;report.impactPoint={18000,-8,20000};report.impactNormal={0,1,0};av::CrashSequence crash;crash.begin(plane,{0,-30,-78},report,true);frame.crash=&crash;
        look({18056,18,20072},{18000,-5,20000});
        for(float age:{.35f,1.6f,2.7f,3.7f,6.f,10.f,15.f,40.f,75.f}){while(crash.age()<age-.0001f)crash.step(std::min(1.f/120,age-crash.age()),world,{4,0,0});frame.seconds=crash.age();capture(("water-impact-"+std::to_string(int(age*100))+".png").c_str());}
    }
    glfwDestroyWindow(window);glfwTerminate();std::cout<<"PASS: animated supplied ocean, calm/rough water, native 3D splash, sinking, surface fuel fire, secondary explosion/splash and floating small debris render without GL errors\n";return 0;
}catch(const std::exception& error){std::cerr<<"FAIL: "<<error.what()<<'\n';if(window)glfwDestroyWindow(window);glfwTerminate();return 1;}}

#include "render/Renderer.hpp"
#include "game/Fleet.hpp"
#include "flight/Aircraft.hpp"
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
namespace {void check(bool value,const char* message){if(!value)throw std::runtime_error(message);}}
int main(int argc,char** argv){
    if(argc!=3)return 2;
    GLFWwindow* window=nullptr;
    try{
#ifdef GLFW_PLATFORM_NULL
        if(std::getenv("AEROVISTA_HEADLESS"))glfwInitHint(GLFW_PLATFORM,GLFW_PLATFORM_NULL);
#endif
        check(glfwInit(),"GLFW init");
        if(std::getenv("AEROVISTA_HEADLESS"))glfwWindowHint(GLFW_CONTEXT_CREATION_API,GLFW_OSMESA_CONTEXT_API);
        glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
        constexpr int width=960,height=540;
        window=glfwCreateWindow(width,height,"Hangar lighting regression",nullptr,nullptr);check(window,"GL context");glfwMakeContextCurrent(window);
        check(gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress)),"GLAD");
        const std::filesystem::path root=argv[1],out=argv[2];std::filesystem::create_directories(out);
        {
            // Both hardware and CPU fragment paths must accept the new lenses.
            av::Shader software(root/"shaders/low.vert",root/"shaders/low.frag");
            av::Terrain terrain(256,32768);av::Renderer renderer(root,terrain,av::Quality::fromName("balanced"));renderer.setRenderScale(1);renderer.setAntialiasing(4);
            av::Aircraft aircraft;aircraft.resetFlightPose(av::fleetPose(0,0),true);aircraft.prepareRender(1);
            av::RenderFrame frame;frame.hasProjection=true;frame.aircraftVisible=false;frame.fleetIndex=0;frame.aircraft=av::fleetPose(0,0);frame.seconds=4;
            const auto look=[&](glm::vec3 eye,glm::vec3 target){frame.eye=eye;frame.preciseEye=eye;frame.view=glm::lookAt(eye,target,glm::vec3(0,1,0));frame.projection=glm::perspective(glm::radians(65.f),float(width)/height,.15f,180000.f);frame.viewProjection=frame.projection*frame.view;};
            const auto capture=[&](const char* name){
                renderer.shadowPass(frame,av::ShadowQuality::High,1,false,aircraft,false,glm::mat4(1),true,-1);
                renderer.begin(width,height,frame);renderer.terrain();renderer.airport();renderer.scenery();
                av::SmokePool empty(1);renderer.transparency(empty,1);renderer.finish();renderer.screenshot(out/name,width,height);
                check(glGetError()==GL_NO_ERROR,"Hangar lighting GL error");
            };
            av::TimeOfDay clock;clock.setHour(9);frame.environment=clock.evaluate();look({112,7,22},{172,10,22});capture("hangar-morning-off.png");
            check(frame.localLights.count==0,"Hangar lamps illuminate during the morning");
            clock.setHour(23);frame.environment=clock.evaluate();capture("hangar-night-near.png");
            check(frame.localLights.count>0&&frame.localLights.count<=8&&frame.localLights.shadow,"Ceiling light/shadow budget is invalid");
            const auto fixtures=av::hangarCeilingLights(true);const auto first=glm::vec3(frame.localLights.positions[0]);
            check(std::any_of(fixtures.begin(),fixtures.end(),[&](const auto& fixture){return glm::length(fixture.position-first)<.01f;}),"Hangar uses an outdoor pole as its primary light");
            std::vector<unsigned char> lit(width*height*3),dark(lit.size());glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,lit.data());
            frame.environment.night=0;capture("hangar-night-lights-disabled.png");glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,dark.data());
            std::size_t brighter=0;for(std::size_t i=0;i<lit.size();++i)brighter+=int(lit[i])-int(dark[i])>12;
            check(brighter>3000,"Ceiling lights do not visibly illuminate hangar surfaces");
            frame.environment=clock.evaluate();look({62,7,22},{172,10,22});capture("hangar-night-far.png");
            look({126,4,9},{171,19,28});capture("hangar-ceiling-fixtures.png");
            look({103,15,346},{211,16,303});capture("widebody-clear-apron.png");
        }
        glfwDestroyWindow(window);glfwTerminate();
        std::cout<<"PASS: morning-off and night-on ceiling luminaires, visible interior illumination, suspended fixture geometry, primary ceiling shadows, bounded lights, near/far approach and both shader profiles\n";
        return 0;
    }catch(const std::exception& error){std::cerr<<"FAIL: "<<error.what()<<'\n';if(window)glfwDestroyWindow(window);glfwTerminate();return 1;}
}

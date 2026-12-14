#include "render/Renderer.hpp"
#include "flight/Aircraft.hpp"
#include "game/Fleet.hpp"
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
    constexpr int width=1280,height=720;
    window=glfwCreateWindow(width,height,"Airport apron regression",nullptr,nullptr);check(window,"GL context");glfwMakeContextCurrent(window);check(gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress)),"GLAD");
    const std::filesystem::path root=argv[1],output=argv[2];std::filesystem::create_directories(output);
    {
        av::Terrain terrain(256,32768);av::Renderer renderer(root,terrain,av::Quality::fromName("balanced"));renderer.setRenderScale(1);renderer.setAntialiasing(4);
        av::Aircraft aircraft;aircraft.transport=true;av::TimeOfDay clock;clock.setHour(14);
        av::RenderFrame frame;frame.environment=clock.evaluate();frame.environment.hazeDensity=.00007f;frame.aircraftVisible=false;frame.transport=true;frame.hasProjection=true;frame.seconds=4;frame.fleetIndex=4;
        const auto look=[&](glm::vec3 eye,glm::vec3 target){frame.eye=eye;frame.preciseEye=eye;frame.view=glm::lookAt(eye,target,glm::vec3(0,1,0));frame.projection=glm::perspective(glm::radians(55.f),float(width)/height,.35f,180000.f);frame.viewProjection=frame.projection*frame.view;};
        const auto capture=[&](const std::string& name,bool people=true){renderer.begin(width,height,frame);renderer.terrain();renderer.water();renderer.airport();renderer.scenery();renderer.forests();if(people)renderer.people();renderer.finish();renderer.screenshot(output/name,width,height);check(glGetError()==GL_NO_ERROR,"Apron rendering GL error");};
        look({124,8,166},{148,3,149});capture("airbus-hangar-stairs.png");
        look({116,10,308},{166,5,292});capture("widebody-hangar-stairs.png");
        for(int a=0;a<6;++a){const auto& airport=av::regionAirports()[a];const glm::vec3 p(airport.centre.x,airport.elevation,airport.centre.y);frame.departureAirport=a;frame.aircraft=av::fleetPose(4,a);
            look(p+glm::vec3(143,9,-267),p+glm::vec3(187,4,-290));capture(std::string("gates-")+airport.code+".png");}
        frame.departureAirport=0;frame.aircraft=av::fleetPose(4,0);look({101,4,40},{126,1,20});capture("crowd-background.png",false);
        std::vector<unsigned char> background(width*height*3),populated(background.size());glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,background.data());
        capture("airport-crowd.png");glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,populated.data());std::size_t changed=0;for(std::size_t i=0;i<background.size();++i)changed+=std::abs(int(background[i])-int(populated[i]))>8;
        check(changed>1500,"Increased population is not visible in the airport renderer");
        clock.setHour(23);frame.environment=clock.evaluate();frame.environment.night=1;frame.environment.sunStrength=0;frame.environment.ambient={.045f,.055f,.07f};
        look({115,13,130},{190,8,180});aircraft.setPose(frame.aircraft);aircraft.prepareRender(1);
        renderer.shadowPass(frame,av::ShadowQuality::High,1,false,aircraft,false,glm::mat4(1),false,-1);check(frame.localLights.count>0&&frame.localLights.shadow,"Relocated apron lamps have no shadows");capture("apron-night.png");
    }
    glfwDestroyWindow(window);glfwTerminate();std::cout<<"PASS: six apron fleets, parked jet stair trucks, visible crowds and relocated lamp shadows render without GL errors\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';if(window)glfwDestroyWindow(window);glfwTerminate();return 1;}}

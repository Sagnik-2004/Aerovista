#include "render/Renderer.hpp"
#include "flight/Aircraft.hpp"
#include "game/CameraRig.hpp"
#include "game/Fleet.hpp"
#include "world/Features.hpp"
#include <GLFW/glfw3.h>
#include <algorithm>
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
    constexpr int width=1280,height=720;window=glfwCreateWindow(width,height,"Regional detail verification",nullptr,nullptr);check(window,"GL context");glfwMakeContextCurrent(window);check(gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress)),"GLAD");
    const std::filesystem::path root=argv[1],output=argv[2];std::filesystem::create_directories(output);
    {
    av::Terrain terrain(256,32768);av::SurfaceWorld world(&terrain);av::Renderer renderer(root,terrain,av::Quality::fromName("balanced"));renderer.setRenderScale(1);renderer.setAntialiasing(4);av::Aircraft aircraft;aircraft.transport=true;
    av::TimeOfDay daylight;daylight.setHour(14);av::RenderFrame frame;frame.environment=daylight.evaluate();frame.environment.hazeDensity=.00007f;frame.hasProjection=true;frame.aircraftVisible=false;frame.transport=true;frame.gearFraction=1;
    const auto look=[&](glm::vec3 eye,glm::vec3 target){frame.eye=eye;frame.preciseEye=eye;frame.view=glm::lookAt(eye,target,glm::vec3(0,1,0));frame.projection=glm::perspective(glm::radians(55.f),float(width)/height,.35f,180000.f);frame.viewProjection=frame.projection*frame.view;};
    const auto capture=[&](const char* name,bool showWreck=false){renderer.begin(width,height,frame);renderer.terrain();renderer.water();renderer.airport();renderer.scenery();renderer.forests();renderer.grassDetails();if(showWreck)renderer.wreck();av::SmokePool none(1);renderer.transparency(none,1);renderer.finish();renderer.screenshot(output/name,width,height);check(glGetError()==GL_NO_ERROR,"Regional rendering GL error");};
    const auto ground=[&](glm::vec2 p){return glm::vec3(p.x,terrain.sample(p.x,p.y).height,p.y);};
    const auto city=ground(av::regionTowns()[0]);look(city+glm::vec3(850,300,1000),city+glm::vec3(0,85,0));capture("city-day.png");
    const auto village=ground(av::regionTowns()[14]);look(village+glm::vec3(420,180,450),village+glm::vec3(0,6,0));capture("village.png");
    const auto forest=renderer.forestLocation({-2000,3000});look(forest+glm::vec3(-85,28,65),forest+glm::vec3(0,8,0));capture("forest.png");
    look({-120,42,250},{180,12,245});capture("hangar-fleet.png");
    for(int a=0;a<6;++a){const auto& airport=av::regionAirports()[a];const glm::vec3 p(airport.centre.x,airport.elevation,airport.centre.y);frame.departureAirport=a;look(p+glm::vec3(-700,620,1000),p+glm::vec3(100,5,0));capture((std::string("airport-")+airport.code+".png").c_str());}
    for(int f=0;f<5;++f){const auto& type=av::aircraftFleet()[f];renderer.configureFleet(f);if(*type.exterior)check(renderer.loadAircraftModel(root/type.exterior),"Fleet model load failed");frame.fleetIndex=f;frame.departureAirport=0;frame.transport=type.jet;frame.aircraftVisible=true;
        frame.aircraft=av::fleetPose(f,0);aircraft.transport=type.jet;aircraft.setPose(frame.aircraft);aircraft.prepareRender(1);const auto centre=frame.aircraft.position;
        look(centre+glm::vec3(type.jet?-65:-13,type.jet?22:4,type.jet?55:11),centre);renderer.begin(width,height,frame);renderer.terrain();renderer.airport();
        if(*type.exterior)renderer.importedAircraft(aircraft,av::fleetModelTransform(f),false,-1,-1,false);else renderer.transportFallback(false);renderer.finish();renderer.screenshot(output/(std::string("aircraft-")+type.id+".png"),width,height);
        av::CameraRig camera;camera.cockpitPitch=type.jet?-10:0;const glm::vec3 eye(type.eyeX,type.eyeY,type.eyeZ);
        renderer.begin(width,height,frame);if(f==3)renderer.trainerCockpit(camera.cockpitProjection(width,height,eye),eye,aircraft);else renderer.transportCockpit(camera.cockpitProjection(width,height,eye),eye);renderer.finish();renderer.screenshot(output/(std::string("cockpit-")+type.id+".png"),width,height);check(glGetError()==GL_NO_ERROR,"Fleet/cockpit GL state invalid");
    }
    renderer.configureFleet(0);check(renderer.loadAircraftModel(root/av::aircraftFleet()[0].exterior),"737 load");renderer.prepareWreck(true);frame.fleetIndex=0;frame.transport=true;frame.aircraftVisible=false;frame.environment=daylight.evaluate();frame.environment.hazeDensity=.00007f;
    look({18000,12,20000},{18035,-8,19950});frame.actualWind={12,0,-6};frame.weather=av::WeatherSettings::preset("rain");frame.weather.rain=0;frame.seconds=0;capture("water-calm-phase.png");
    std::vector<unsigned char> before(width*height*3),after(before.size());glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,before.data());frame.seconds=1.4;capture("water-waves.png");glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,after.data());std::size_t changed=0;for(std::size_t i=0;i<before.size();++i)changed+=std::abs(int(before[i])-int(after[i]))>3;check(changed>2000,"Water has no visible animation");
    // A millimetre-scale camera motion should not alternate land and water.
    frame.weather={};frame.actualWind={0,0,0};frame.seconds=0;
    const float coastX=float(av::riverCentre(3000));look({coastX,180,3200},{coastX,-8,2800});capture("shoreline.png");glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,before.data());
    look({coastX+.002f,180,3200},{coastX+.002f,-8,2800});renderer.begin(width,height,frame);renderer.terrain();renderer.water();renderer.finish();glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,after.data());
    double delta=0;for(std::size_t i=0;i<before.size();++i)delta+=std::abs(int(before[i])-int(after[i]));
    // Compare only identical passes below; scenery is excluded from both views.
    const auto coast=[&](float x,std::vector<unsigned char>& pixels){look({x,180,3200},{x,-8,2800});renderer.begin(width,height,frame);renderer.terrain();renderer.water();renderer.finish();glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());};
    coast(coastX,before);coast(coastX+.002f,after);delta=0;for(std::size_t i=0;i<before.size();++i)delta+=std::abs(int(before[i])-int(after[i]));check(delta/before.size()<1,"Shoreline flickers with a tiny camera translation");
    frame.aircraft={};frame.aircraft.position={0,700,0};frame.aircraftVisible=true;frame.windowSeat=true;aircraft.setPose(frame.aircraft);aircraft.prepareRender(1);av::CameraRig windowCamera;windowCamera.setMode(av::CameraMode::WindowSeat);windowCamera.update(.016f,frame.aircraft,frame.aircraft,true);frame.eye=windowCamera.eye();frame.preciseEye=windowCamera.preciseEye();frame.view=windowCamera.view();frame.projection=windowCamera.projection(width,height);frame.viewProjection=frame.projection*frame.view;
    renderer.begin(width,height,frame);renderer.terrain();renderer.water();renderer.airport();renderer.importedAircraft(aircraft,glm::mat4(1),false,-1,-1,false);renderer.finish();renderer.screenshot(output/"wing-window.png",width,height);frame.windowSeat=false;frame.aircraftVisible=false;
    frame.weather={};frame.actualWind={0,0,0};av::GroundReport report;const auto tower=ground(av::regionTowns()[0]+glm::vec2(73,52));report.impactPoint=tower+glm::vec3(0,150,16);report.impactNormal={0,0,1};report.impactStructure=true;report.structureCentre=tower+glm::vec3(0,135,0);report.structureHalf={13,135,16};
    av::Transform plane;plane.position=glm::vec3(report.impactPoint)+glm::vec3(0,0,18);av::CrashSequence crash;crash.begin(plane,{0,-1,-78},report,true);frame.aircraft=plane;frame.crash=&crash;
    for(int i=0;i<4;++i){const float until=i==0?.6f:i==1?2.f:i==2?5.f:9.f;while(crash.age()<until)crash.step(1.f/120,world,{2,0,0});const auto target=crash.focus();look(target+glm::vec3(80,90,230),target);frame.seconds=crash.age();capture((std::string("building-crash-")+std::to_string(i)+".png").c_str(),true);}
    world.clearDamage();crash.reset();report={};report.impactWater=true;report.impactPoint={18000,-8,20000};plane.position={18000,-3,20018};crash.begin(plane,{0,-25,-78},report,true);frame.aircraft=plane;
    for(int i=0;i<3;++i){const float until=i==0?.4f:i==1?3.5f:7.f;while(crash.age()<until)crash.step(1.f/120,world,{3,0,0});const auto target=crash.focus();look(target+glm::vec3(65,32,75),target);frame.seconds=crash.age();frame.actualWind={8,0,2};capture((std::string("water-crash-")+std::to_string(i)+".png").c_str(),true);}
    frame.crash=nullptr;daylight.setHour(23);frame.environment=daylight.evaluate();frame.environment.night=1;frame.environment.sunStrength=0;frame.environment.ambient={.045f,.055f,.07f};frame.aircraft=av::fleetPose(0,0);aircraft.setPose(frame.aircraft);aircraft.prepareRender(1);look({115,13,130},{190,8,180});
    renderer.shadowPass(frame,av::ShadowQuality::High,1,false,aircraft,false,glm::mat4(1),false,-1);check(frame.localLights.count>0&&frame.localLights.shadow,"Night apron lights lack a shadow pass");capture("airport-night.png");
    check(glGetError()==GL_NO_ERROR,"Final GL error");std::cout<<"PASS: High scene shaders, six airport layouts, forests/villages/cities, five airframes and cockpits, animated water, structural/water aftermath, local lighting and night shadows\n";
    }
    glfwDestroyWindow(window);glfwTerminate();return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';if(window)glfwDestroyWindow(window);glfwTerminate();return 1;}}

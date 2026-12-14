#include "render/Renderer.hpp"
#include "game/CameraRig.hpp"
#include "flight/Aircraft.hpp"
#include "game/BoardingStairs.hpp"
#include <GLFW/glfw3.h>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
namespace {void check(bool v,const char* message){if(!v)throw std::runtime_error(message);}}
int main(int argc,char** argv){if(argc<2||argc>3)return 2;GLFWwindow* window=nullptr;try{
#ifdef GLFW_PLATFORM_NULL
    if(std::getenv("AEROVISTA_HEADLESS"))glfwInitHint(GLFW_PLATFORM,GLFW_PLATFORM_NULL);
#endif
    check(glfwInit(),"GLFW init");if(std::getenv("AEROVISTA_HEADLESS"))glfwWindowHint(GLFW_CONTEXT_CREATION_API,GLFW_OSMESA_CONTEXT_API);
    glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    window=glfwCreateWindow(argc==3?960:640,argc==3?720:360,"Cockpit and character regression",nullptr,nullptr);check(window,"Hidden context");glfwMakeContextCurrent(window);check(gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress)),"GLAD");
    {
        av::Terrain terrain(64,32768);av::Renderer renderer(argv[1],terrain,av::Quality::fromName("low"));renderer.setRenderScale(1);
        av::CameraRig camera;camera.setMode(av::CameraMode::Cockpit);av::RenderFrame frame;frame.transport=true;frame.environment.sunStrength=0;frame.environment.ambient={.4,.4,.4};frame.environment.exposure=1;frame.environment.hazeDensity=0;
        std::vector<unsigned char> reference(640*360*3),translated(reference.size());
        auto draw=[&](std::vector<unsigned char>& output){
            frame.eye=frame.aircraft.position+glm::vec3(0,2,0);frame.view=glm::lookAt(frame.eye,frame.eye+glm::vec3(0,0,-1),glm::vec3(0,1,0));frame.viewProjection=glm::perspective(glm::radians(65.f),640.f/360,.5f,70000.f)*frame.view;
            renderer.begin(640,360,frame);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            renderer.transportCockpit(camera.cockpitProjection(640,360,{-.51,1.28,-17.18}),{-.51,1.28,-17.18});renderer.finish();glReadPixels(0,0,640,360,GL_RGB,GL_UNSIGNED_BYTE,output.data());
        };
        draw(reference);frame.aircraft.position={45000,4000,-31000};frame.aircraft.rotation=glm::angleAxis(.8f,glm::normalize(glm::vec3(1,2,3)));draw(translated);
        check(reference==translated,"Cockpit pixels jitter after world translation/rotation");std::size_t visible=0;for(auto p:reference)visible+=p>10;check(visible>100000,"Cockpit invariance test rendered no meaningful interior");
        av::Aircraft trainer;
        auto drawTrainer=[&](std::vector<unsigned char>& output){
            renderer.begin(640,360,frame);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            renderer.trainerCockpit(camera.cockpitProjection(640,360,{0,.72,-.50}),{0,.72,-.50},trainer);renderer.finish();glReadPixels(0,0,640,360,GL_RGB,GL_UNSIGNED_BYTE,output.data());
        };
        frame.aircraft={};trainer.setPose(frame.aircraft);drawTrainer(reference);
        frame.aircraft.position={45000,4000,-31000};frame.aircraft.rotation=glm::angleAxis(.8f,glm::normalize(glm::vec3(1,2,3)));trainer.setPose(frame.aircraft);drawTrainer(translated);
        check(reference==translated,"Trainer cockpit pixels jitter after world translation/rotation");
        check(glGetError()==GL_NO_ERROR,"GL error in local cockpit pass");
        // A sky direction must not change when a translated camera keeps the
        // same orientation. Far-plane inverse-VP reconstruction used to fail.
        frame={};frame.environment.hazeDensity=0;frame.environment.exposure=1;frame.environment.night=.3f;
        frame.projection=glm::perspective(glm::radians(65.f),640.f/360,.5f,180000.f);frame.hasProjection=true;
        auto sky=[&](glm::dvec3 eye,std::vector<unsigned char>& pixels){
            frame.eye=glm::vec3(eye);frame.preciseEye=eye;frame.view=glm::mat4(glm::lookAt(eye,eye+glm::dvec3(0,0,-1),glm::dvec3(0,1,0)));frame.viewProjection=frame.projection*frame.view;
            renderer.begin(640,360,frame);renderer.finish();pixels.resize(640*360*3);glReadPixels(0,0,640,360,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
        };
        sky({0,5,0},reference);sky({58000,5,-45000},translated);check(reference==translated,"Sky shakes with world translation");
        frame.environment.night=0;sky({0,5,0},reference);renderer.setRenderScale(.5f);sky({0,5,0},translated);
        double scaledDifference=0;for(std::size_t i=0;i<reference.size();++i)scaledDifference+=std::abs(int(reference[i])-int(translated[i]));
        check(renderer.sceneWidth()==320&&renderer.sceneHeight()==180&&scaledDifference/reference.size()<1,"Scene-scale filtering/upscaling changes exposure or leaves an incomplete output");
        GLint outputTarget=-1,viewport[4]={};glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&outputTarget);glGetIntegerv(GL_VIEWPORT,viewport);
        check(outputTarget==0&&viewport[2]==640&&viewport[3]==360&&glGetError()==GL_NO_ERROR,"Scaled output does not restore the native UI framebuffer");renderer.setRenderScale(1);
        frame.weather.clouds=.8f;sky({160,4,22},reference);sky({160,4.001,22},translated);
        double difference=0;for(std::size_t i=0;i<reference.size();++i)difference+=std::abs(int(reference[i])-int(translated[i]));
        check(difference/reference.size()<.1,"Clouds jump with a millimetre camera-height change");
        sky({160,1099.999,22},reference);sky({160,1100.001,22},translated);difference=0;
        for(std::size_t i=0;i<reference.size();++i)difference+=std::abs(int(reference[i])-int(translated[i]));check(difference/reference.size()<.1,"Cloud deck pops when crossed");
        // Verify actual coverage samples in the scene FBO, not GLFW's window.
        frame={};frame.lighting=false;frame.textures=false;frame.environment.hazeDensity=0;frame.environment.exposure=1;
        frame.eye={0,0,3};frame.view=glm::lookAt(frame.eye,glm::vec3(0),glm::vec3(0,1,0));frame.viewProjection=glm::ortho(-1.f,1.f,-.5625f,.5625f,.1f,10.f)*frame.view;
        const auto edgePixels=[&](int samples,std::vector<unsigned char>& pixels){
            renderer.setAntialiasing(samples);renderer.setFXAA(false);renderer.begin(640,360,frame);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            renderer.draw(av::Shape::Box,av::pose({0,0,0},{.9f,.003f,.003f},{0,0,.47f}),glm::vec3(1));renderer.finish();
            pixels.resize(640*360*3);glReadPixels(0,0,640,360,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
            const auto maximum=*std::max_element(pixels.begin(),pixels.end());int count=0;for(std::size_t i=0;i<pixels.size();i+=3)count+=pixels[i]>5&&pixels[i]<maximum-5;return count;
        };
        const int hard=edgePixels(0,reference),smooth=edgePixels(4,translated);check(renderer.samples()>=2&&smooth>hard+80,"MSAA does not smooth scene geometry");renderer.setFXAA(true);
        if(argc==3){
            av::SurfaceWorld meadowWorld(&terrain);const auto meadowFloor=meadowWorld.sample(34,900),ahead=meadowWorld.sample(34,912);
            frame={};frame.aircraftVisible=false;frame.eye={34,static_cast<float>(meadowFloor.height)+1.65f,900};frame.preciseEye=frame.eye;frame.hasProjection=true;
            frame.projection=glm::perspective(glm::radians(65.f),960.f/720,.15f,180000.f);frame.view=glm::lookAt(frame.eye,glm::vec3(34,static_cast<float>(ahead.height)+.4f,912),glm::vec3(0,1,0));frame.viewProjection=frame.projection*frame.view;
            frame.environment.hazeDensity=.0001f;frame.seconds=1.25;renderer.begin(960,720,frame);renderer.terrain();renderer.airport();renderer.grassDetails();
            check(renderer.grassVisible()>0,"3D grass was not drawn");renderer.finish();renderer.screenshot(std::filesystem::path(argv[2])/"grass.png",960,720);
            frame.weather=av::WeatherSettings::preset("rain");frame.environment=av::weatherEnvironment(frame.environment,frame.weather);frame.actualWind={5,0,-3};frame.cameraVelocity={0,0,50};frame.weatherSeconds=1.25;
            renderer.begin(960,720,frame);renderer.terrain();renderer.airport();renderer.grassDetails();const av::SmokePool none(1);renderer.transparency(none,1);check(renderer.rainVisible()>0,"Rain has no visible drops");renderer.finish();renderer.screenshot(std::filesystem::path(argv[2])/"rain.png",960,720);
            check(glGetError()==GL_NO_ERROR,"MSAA depth resolve, wet rain or grass generated GL errors");
        }
        // Exercise the actual skinned uniform and verify that a changed contact
        // gait reaches the GPU. Optional snapshots also make docking reviewable.
        const int w=argc==3?960:640,h=argc==3?720:360;
        frame={};frame.environment.ambient={.35f,.35f,.35f};frame.environment.sunDirection=glm::normalize(glm::vec3(-.4f,.8f,-.7f));frame.environment.sunColour={1,.95f,.85f};frame.environment.sunStrength=.8f;frame.environment.exposure=1;frame.environment.hazeDensity=0;
        frame.aircraftLights=false;frame.aircraftVisible=false;frame.pilotVisible=true;frame.pilotFeet={0,0,0};frame.pilotDirection={0,0,-1};frame.eye={0,1.35f,-3.6f};
        frame.view=glm::lookAt(frame.eye,glm::vec3(0,1.02f,0),glm::vec3(0,1,0));frame.viewProjection=glm::perspective(glm::radians(42.f),static_cast<float>(w)/h,.1f,10000.f)*frame.view;
        const auto character=[&](std::vector<unsigned char>& pixels){renderer.begin(w,h,frame);glClearColor(.025f,.035f,.045f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);renderer.pilot();renderer.finish();pixels.resize(w*h*3);glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());};
        character(reference);if(argc==3)renderer.screenshot(std::filesystem::path(argv[2])/"pilot-uniform.png",w,h);
        frame.pilotMovement=1;frame.pilotStride=4.5f;character(translated);check(reference!=translated,"Contact gait never reached the GPU");
        if(argc==3){
            renderer.screenshot(std::filesystem::path(argv[2])/"pilot-walk.png",w,h);
            av::Aircraft jet;jet.transport=true;av::Transform p;p.position={160,3.034f,22};p.rotation=glm::angleAxis(glm::half_pi<float>(),glm::vec3(0,1,0));jet.setPose(p);
            av::SurfaceWorld world(&terrain);const auto stairs=av::boardingStairs(p,world);check(stairs.valid,"Preview stairs unavailable");
            check(renderer.loadAircraftModel(std::filesystem::path(argv[1])/"assets/models/b738/exterior.glb"),"Door preview model unavailable");
            frame.transport=true;frame.aircraftVisible=true;frame.aircraft=p;frame.stairsVisible=true;frame.stairsRoot=stairs.root;frame.stairsHeight=stairs.height;
            frame.pilotMovement=0;frame.pilotFeet=stairs.platform();frame.pilotDirection=p.rotation*glm::vec3(1,0,0);frame.pilotStride=0;frame.pilotDuck=1;
            frame.eye=stairs.point({-7.5f,stairs.height+3.3f,av::BoardingStairs::doorZ+4.5f});
            frame.view=glm::lookAt(frame.eye,stairs.threshold()+glm::vec3(0,.7f,0),glm::vec3(0,1,0));frame.viewProjection=glm::perspective(glm::radians(58.f),static_cast<float>(w)/h,.1f,10000.f)*frame.view;
            renderer.begin(w,h,frame);renderer.terrain();renderer.airport();renderer.pilot();renderer.boardingVehicle();renderer.importedAircraft(jet,glm::mat4(1),true,-1,-1,false);renderer.finish();renderer.screenshot(std::filesystem::path(argv[2])/"door-docking.png",w,h);
        }
        check(glGetError()==GL_NO_ERROR,"Character or docking GL regression");
        av::Terrain classic(64);av::Renderer classicRenderer(argv[1],classic,av::Quality::fromName("low"));classicRenderer.begin(640,360,frame);classicRenderer.trainerCockpit(camera.cockpitProjection(640,360,{0,.72,-.5}),{0,.72,-.5},trainer);classicRenderer.finish();
        check(glGetError()==GL_NO_ERROR,"Classic-world rendering regression");std::cout<<"PASS: cockpit and sky origin invariance, smooth cloud altitude crossing, actual scene MSAA, grass/rain depth resolve, classic rendering and skinned characters\n";
    }
    glfwDestroyWindow(window);glfwTerminate();return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';if(window)glfwDestroyWindow(window);glfwTerminate();return 1;}}

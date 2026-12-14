#include "render/ModelRenderer.hpp"
#include "render/Renderer.hpp"
#include "assets/AircraftRig.hpp"
#include <GLFW/glfw3.h>
#include <stb_image_write.h>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
namespace {void check(bool value,const char* message){if(!value)throw std::runtime_error(message);}}
int main(int argc,char** argv){if(argc!=3)return 2;GLFWwindow* window=nullptr;try{
#ifdef GLFW_PLATFORM_NULL
    if(std::getenv("AEROVISTA_HEADLESS"))glfwInitHint(GLFW_PLATFORM,GLFW_PLATFORM_NULL);
#endif
    check(glfwInit(),"GLFW init");if(std::getenv("AEROVISTA_HEADLESS"))glfwWindowHint(GLFW_CONTEXT_CREATION_API,GLFW_OSMESA_CONTEXT_API);
    glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    constexpr int width=1280,height=720;window=glfwCreateWindow(width,height,"Rig pivot repairs",nullptr,nullptr);check(window,"GL context");glfwMakeContextCurrent(window);check(gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress)),"GLAD");
    const std::filesystem::path root=argv[1],out=argv[2];std::filesystem::create_directories(out);
    {
        av::ModelRenderer model(root,2048,false);av::RenderFrame frame;frame.hasProjection=true;frame.culling=false;frame.environment.sunDirection=glm::normalize(glm::vec3(-1,2,-2));frame.environment.sunStrength=1.4f;frame.environment.sunColour={1,.95f,.86f};frame.environment.ambient={.35f,.35f,.35f};frame.environment.hazeDensity=0;
        const auto capture=[&](const std::string& name,const av::AircraftRigState& state,glm::vec3 eye,glm::vec3 target){
            frame.eye=eye;frame.preciseEye=eye;frame.view=glm::lookAt(eye,target,glm::vec3(0,1,0));frame.projection=glm::perspective(glm::radians(52.f),float(width)/height,.035f,100.f);frame.viewProjection=frame.projection*frame.view;
            glViewport(0,0,width,height);glClearColor(.21f,.28f,.35f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glEnable(GL_DEPTH_TEST);
            model.drawPose(frame,glm::mat4(1),av::modelWorldMatrices(*model.asset(),0,-1,av::aircraftRigDeltas(*model.asset(),state)));
            std::vector<unsigned char> pixels(width*height*4);glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());stbi_flip_vertically_on_write(1);
            check(stbi_write_png((out/name).string().c_str(),width,height,4,pixels.data(),width*4),"Screenshot failed");check(glGetError()==GL_NO_ERROR,"Rig GL error");
        };
        check(model.load(root/"assets/models/mig29/aircraft.glb"),"MiG load");capture("mig-neutral.png",{},{0,5,19},{0,0,2});
        for(int input=0;input<4;++input)for(float angle:{-.35f,.35f,.52f}){
            if(angle==.52f&&input!=3)continue;if(input==3&&angle<0)continue;
            av::AircraftRigState state;const char* name=input==0?"roll":input==1?"pitch":input==2?"yaw":"flaps";
            if(input==0)state.aileron=angle;else if(input==1)state.elevator=angle;else if(input==2)state.rudder=angle;else state.flaps=angle;
            capture(std::string("mig-")+name+"-"+std::to_string(int(angle*100))+".png",state,{0,5,19},{0,0,2});
        }
        check(model.load(root/"assets/models/c182/aircraft.glb"),"Cessna load");
        for(int phase=0;phase<4;++phase){av::AircraftRigState state;state.fan=phase*glm::half_pi<float>()/6;capture("cessna-propeller-"+std::to_string(phase)+".png",state,{1.5f,.9f,-5.7f},{0,.17f,-2.55f});}
    }
    glfwDestroyWindow(window);glfwTerminate();std::cout<<"PASS: neutral MiG, both roll/pitch/yaw directions, flap positions and four Cessna shaft rotation phases render without GL errors\n";return 0;
}catch(const std::exception& error){std::cerr<<"FAIL: "<<error.what()<<'\n';if(window)glfwDestroyWindow(window);glfwTerminate();return 1;}}

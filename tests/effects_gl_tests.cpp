#include <cstdlib>
#include "render/SmokeRenderer.hpp"
#include "render/Renderer.hpp"
#include "render/Fog.hpp"
#include "flight/Aircraft.hpp"
#include <GLFW/glfw3.h>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
void check(bool value,const char* message) { if(!value)throw std::runtime_error(message); }
glm::vec3 pixel() {
    glm::vec3 result;
    glReadPixels(32,32,1,1,GL_RGB,GL_FLOAT,&result[0]);
    return result;
}
}
int main(int argc,char** argv) {
    if(argc!=3)return 2;
    GLFWwindow* window=nullptr;
    try {
        #ifdef GLFW_PLATFORM_NULL
 if(std::getenv("AEROVISTA_HEADLESS"))glfwInitHint(GLFW_PLATFORM,GLFW_PLATFORM_NULL);
#endif
 check(glfwInit()!=0,"GLFW init");
 if(std::getenv("AEROVISTA_HEADLESS"))glfwWindowHint(GLFW_CONTEXT_CREATION_API,GLFW_OSMESA_CONTEXT_API);

        glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
        glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
        window=glfwCreateWindow(64,64,"Smoke and fog checks",nullptr,nullptr);
        check(window,"Hidden context");
        glfwMakeContextCurrent(window);
        check(gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress))!=0,"GLAD");
        {
            GLuint fbo=0,colour=0,depth=0;
            glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
            glGenTextures(1,&colour);glBindTexture(GL_TEXTURE_2D,colour);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA16F,64,64,0,GL_RGBA,GL_FLOAT,nullptr);
            glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,colour,0);
            glGenRenderbuffers(1,&depth);glBindRenderbuffer(GL_RENDERBUFFER,depth);
            glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,64,64);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);
            check(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"HDR framebuffer");
            glViewport(0,0,64,64);
            av::RenderFrame frame;
            frame.eye={0,0,3};
            frame.view=glm::lookAt(frame.eye,glm::vec3(0),glm::vec3(0,1,0));
            frame.viewProjection=glm::ortho(-1.f,1.f,-1.f,1.f,.1f,10.f)*frame.view;
            frame.environment.hazeDensity=0;
            frame.environment.sunStrength=0;
            frame.environment.ambient=glm::vec3(1.f/.64f);
            av::SmokeRenderer smoke(argv[1],16);
            std::vector<av::SmokeSprite> sprites={{{0,0,0},.6f,.5f,0}};
            auto clear=[&](double z=1){
                glDepthMask(GL_TRUE);
                glClearDepth(z);
                glClearColor(0,0,0,1);
                glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
                glEnable(GL_DEPTH_TEST);
                glDisable(GL_CULL_FACE);
                glEnable(GL_BLEND);
                glBlendEquation(GL_FUNC_ADD);
                glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
                glDepthMask(GL_FALSE);
            };
            clear();
            smoke.upload(frame,sprites,0);
            smoke.draw(0,1);
            const auto single=pixel();
            check(single.r>.3f && single.r<.6f,"Smoke density did not blend");
            float z;
            glReadPixels(32,32,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);
            check(z==1,"Smoke wrote opaque depth");
            smoke.draw(0,1);
            const auto twice=pixel();
            check(std::abs(twice.r-(single.r+single.r*(1-single.r)))<.003f,
                  "Smoke did not use premultiplied linear blending");
            clear(.05);
            smoke.draw(0,1);
            check(glm::length(pixel())==0,"Opaque foreground failed to occlude smoke");

            // Sample from a separate depth copy to soften a shallow intersection.
            GLuint sampledDepth=0;
            glGenTextures(1,&sampledDepth);
            glActiveTexture(GL_TEXTURE7);glBindTexture(GL_TEXTURE_2D,sampledDepth);
            glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,64,64,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
            const auto p=frame.viewProjection*glm::vec4(0,0,-.15f,1);
            clear(p.z*.5+.5);
            glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,0,0,64,64);
            smoke.upload(frame,sprites,sampledDepth);
            smoke.draw(0,1);
            const auto soft=pixel();
            check(soft.r>.05f && soft.r<single.r*.7f,"Soft depth fade failed");

            // Rain uses the same depth-aware transparent pass with a streak
            // oriented in world space instead of a radial smoke billboard.
            auto rainSprites=sprites;
            rainSprites[0].radius=.1f;
            rainSprites[0].streak={.2f,-.8f,0};
            clear();smoke.upload(frame,rainSprites,0);smoke.draw(0,1);
            check(pixel().r>.1f,"Rain streak failed to render");
            glReadPixels(32,32,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);
            check(z==1,"Rain wrote opaque depth");
            clear(.05);smoke.draw(0,1);
            check(glm::length(pixel())==0,"Opaque foreground failed to occlude rain");

            // Fog should affect identical smoke radiance exactly once.
            clear();
            frame.environment.hazeDensity=.4f;
            frame.environment.fogFalloff=0;
            frame.environment.horizon={0,0,0};
            smoke.upload(frame,sprites,0);smoke.draw(0,1);
            const auto fogged=pixel();
            check(std::abs(fogged.r/single.r-std::exp(-.4f*3.f))<.005f,"Uniform fog disagrees with Beer-Lambert attenuation");
            frame.environment.fogFalloff=.02f;
            frame.eye.y=100;
            frame.view=glm::lookAt(frame.eye,glm::vec3(0,100,0),glm::vec3(0,1,0));
            frame.viewProjection=glm::ortho(-1.f,1.f,-1.f,1.f,.1f,10.f)*frame.view;
            sprites[0].position.y=100;
            clear();smoke.upload(frame,sprites,0);smoke.draw(0,1);
            check(pixel().r>fogged.r,"Height fog failed to thin at altitude");

            // Deferred model submission preserves its original blending order.
            frame.environment.hazeDensity=0;frame.lighting=false;
            frame.eye={0,0,3};frame.view=glm::lookAt(frame.eye,glm::vec3(0),glm::vec3(0,1,0));
            frame.viewProjection=glm::ortho(-1.f,1.f,-1.f,1.f,.1f,10.f)*frame.view;
            av::ModelRenderer model(argv[1],256,true);
            av::Aircraft aircraft;
            check(model.load(std::filesystem::path(argv[2])/"blend.gltf"),"Blend fixture");
            clear();model.draw(frame,aircraft,glm::mat4(1),false,-1,0);
            const auto direct=pixel();
            clear();model.draw(frame,aircraft,glm::mat4(1),false,-1,0,true);
            check(glm::length(pixel())==0 && model.transparentCount()==2,"Blend primitive was drawn before the transparent pass");
            check(model.transparentDepth(0)>model.transparentDepth(1),"Blend primitive order");
            glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);
            model.drawTransparent(0);model.drawTransparent(1);
            check(glm::length(pixel()-direct)<.003f,"Deferred blending changed the model appearance");
            glDepthMask(GL_TRUE);glDisable(GL_BLEND);
            check(glGetError()==GL_NO_ERROR,"OpenGL state/error in smoke and fog pass");
            glDeleteTextures(1,&sampledDepth);glDeleteTextures(1,&colour);
            glDeleteRenderbuffers(1,&depth);glDeleteFramebuffers(1,&fbo);
            std::cout<<"PASS: premultiplied overlap, depth occlusion/writes, soft intersections, uniform/height fog rain streak occlusion and deferred model transparency\n";
        }
        glfwDestroyWindow(window);glfwTerminate();
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"FAIL: "<<e.what()<<'\n';
        if(window)glfwDestroyWindow(window);
        glfwTerminate();return 1;
    }
}

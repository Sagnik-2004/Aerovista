#include <glad/gl.h>
#include "core/Window.hpp"
#include "core/Log.hpp"
#include "render/Quality.hpp"
#include <sstream>
#include <stdexcept>
#include <cstdlib>

namespace av {
namespace {
void glfwError(int code,const char* text) { log::error("GLFW "+std::to_string(code)+": "+(text?text:"unknown")); }
std::string glString(GLenum name) { const auto* s=glGetString(name); return s?reinterpret_cast<const char*>(s):"unavailable"; }
}
Window::Window(const Config& config,Input& input,bool hidden):input_(input) {
    glfwSetErrorCallback(glfwError);
    // Explicit opt-in for automated captures on machines without a display.
    // Normal desktop/WSL launches always keep the native window backend.
    const bool offscreen=hidden&&std::getenv("AEROVISTA_HEADLESS");
#ifdef GLFW_PLATFORM_NULL
    if(offscreen)glfwInitHint(GLFW_PLATFORM,GLFW_PLATFORM_NULL);
#endif
    if(!glfwInit()) throw std::runtime_error("GLFW initialisation failed. Start from a graphical desktop; check DISPLAY/Wayland and glxinfo -B.");
    if(offscreen)glfwWindowHint(GLFW_CONTEXT_CREATION_API,GLFW_OSMESA_CONTEXT_API);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3); glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT,offscreen?GLFW_FALSE:GLFW_TRUE);
    glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
    // The HDR scene owns MSAA. Sampling only the final window cannot smooth
    // geometry already rasterised into a single-sample offscreen texture.
    glfwWindowHint(GLFW_SAMPLES,0);
    handle_=glfwCreateWindow(config.width,config.height,"AeroVista 0.10.2 | World and stability",nullptr,nullptr);
    if(!handle_) { glfwTerminate(); throw std::runtime_error("Cannot create an OpenGL 3.3 Core window. Check the graphics driver."); }
    glfwMakeContextCurrent(handle_);
    const int version=gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress));
    if(!version || GLAD_VERSION_MAJOR(version)<3 || (GLAD_VERSION_MAJOR(version)==3 && GLAD_VERSION_MINOR(version)<3)) {
        glfwDestroyWindow(handle_);handle_=nullptr;glfwTerminate();throw std::runtime_error("GLAD failed to load OpenGL 3.3 functions");
    }
    glfwSetWindowUserPointer(handle_,this);
    if(!offscreen)glfwSetWindowSizeLimits(handle_,640,360,GLFW_DONT_CARE,GLFW_DONT_CARE);
    glfwSetKeyCallback(handle_,[](GLFWwindow* w,int key,int,int action,int) { static_cast<Window*>(glfwGetWindowUserPointer(w))->input_.keyEvent(key,action); });
    glfwSetMouseButtonCallback(handle_,[](GLFWwindow* w,int button,int action,int) { static_cast<Window*>(glfwGetWindowUserPointer(w))->input_.mouseButtonEvent(button,action); });
    glfwSetCursorPosCallback(handle_,[](GLFWwindow* w,double x,double y) { static_cast<Window*>(glfwGetWindowUserPointer(w))->input_.cursorEvent(x,y); });
    glfwSetScrollCallback(handle_,[](GLFWwindow* w,double,double y) { static_cast<Window*>(glfwGetWindowUserPointer(w))->input_.scrollEvent(y); });
    glfwSetWindowFocusCallback(handle_,[](GLFWwindow* w,int) { static_cast<Window*>(glfwGetWindowUserPointer(w))->input_.clear(); });
    setVsync(config.vsync);
    log::info(driverReport());
    const auto renderer=glString(GL_RENDERER);
    if(renderer.find("llvmpipe")!=std::string::npos || renderer.find("softpipe")!=std::string::npos) log::warn("Software renderer detected. This can verify rendering, but is not a laptop performance benchmark.");
}
Window::~Window() { if(handle_) glfwDestroyWindow(handle_); glfwTerminate(); }
bool Window::softwareRenderer()const{
    const auto name=glString(GL_RENDERER);
    return Quality::softwareDriver(name);
}
std::string Window::driverReport() const {
    std::ostringstream s;
    s << "GPU vendor: " << glString(GL_VENDOR) << "\nRenderer: " << glString(GL_RENDERER)
      << "\nOpenGL: " << glString(GL_VERSION) << "\nGLSL: " << glString(GL_SHADING_LANGUAGE_VERSION)
      << "\nGLFW: " << glfwGetVersionString();
    return s.str();
}
}

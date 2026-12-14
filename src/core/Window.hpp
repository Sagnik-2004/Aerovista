#pragma once
#include "core/Config.hpp"
#include "core/Input.hpp"
#include <string>

namespace av {
class Window {
public:
    Window(const Config& config,Input& input,bool hidden);
    ~Window();
    Window(const Window&)=delete;
    Window& operator=(const Window&)=delete;
    GLFWwindow* handle() const { return handle_; }
    bool closing() const { return glfwWindowShouldClose(handle_)!=0; }
    bool focused() const { return glfwGetWindowAttrib(handle_,GLFW_FOCUSED)!=0; }
    void show(){glfwShowWindow(handle_);}
    void close() { glfwSetWindowShouldClose(handle_,GLFW_TRUE); }
    void setVsync(bool enabled) { glfwSwapInterval(enabled ? 1 : 0); }
    void size(int& w,int& h) const { glfwGetFramebufferSize(handle_,&w,&h); }
    void swap() { glfwSwapBuffers(handle_); }
    std::string driverReport() const;
    bool softwareRenderer() const;
private:
    GLFWwindow* handle_=nullptr;
    Input& input_;
};
}

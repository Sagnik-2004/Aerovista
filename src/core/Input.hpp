#pragma once
#include <array>
#include <cmath>
#include <algorithm>
#include <GLFW/glfw3.h>

namespace av {
class Input {
public:
    void beginFrame();
    void keyEvent(int key,int action);
    void mouseButtonEvent(int button,int action);
    void cursorEvent(double x,double y);
    void scrollEvent(double y) { if(std::isfinite(y))scroll_=std::clamp(scroll_+y,-1000.,1000.); }
    void clear();
    bool held(int key) const;
    bool pressed(int key) const;
    bool released(int key) const;
    bool mouseHeld(int button) const;
    bool mousePressed(int button) const;
    double mouseDx() const { return dx_; }
    double mouseDy() const { return dy_; }
    double scroll() const { return scroll_; }
private:
    std::array<bool,GLFW_KEY_LAST+1> held_{},pressed_{},released_{};
    std::array<bool,GLFW_MOUSE_BUTTON_LAST+1> buttons_{};
    std::array<bool,GLFW_MOUSE_BUTTON_LAST+1> buttonPress_{};
    bool cursorKnown_=false;
    double x_=0,y_=0,dx_=0,dy_=0,scroll_=0;
};
}

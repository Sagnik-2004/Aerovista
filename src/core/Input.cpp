#include "core/Input.hpp"
namespace av {
void Input::beginFrame() { pressed_.fill(false); released_.fill(false); buttonPress_.fill(false); dx_=dy_=scroll_=0; }
void Input::keyEvent(int key,int action) {
    if(key<0 || key>GLFW_KEY_LAST) return;
    if(action==GLFW_PRESS) { if(!held_[key]) pressed_[key]=true; held_[key]=true; }
    else if(action==GLFW_RELEASE) { if(held_[key]) released_[key]=true; held_[key]=false; }
}
void Input::mouseButtonEvent(int button,int action) {
    if(button>=0 && button<=GLFW_MOUSE_BUTTON_LAST) {
        if(action==GLFW_PRESS&&!buttons_[button])buttonPress_[button]=true;
        buttons_[button]=action!=GLFW_RELEASE;
    }
}
void Input::cursorEvent(double x,double y) {
    if(!std::isfinite(x)||!std::isfinite(y)){cursorKnown_=false;return;}
    if(cursorKnown_) { dx_+=x-x_; dy_+=y-y_; }
    x_=x; y_=y; cursorKnown_=true;
}
void Input::clear() { held_.fill(false); pressed_.fill(false); released_.fill(false); buttons_.fill(false); buttonPress_.fill(false); cursorKnown_=false; dx_=dy_=scroll_=0; }
bool Input::held(int key) const { return key>=0 && key<=GLFW_KEY_LAST && held_[key]; }
bool Input::pressed(int key) const { return key>=0 && key<=GLFW_KEY_LAST && pressed_[key]; }
bool Input::released(int key) const { return key>=0 && key<=GLFW_KEY_LAST && released_[key]; }
bool Input::mouseHeld(int b) const { return b>=0 && b<=GLFW_MOUSE_BUTTON_LAST && buttons_[b]; }
bool Input::mousePressed(int b) const { return b>=0 && b<=GLFW_MOUSE_BUTTON_LAST && buttonPress_[b]; }
}

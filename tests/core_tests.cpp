#include "core/Config.hpp"
#include "core/FixedStep.hpp"
#include "core/Input.hpp"
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
void check(bool condition,const char* message) { if(!condition) throw std::runtime_error(message); }
void near(double a,double b,double eps,const char* message) { check(std::abs(a-b)<eps,message); }
}
int main() {
    try {
        // Same physical duration at several render rates must produce the same ticks.
        for(int fps:{30,60,144}) {
            av::FixedStep clock(120,8);double simulated=0;
            for(int i=0;i<fps*10;++i) clock.advance(1.0/fps,[&](double dt) {simulated+=dt;});
            check(clock.ticks()==1200,"Frame-rate-independent tick count failed");near(simulated,10,1e-9,"Simulation duration drifted");
            check(clock.alpha()>=0 && clock.alpha()<1.000001,"Interpolation factor invalid");
        }
        av::FixedStep limited(120,8);int updates=0;
        limited.advance(4,[&](double) {++updates;});
        check(updates==8,"Catch-up is not bounded");check(limited.droppedSeconds()>3.8,"Stall time was not discarded");
        limited.clear();near(limited.alpha(),0,1e-12,"Pause clear retained time");
        limited.advance(std::numeric_limits<double>::quiet_NaN(),[](double) {throw std::runtime_error("NaN dt produced update");});
        limited.advance(-1,[](double) {throw std::runtime_error("Negative dt produced update");});
        av::Input in;in.keyEvent(GLFW_KEY_SPACE,GLFW_PRESS);in.keyEvent(GLFW_KEY_SPACE,GLFW_REPEAT);
        check(in.held(GLFW_KEY_SPACE)&&in.pressed(GLFW_KEY_SPACE),"Press/held state missing");
        in.beginFrame();check(in.held(GLFW_KEY_SPACE)&&!in.pressed(GLFW_KEY_SPACE),"Repeat retriggered toggle");
        in.keyEvent(GLFW_KEY_SPACE,GLFW_RELEASE);check(!in.held(GLFW_KEY_SPACE)&&in.released(GLFW_KEY_SPACE),"Release missing");
        in.beginFrame();in.keyEvent(GLFW_KEY_R,GLFW_PRESS);in.keyEvent(GLFW_KEY_R,GLFW_RELEASE);
        check(in.pressed(GLFW_KEY_R)&&in.released(GLFW_KEY_R)&&!in.held(GLFW_KEY_R),"Quick tap between renders was lost");
        in.keyEvent(-1,GLFW_PRESS);in.keyEvent(GLFW_KEY_LAST+5,GLFW_PRESS);
        in.cursorEvent(100,100);in.cursorEvent(110,93);near(in.mouseDx(),10,1e-9,"Mouse delta X");near(in.mouseDy(),-7,1e-9,"Mouse delta Y");
        in.mouseButtonEvent(GLFW_MOUSE_BUTTON_RIGHT,GLFW_PRESS);in.clear();check(!in.mouseHeld(GLFW_MOUSE_BUTTON_RIGHT)&&!in.held(GLFW_KEY_R),"Focus-loss clear failed");
        const auto stamp=std::chrono::steady_clock::now().time_since_epoch().count();
        const auto file=std::filesystem::temp_directory_path()/("aerovista-test-"+std::to_string(stamp)+".ini");
        {std::ofstream out(file);out<<"[window]\nwidth=960\nheight=540\nvsync=false\n[simulation]\nfixed_hz=120\n";}
        auto c=av::Config::load(file);check(c.width==960&&c.height==540&&!c.vsync,"Config overrides not applied");
        {std::ofstream out(file);out<<"[simulation]\nfixed_hz=nan\n";}
        bool rejected=false;try {av::Config::load(file);} catch(const std::exception&) {rejected=true;}
        check(rejected,"Non-finite frequency accepted");
        {std::ofstream out(file);out<<"[window]\nwidth=1280garbage\n";}
        rejected=false;try {av::Config::load(file);}catch(const std::exception&) {rejected=true;}
        check(rejected,"Trailing config garbage accepted");
        {std::ofstream out(file);out<<"[graphics]\nquality=high\nrender_scale=.8\n";}
        c=av::Config::load(file);check(c.quality=="high"&&std::abs(c.renderScale-.8f)<1e-6,"Graphics config not applied");
        for(const auto* bad:{"quality=invalid","render_scale=nan","render_scale=.4","render_scale=2"}){
            {std::ofstream out(file);out<<"[graphics]\n"<<bad<<"\n";}
            rejected=false;try{av::Config::load(file);}catch(const std::exception&){rejected=true;}
            check(rejected,"Invalid graphics config accepted");
        }
        std::filesystem::remove(file);
        std::cout<<"PASS: fixed-step render-rate invariance, catch-up cap, invalid dt, input edges/repeat/tap/focus, config validation\n";
        return 0;
    } catch(const std::exception& e) {std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}

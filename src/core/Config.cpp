#include "core/Config.hpp"
#include "core/Log.hpp"
#include "render/Quality.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <stdexcept>
#include <string>

namespace av {
namespace {
std::string trim(const std::string& s) {
    const auto a=s.find_first_not_of(" \t\r\n"), b=s.find_last_not_of(" \t\r\n");
    return a==std::string::npos ? "" : s.substr(a,b-a+1);
}
int integer(const std::string& s) {
    std::size_t n=0; int value=std::stoi(s,&n);
    if(n!=s.size()) throw std::runtime_error("expected integer");
    return value;
}
bool boolean(const std::string& s) {
    if(s=="true" || s=="1") return true;
    if(s=="false" || s=="0") return false;
    throw std::runtime_error("expected true or false");
}
}
Config Config::load(const std::filesystem::path& path) {
    Config c; std::ifstream in(path);
    if (!in) throw std::runtime_error("Cannot open config: "+path.string());
    std::string line,section; int number=0;
    while(std::getline(in,line)) {
        ++number;
        line=trim(line.substr(0,line.find_first_of("#;")));
        if(line.empty()) continue;
        if(line.front()=='[' && line.back()==']') { section=trim(line.substr(1,line.size()-2)); continue; }
        const auto equals=line.find('=');
        if(equals==std::string::npos) throw std::runtime_error("Invalid config line "+std::to_string(number));
        const auto key=section+"."+trim(line.substr(0,equals)); const auto value=trim(line.substr(equals+1));
        try {
            if(key=="window.width") c.width=integer(value);
            else if(key=="window.height") c.height=integer(value);
            else if(key=="window.msaa") c.msaa=integer(value);
            else if(key=="window.vsync") c.vsync=boolean(value);
            else if(key=="simulation.fixed_hz") { std::size_t n=0; c.fixedHz=std::stod(value,&n); if(n!=value.size()) throw std::runtime_error("expected number"); }
            else if(key=="simulation.max_catchup_steps") c.maxCatchupSteps=integer(value);
            else if(key=="graphics.quality")c.quality=value;
            else if(key=="graphics.fxaa")c.fxaa=boolean(value);
            else if(key=="graphics.adaptive")c.adaptive=boolean(value);
            else if(key=="graphics.render_scale"){std::size_t n=0;c.renderScale=std::stof(value,&n);if(n!=value.size())throw std::runtime_error("expected number");}
            else if(key=="view.show_panel") c.showPanel=boolean(value);
            else if(key=="view.wireframe") c.wireframe=boolean(value);
            else log::warn("Unknown configuration key: "+key);
        } catch(const std::exception& e) { throw std::runtime_error("Config line "+std::to_string(number)+": "+e.what()); }
    }
    if(c.width<640 || c.width>3840 || c.height<360 || c.height>2160) throw std::runtime_error("Window dimensions outside 640x360 .. 3840x2160");
    if(!std::isfinite(c.fixedHz) || c.fixedHz<30 || c.fixedHz>240) throw std::runtime_error("fixed_hz must be between 30 and 240");
    if(c.maxCatchupSteps<1 || c.maxCatchupSteps>32) throw std::runtime_error("max_catchup_steps must be 1..32");
    if(c.msaa!=0 && c.msaa!=2 && c.msaa!=4 && c.msaa!=8) throw std::runtime_error("msaa must be 0, 2, 4 or 8");
    Quality::fromName(c.quality);
    if(!std::isfinite(c.renderScale)||(c.renderScale!=0&&(c.renderScale<.5f||c.renderScale>1)))throw std::runtime_error("render_scale must be 0 or .5..1");
    return c;
}
}

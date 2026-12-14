#include "core/Controls.hpp"
#include <fstream>
#include <set>
#include <cmath>
#include <stdexcept>

namespace av {
namespace {
const std::map<std::string,int> keys={{"ESCAPE",GLFW_KEY_ESCAPE},{"ENTER",GLFW_KEY_ENTER},{"SPACE",GLFW_KEY_SPACE},{"TAB",GLFW_KEY_TAB},{"UP",GLFW_KEY_UP},{"DOWN",GLFW_KEY_DOWN},{"LEFT",GLFW_KEY_LEFT},{"RIGHT",GLFW_KEY_RIGHT},{"PAGE_UP",GLFW_KEY_PAGE_UP},{"PAGE_DOWN",GLFW_KEY_PAGE_DOWN},{"LEFT_SHIFT",GLFW_KEY_LEFT_SHIFT},{"LEFT_CONTROL",GLFW_KEY_LEFT_CONTROL},{"HOME",GLFW_KEY_HOME},{"END",GLFW_KEY_END}};
std::string trim(const std::string& s) {auto a=s.find_first_not_of(" \t\r\n"),b=s.find_last_not_of(" \t\r\n");return a==std::string::npos?"":s.substr(a,b-a+1);}
}
Controls::Controls() {
    const std::map<std::string,std::string> defaults={
      {"camera_cockpit","1"},{"camera_chase","2"},{"camera_orbit","3"},{"camera_hud","5"},{"camera_window","4"},
      {"toggle_textures","T"},{"toggle_lighting","B"},{"toggle_normals","N"},{"toggle_lights","L"},{"toggle_cycle","O"},{"toggle_panel","F1"},{"toggle_wireframe","F2"},{"toggle_axes","X"},{"pause","SPACE"},
      {"propeller","TAB"},{"reset","R"},{"screenshot","F12"},{"quit","ESCAPE"},{"reload_controls","F5"},
      {"orbit_left","A"},{"orbit_right","D"},{"zoom_in","HOME"},{"zoom_out","END"},{"view_up","U"},{"view_down","J"},
      {"pitch_up","DOWN"},{"pitch_down","UP"},{"roll_left","LEFT"},{"roll_right","RIGHT"},{"yaw_left","Q"},{"yaw_right","E"},
      {"interact","ENTER"},{"walk_sprint","LEFT_SHIFT"},{"toggle_model","F7"},{"cycle_shadows","F8"},{"toggle_smoke","F10"},{"toggle_fog","F11"},{"shadow_debug","F9"},{"brakes","H"},{"parking_brake","P"},{"toggle_demo","F6"},{"throttle_up","W"},{"throttle_down","S"},{"throttle_idle","Z"},{"throttle_full","C"},{"trim_up","I"},{"trim_down","K"},{"trim_reset","V"},{"toggle_flight","M"},{"raise_aircraft","PAGE_UP"},{"lower_aircraft","PAGE_DOWN"},{"gear","G"},{"flaps","F"},{"look_drag","MOUSE_RIGHT"}};
    for(const auto& item:defaults) bindings_[item.first]=parseBinding(item.second);
}
Binding Controls::parseBinding(const std::string& text) {
    if(text=="NONE") return {};
    if(text=="MOUSE_LEFT") return {GLFW_MOUSE_BUTTON_LEFT,true};
    if(text=="MOUSE_RIGHT") return {GLFW_MOUSE_BUTTON_RIGHT,true};
    if(text=="MOUSE_MIDDLE") return {GLFW_MOUSE_BUTTON_MIDDLE,true};
    if(text.size()==1 && ((text[0]>='A'&&text[0]<='Z')||(text[0]>='0'&&text[0]<='9'))) return {text[0],false};
    if(auto it=keys.find(text);it!=keys.end()) return {it->second,false};
    if(text.size()>=2 && text[0]=='F') {
        std::size_t used=0;int n=std::stoi(text.substr(1),&used);
        if(used==text.size()-1 && n>=1 && n<=25) return {GLFW_KEY_F1+n-1,false};
    }
    throw std::invalid_argument("Unknown input binding: "+text);
}
Controls Controls::load(const std::filesystem::path& path) {
    std::ifstream in(path);if(!in) throw std::runtime_error("Cannot read controls: "+path.string());
    Controls result;std::string line,section;std::set<std::string> seen;int number=0;
    while(std::getline(in,line)) {
        ++number;line=trim(line.substr(0,line.find_first_of("#;")));if(line.empty()) continue;
        if(line.front()=='['&&line.back()==']') {section=line.substr(1,line.size()-2);continue;}
        const auto equal=line.find('=');if(equal==std::string::npos) throw std::runtime_error("Invalid controls line "+std::to_string(number));
        const auto key=trim(line.substr(0,equal)),value=trim(line.substr(equal+1));
        try {
            if(!seen.insert(section+"."+key).second) throw std::runtime_error("Duplicate setting: "+key);
            if(section=="bindings") {
                if(!result.bindings_.count(key)) throw std::runtime_error("Unknown action: "+key);
                result.bindings_[key]=parseBinding(value);
            } else if(section=="mouse") {
                if(key=="invert_y") {if(value!="true"&&value!="false") throw std::runtime_error("Expected true or false");result.invertLookY=value=="true";}
                else {
                    std::size_t n=0;float f=std::stof(value,&n);if(n!=value.size()||!std::isfinite(f)||f<=0||f>2) throw std::runtime_error("Sensitivity must be 0 < value <= 2");
                    if(key=="orbit_sensitivity") result.orbitSensitivity=f;
                    else if(key=="look_sensitivity") result.lookSensitivity=f;
                    else throw std::runtime_error("Unknown mouse setting: "+key);
                }
            } else throw std::runtime_error("Unknown controls section: "+section);
        } catch(const std::exception& e) {throw std::runtime_error("Controls line "+std::to_string(number)+": "+e.what());}
    }
    // A copied pre-window-seat controls file explicitly binds HUD to 4. Keep
    // that user's binding and place the unconfigured new action on a free key.
    if(seen.count("bindings.camera_hud")&&!seen.count("bindings.camera_window")&&result.bindings_["camera_hud"].code==GLFW_KEY_4){
        auto& window=result.bindings_["camera_window"];window={-1,false};
        for(int code=GLFW_KEY_5;code<=GLFW_KEY_9;++code){bool free=true;for(const auto& item:result.bindings_)if(!item.second.mouse&&item.second.code==code)free=false;if(free){window={code,false};break;}}
    }
    std::set<std::pair<bool,int>> assigned;
    for(const auto& [name,b]:result.bindings_) if(b.code>=0&&!assigned.insert({b.mouse,b.code}).second) throw std::runtime_error("Duplicate physical binding near action: "+name);
    return result;
}
bool Controls::held(const Input& input,const std::string& action) const {const auto b=bindings_.at(action);return b.code>=0&&(b.mouse?input.mouseHeld(b.code):input.held(b.code));}
bool Controls::pressed(const Input& input,const std::string& action) const {const auto b=bindings_.at(action);return b.code>=0&&(b.mouse?input.mousePressed(b.code):input.pressed(b.code));}
std::string Controls::label(const std::string& action) const {
    const auto b=bindings_.at(action);if(b.code<0)return "NONE";
    if(b.mouse)return b.code==0?"MOUSE_LEFT":b.code==1?"MOUSE_RIGHT":"MOUSE_MIDDLE";
    for(const auto& [name,code]:keys) if(code==b.code)return name;
    if(b.code>=GLFW_KEY_F1&&b.code<=GLFW_KEY_F25)return "F"+std::to_string(b.code-GLFW_KEY_F1+1);
    return std::string(1,static_cast<char>(b.code));
}
}

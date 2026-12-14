#pragma once
#include "core/Input.hpp"
#include <filesystem>
#include <map>
#include <string>

namespace av {
struct Binding {int code=-1;bool mouse=false;};
class Controls {
public:
    Controls();
    static Controls load(const std::filesystem::path& path);
    bool held(const Input& input,const std::string& action) const;
    bool pressed(const Input& input,const std::string& action) const;
    std::string label(const std::string& action) const;
    const std::map<std::string,Binding>& bindings() const {return bindings_;}
    float orbitSensitivity=.25f,lookSensitivity=.15f;
    bool invertLookY=false;
private:
    static Binding parseBinding(const std::string& text);
    std::map<std::string,Binding> bindings_;
};
}

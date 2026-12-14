#include "core/Resources.hpp"
#include <stdexcept>
#include <vector>

namespace av {
std::filesystem::path findResources(const std::filesystem::path& requested,const char* argv0) {
    namespace fs=std::filesystem;
    auto valid=[](const fs::path& p) { return fs::is_regular_file(p/"shaders/basic.vert") && fs::is_regular_file(p/"config/app.ini"); };
    if(!requested.empty()) {
        if(!valid(requested)) throw std::runtime_error("Invalid --resource-root: "+requested.string()+" (expected shaders/basic.vert and config/app.ini)");
        return fs::absolute(requested);
    }
    std::error_code ec;
    fs::path executable=fs::read_symlink("/proc/self/exe",ec);
    if(ec) executable=fs::absolute(argv0);
    const auto dir=executable.parent_path();
    const std::vector<fs::path> candidates={dir/"resources",dir/"../share/aerovista",fs::current_path(),fs::current_path()/"resources"};
    for(const auto& p:candidates) if(valid(p)) return fs::weakly_canonical(p);
    throw std::runtime_error("Cannot locate resources. Keep resources/ next to the executable or pass --resource-root /path/to/project");
}
}

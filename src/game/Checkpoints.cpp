#include "game/Checkpoints.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <stdexcept>
#include <cmath>
namespace av {
CheckpointGate::CheckpointGate(glm::dvec3 at,glm::dvec3 forward,double w,double h)
    :centre(at),width(w),height(h) {
    for(double v:{at.x,at.y,at.z,forward.x,forward.y,forward.z,w,h})
        if(!std::isfinite(v))throw std::invalid_argument("Non-finite checkpoint");
    if(glm::length(forward)<1e-6||w<10||h<10||w>2000||h>2000)
        throw std::invalid_argument("Invalid checkpoint direction or dimensions");
    normal=glm::normalize(forward);
    const auto reference=std::abs(normal.y)>.95?glm::dvec3(1,0,0):glm::dvec3(0,1,0);
    right=glm::normalize(glm::cross(normal,reference));
    up=glm::normalize(glm::cross(right,normal));
}
glm::mat4 CheckpointGate::matrix() const {
    glm::mat4 m(1);
    m[0]=glm::vec4(glm::vec3(right),0);m[1]=glm::vec4(glm::vec3(up),0);
    m[2]=glm::vec4(glm::vec3(-normal),0);m[3]=glm::vec4(glm::vec3(centre),1);
    return m;
}
CheckpointCourse CheckpointCourse::load(const std::filesystem::path& path) {
    std::ifstream input(path);
    if(!input)throw std::runtime_error("Cannot read checkpoints: "+path.string());
    std::vector<CheckpointGate> gates;
    for(std::string line;std::getline(input,line);) {
        line=line.substr(0,line.find('#'));
        if(line.find_first_not_of(" \r\t")==std::string::npos)continue;
        std::replace(line.begin(),line.end(),',',' ');
        std::istringstream row(line);glm::dvec3 at,normal;double width,height;std::string extra;
        if(!(row>>at.x>>at.y>>at.z>>normal.x>>normal.y>>normal.z>>width>>height)||(row>>extra))
            throw std::runtime_error("Checkpoint rows require x,y,z,nx,ny,nz,width,height");
        gates.emplace_back(at,normal,width,height);
        if(gates.size()>128)throw std::runtime_error("Checkpoint limit is 128");
    }
    if(gates.empty())throw std::runtime_error("Checkpoint course is empty");
    return CheckpointCourse(std::move(gates));
}
unsigned CheckpointCourse::advance(glm::dvec3 from,glm::dvec3 to) {
    for(int i=0;i<3;++i)if(!std::isfinite(from[i])||!std::isfinite(to[i]))return 0;
    unsigned passed=0;
    glm::dvec3 start=from;
    while(next_<gates_.size()) {
        const auto& gate=gates_[next_];
        const double a=glm::dot(start-gate.centre,gate.normal),b=glm::dot(to-gate.centre,gate.normal);
        if(a<-.25)armed_=true;
        if(!armed_||a>0||b<=0||b-a<1e-10)break;
        const auto hit=glm::mix(start,to,-a/(b-a));
        const auto offset=hit-gate.centre;
        // The opening reserves a small margin for the aircraft's wings and body.
        if(std::abs(glm::dot(offset,gate.right))>gate.width*.5-4.5 ||
           std::abs(glm::dot(offset,gate.up))>gate.height*.5-1.1)break;
        ++next_;++passed;armed_=false;
        start=hit;
    }
    return passed;
}
}

#pragma once
#include <glm/glm.hpp>
#include <filesystem>
#include <vector>
namespace av {
struct CheckpointGate {
    glm::dvec3 centre{0},normal{0,0,-1},right{1,0,0},up{0,1,0};
    double width=120,height=90;
    CheckpointGate(glm::dvec3 centre,glm::dvec3 normal,double width,double height);
    glm::mat4 matrix() const;
};
class CheckpointCourse {
public:
    CheckpointCourse()=default;
    explicit CheckpointCourse(std::vector<CheckpointGate> gates):gates_(std::move(gates)){}
    static CheckpointCourse load(const std::filesystem::path& path);
    unsigned advance(glm::dvec3 from,glm::dvec3 to);
    void reset() {next_=0;armed_=false;}
    std::size_t next() const {return next_;}
    bool complete() const {return !gates_.empty()&&next_==gates_.size();}
    const std::vector<CheckpointGate>& gates() const {return gates_;}
private:
    std::vector<CheckpointGate> gates_;
    std::size_t next_=0;
    bool armed_=false;
};
}

#pragma once
#include <glm/glm.hpp>
#include <array>
namespace av {
class Frustum {
public:
    explicit Frustum(const glm::mat4& vp){
        glm::vec4 row[4];for(int i=0;i<4;++i)row[i]={vp[0][i],vp[1][i],vp[2][i],vp[3][i]};
        planes_={row[3]+row[0],row[3]-row[0],row[3]+row[1],row[3]-row[1],row[3]+row[2],row[3]-row[2]};
    }
    bool visible(glm::vec3 minimum,glm::vec3 maximum)const{
        for(const auto& p:planes_){
            const glm::vec3 positive{p.x>=0?maximum.x:minimum.x,p.y>=0?maximum.y:minimum.y,p.z>=0?maximum.z:minimum.z};
            if(glm::dot(glm::vec3(p),positive)+p.w<-.001f)return false;
        }return true;
    }
private:std::array<glm::vec4,6> planes_;
};
}

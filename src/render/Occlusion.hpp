#pragma once
#include <glm/glm.hpp>
#include <array>
#include <vector>
#include <cmath>
namespace av {
// Conservative occlusion by solid, axis-aligned wall/roof faces. A candidate is
// rejected only when all eight corners lie behind and inside one opaque face.
// This needs no GPU readback, queries, or waiting for a previous frame.
class BoxOcclusion {
    struct Face {std::array<glm::vec2,4> screen;int axis;float plane,side;};
    glm::mat4 projection_{1};glm::vec3 eye_{0};std::vector<Face> faces_;
    bool project(glm::vec3 p,glm::vec2& screen)const{
        const auto clip=projection_*glm::vec4(p,1);
        if(clip.w<=.1f)return false;
        screen=glm::vec2(clip)/clip.w;return std::isfinite(screen.x)&&std::isfinite(screen.y);
    }
public:
    void reset(const glm::mat4& projection,glm::vec3 eye){projection_=projection;eye_=eye;faces_.clear();}
    void add(glm::vec3 centre,glm::vec3 half){
        int axis=0;if(half.y<half[axis])axis=1;if(half.z<half[axis])axis=2;
        const int u=(axis+1)%3,v=(axis+2)%3;Face face;face.axis=axis;face.side=eye_[axis]>=centre[axis]?1.f:-1.f;
        face.plane=centre[axis]+half[axis]*face.side;
        const glm::vec2 signs[]={{-1,-1},{1,-1},{1,1},{-1,1}};
        for(int i=0;i<4;++i){auto p=centre;p[axis]=face.plane;p[u]+=signs[i].x*half[u];p[v]+=signs[i].y*half[v];if(!project(p,face.screen[i]))return;}
        const auto a=face.screen[1]-face.screen[0],b=face.screen[3]-face.screen[0];
        if(std::abs(a.x*b.y-a.y*b.x)<1e-6f)return;
        faces_.push_back(face);
    }
    bool hidden(glm::vec3 minimum,glm::vec3 maximum)const{
        for(const auto& face:faces_){
            if(face.side>0?maximum[face.axis]>=face.plane-.02f:minimum[face.axis]<=face.plane+.02f)continue;
            bool contained=true;
            for(int corner=0;corner<8&&contained;++corner){
                glm::vec3 p;for(int axis=0;axis<3;++axis)p[axis]=corner&(1<<axis)?maximum[axis]:minimum[axis];
                glm::vec2 q;if(!project(p,q)){contained=false;break;}
                bool positive=true,negative=true;
                for(int i=0;i<4;++i){const auto a=face.screen[i],edge=face.screen[(i+1)%4]-a,point=q-a;const float cross=edge.x*point.y-edge.y*point.x;positive&=cross>1e-5f;negative&=cross< -1e-5f;}
                contained=positive||negative;
            }
            if(contained)return true;
        }
        return false;
    }
};
}

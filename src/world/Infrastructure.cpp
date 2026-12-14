#include "world/Infrastructure.hpp"
#include "render/Mesh.hpp"
#include <glm/gtc/matrix_transform.hpp>
namespace av {
std::array<Geometry,2> infrastructureGeometry(const Terrain& terrain){
    std::array<Geometry,2> groups;const auto cube=boxGeometry();
    auto add=[&](glm::mat4 model,glm::vec3 colour){auto& g=groups[1];const auto start=static_cast<unsigned>(g.vertices.size());const auto normal=glm::transpose(glm::inverse(glm::mat3(model)));
        for(auto v:cube.vertices){v.position=glm::vec3(model*glm::vec4(v.position,1));v.normal=glm::normalize(normal*v.normal);v.tint=colour;g.vertices.push_back(v);}for(auto i:cube.indices)g.indices.push_back(start+i);};
    auto box=[&](glm::vec3 p,glm::vec3 half,glm::vec3 colour){add(glm::translate(glm::mat4(1),p)*glm::scale(glm::mat4(1),half),colour);};
    auto beam=[&](glm::vec3 a,glm::vec3 b,float radius,glm::vec3 colour){const auto d=b-a;const float length=glm::length(d);const auto y=d/length;auto x=glm::cross(y,glm::vec3(0,0,1));if(glm::length(x)<.01f)x=glm::cross(y,glm::vec3(1,0,0));x=glm::normalize(x);const auto z=glm::cross(x,y);glm::mat4 m(1);m[0]=glm::vec4(x*radius,0);m[1]=glm::vec4(y*length*.5f,0);m[2]=glm::vec4(z*radius,0);m[3]=glm::vec4((a+b)*.5f,1);add(m,colour);};
    for(const auto& b:prepareBridges(terrain)){
        const float cx=b.centre.x,cz=b.centre.y,y=b.level,w=b.halfWidth,span=b.halfSpan;
        box({cx,y-1.24f,cz},{span,1.2f,w},{.22f,.25f,.26f});
        // Shared bridgeSurface defines both the road mesh and physical ramp heights.
        auto& road=groups[0];
        // Include both ramp/deck knots exactly; collision and visible triangles agree.
        const double ends[]={-b.halfSpan-b.ramp,-b.halfSpan,b.halfSpan,b.halfSpan+b.ramp};
        for(int section=0;section<3;++section)for(int i=0;i<32;++i){
            const double x0=b.centre.x+glm::mix(ends[section],ends[section+1],i/32.);
            const double x1=b.centre.x+glm::mix(ends[section],ends[section+1],(i+1)/32.);
            double h0=0,h1=0;glm::dvec3 n0,n1;
            bridgeSurface(b,x0,b.centre.y,h0,n0);bridgeSurface(b,x1,b.centre.y,h1,n1);
            const auto start=static_cast<unsigned>(road.vertices.size());
            road.vertices.push_back({{x0,h0,cz-w},glm::vec3(n0),{x0*.12,(cz-w)*.12},{1,1,1}});
            road.vertices.push_back({{x1,h1,cz-w},glm::vec3(n1),{x1*.12,(cz-w)*.12},{1,1,1}});
            road.vertices.push_back({{x1,h1,cz+w},glm::vec3(n1),{x1*.12,(cz+w)*.12},{1,1,1}});
            road.vertices.push_back({{x0,h0,cz+w},glm::vec3(n0),{x0*.12,(cz+w)*.12},{1,1,1}});
            for(unsigned k:{0u,2u,1u,0u,3u,2u})road.indices.push_back(start+k);
        }
        for(float x:{-220.f,220.f}){
            for(float z:{-w,w})box({cx+x,(y+50-8)*.5f,cz+z},{3,(y+58)*.5f,3},{.32f,.34f,.33f});
            box({cx+x,y+50,cz},{4,2,w+3},{.28f,.31f,.32f});
        }
        for(float side:{-1.f,1.f}){
            for(int i=0;i<64;++i){const float x0=-220+440.f*i/64,x1=-220+440.f*(i+1)/64;
                auto cableY=[&](float x){return y+9+41*(x/220)*(x/220);};
                beam({cx+x0,cableY(x0),cz+side*w},{cx+x1,cableY(x1),cz+side*w},.20f,{.24f,.27f,.29f});
                if(i%4==0)beam({cx+x0,y+1,cz+side*w},{cx+x0,cableY(x0),cz+side*w},.11f,{.3f,.32f,.33f});
            }
            box({cx,y+1,cz+side*(w-.15f)},{span,.12f,.15f},{.54f,.56f,.55f});
        }
    }
    return groups;
}
}

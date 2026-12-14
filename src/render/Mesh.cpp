#include "render/Mesh.hpp"
#include <glm/gtc/constants.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <utility>

namespace av {
namespace {
void triangle(Geometry& g,glm::vec3 a,glm::vec3 b,glm::vec3 c,glm::vec3 outward) {
    if(glm::dot(glm::cross(b-a,c-a),outward)<0) std::swap(b,c);
    const glm::vec3 normal=glm::normalize(glm::cross(b-a,c-a));
    const auto base=static_cast<unsigned int>(g.vertices.size());
    auto uv=[&](glm::vec3 p){const auto n=glm::abs(normal);if(n.y>=n.x&&n.y>=n.z)return glm::vec2(p.x,p.z)*.5f+glm::vec2(.5f);if(n.x>=n.z)return glm::vec2(p.z,p.y)*.5f+glm::vec2(.5f);return glm::vec2(p.x,p.y)*.5f+glm::vec2(.5f);};
    g.vertices.insert(g.vertices.end(),{{a,normal,uv(a)},{b,normal,uv(b)},{c,normal,uv(c)}});
    g.indices.insert(g.indices.end(),{base,base+1,base+2});
}
void quad(Geometry& g,glm::vec3 a,glm::vec3 b,glm::vec3 c,glm::vec3 d,glm::vec3 n) { triangle(g,a,b,c,n);triangle(g,a,c,d,n); }
}
Geometry boxGeometry() {
    Geometry g;
    quad(g,{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1},{0,0,1});
    quad(g,{-1,-1,-1},{-1,1,-1},{1,1,-1},{1,-1,-1},{0,0,-1});
    quad(g,{-1,1,-1},{-1,1,1},{1,1,1},{1,1,-1},{0,1,0});
    quad(g,{-1,-1,-1},{1,-1,-1},{1,-1,1},{-1,-1,1},{0,-1,0});
    quad(g,{1,-1,-1},{1,1,-1},{1,1,1},{1,-1,1},{1,0,0});
    quad(g,{-1,-1,-1},{-1,-1,1},{-1,1,1},{-1,1,-1},{-1,0,0});
    return g;
}
Geometry sphereGeometry(int rings,int sectors) {
    Geometry g;
    for(int r=0;r<=rings;++r) for(int s=0;s<=sectors;++s) {
        const float phi=glm::pi<float>()*static_cast<float>(r)/static_cast<float>(rings);
        const float theta=glm::two_pi<float>()*static_cast<float>(s)/static_cast<float>(sectors);
        const glm::vec3 p{std::sin(phi)*std::cos(theta),std::cos(phi),std::sin(phi)*std::sin(theta)};
        g.vertices.push_back({p,p,{static_cast<float>(s)/sectors,static_cast<float>(r)/rings}});
    }
    auto add=[&](unsigned int a,unsigned int b,unsigned int c) {
        const auto& p=g.vertices[a].position;const auto& q=g.vertices[b].position;const auto& v=g.vertices[c].position;
        if(glm::dot(glm::cross(q-p,v-p),p+q+v)<0) std::swap(b,c);
        g.indices.insert(g.indices.end(),{a,b,c});
    };
    for(int r=0;r<rings;++r) for(int s=0;s<sectors;++s) {
        unsigned int a=r*(sectors+1)+s,b=a+sectors+1;
        if(r>0) add(a,b,a+1);
        if(r<rings-1) add(a+1,b,b+1);
    }
    return g;
}
Geometry cylinderGeometry(int sectors) {
    Geometry g;
    for(int i=0;i<sectors;++i) {
        const float a=glm::two_pi<float>()*i/sectors,b=glm::two_pi<float>()*(i+1)/sectors;
        const glm::vec3 p{std::cos(a),-1,std::sin(a)},q{std::cos(b),-1,std::sin(b)};
        quad(g,p,q,q+glm::vec3(0,2,0),p+glm::vec3(0,2,0),glm::vec3(std::cos(a),0,std::sin(a)));
        triangle(g,{0,-1,0},p,q,{0,-1,0});triangle(g,{0,1,0},p+glm::vec3(0,2,0),q+glm::vec3(0,2,0),{0,1,0});
    }
    return g;
}
Geometry wingGeometry(bool left) {
    Geometry g;
    // One right-side trapezoidal wing; the left is a proper rotation, not mirrored winding.
    const glm::vec3 a{0,-.07f,-.78f},b{4.35f,-.02f,-.1f},c{4.35f,-.02f,.67f},d{0,-.07f,1.05f};
    const glm::vec3 lift{0,.14f,0};
    quad(g,a+lift,b+lift,c+lift,d+lift,{0,1,0});quad(g,a,d,c,b,{0,-1,0});
    quad(g,a,b,b+lift,a+lift,{0,0,-1});quad(g,d+lift,c+lift,c,d,{0,0,1});
    quad(g,b,c,c+lift,b+lift,{1,0,0});quad(g,a+lift,d+lift,d,a,{-1,0,0});
    if(left){
        for(auto& v:g.vertices){v.position.x=-v.position.x;v.normal.x=-v.normal.x;}
        for(std::size_t i=0;i<g.indices.size();i+=3)std::swap(g.indices[i+1],g.indices[i+2]);
    }
    return g;
}
Geometry finGeometry() {
    Geometry g;
    const glm::vec3 a{-.07f,0,-.7f},b{-.07f,1.55f,.28f},c{-.07f,1.35f,.85f},d{-.07f,0,1.15f};
    const glm::vec3 width{.14f,0,0};
    quad(g,a,b,c,d,{-1,0,0});quad(g,a+width,d+width,c+width,b+width,{1,0,0});
    quad(g,a+width,b+width,b,a,{0,0,-1});quad(g,b+width,c+width,c,b,{0,1,0});
    quad(g,c+width,d+width,d,c,{0,0,1});quad(g,d+width,a+width,a,d,{0,-1,0});return g;
}
Mesh::Mesh(const Geometry& g):count_(static_cast<GLsizei>(g.indices.size())) {
    if(g.vertices.empty() || g.indices.empty()) throw std::runtime_error("Cannot upload an empty mesh");
    glGenVertexArrays(1,&vao_);glGenBuffers(1,&vbo_);glGenBuffers(1,&ebo_);glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER,vbo_);glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(g.vertices.size()*sizeof(Vertex)),g.vertices.data(),GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ebo_);glBufferData(GL_ELEMENT_ARRAY_BUFFER,static_cast<GLsizeiptr>(g.indices.size()*sizeof(unsigned int)),g.indices.data(),GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(offsetof(Vertex,position)));
    glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(offsetof(Vertex,normal)));
    glEnableVertexAttribArray(2);glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(offsetof(Vertex,uv)));
    glEnableVertexAttribArray(3);glVertexAttribPointer(3,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(offsetof(Vertex,tint)));
    glBindVertexArray(0);
}
Mesh::~Mesh() { release(); }
void Mesh::release() { if(ebo_) glDeleteBuffers(1,&ebo_);if(vbo_) glDeleteBuffers(1,&vbo_);if(vao_) glDeleteVertexArrays(1,&vao_);vao_=vbo_=ebo_=0; }
Mesh::Mesh(Mesh&& o) noexcept { *this=std::move(o); }
Mesh& Mesh::operator=(Mesh&& o) noexcept {
    if(this!=&o) { release();vao_=std::exchange(o.vao_,0);vbo_=std::exchange(o.vbo_,0);ebo_=std::exchange(o.ebo_,0);count_=o.count_; }
    return *this;
}
void Mesh::draw() const { glBindVertexArray(vao_);glDrawElements(GL_TRIANGLES,count_,GL_UNSIGNED_INT,nullptr); }
}

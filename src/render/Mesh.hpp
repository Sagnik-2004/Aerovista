#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <vector>
#include "render/Geometry.hpp"

namespace av {
Geometry boxGeometry();
Geometry sphereGeometry(int rings=16,int sectors=24);
Geometry cylinderGeometry(int sectors=20);
Geometry wingGeometry(bool left=false);
Geometry finGeometry();
class Mesh {
public:
    explicit Mesh(const Geometry& geometry);
    ~Mesh();
    Mesh(const Mesh&)=delete;
    Mesh& operator=(const Mesh&)=delete;
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;
    void draw() const;
    int triangles() const { return count_/3; }
private:
    void release();
    GLuint vao_=0,vbo_=0,ebo_=0; GLsizei count_=0;
};
}

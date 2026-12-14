#pragma once
#include "world/Forest.hpp"
#include "render/Shader.hpp"
#include "render/Mesh.hpp"
#include "render/Occlusion.hpp"
#include <memory>
namespace av {
struct RenderFrame;
class ForestRenderer {
public:
    ForestRenderer(const std::filesystem::path& root,const Terrain& terrain,bool low,bool software=false);
    ~ForestRenderer();
    void draw(const RenderFrame& frame,int& draws,int& triangles,const BoxOcclusion* occlusion=nullptr);
    void shadow(const glm::mat4& projection,int& draws,int& triangles);
    glm::vec3 location(glm::vec2 near)const;
    std::size_t count()const{return forest_.count();}
private:
    Shader shader_,depth_;Forest forest_;bool low_,software_;std::size_t budget_=32000;GLuint buffer_=0;
    struct TreeMesh;std::array<std::unique_ptr<TreeMesh>,12> meshes_;
    std::array<std::vector<TreeInstance>,12> instances_;
};
}

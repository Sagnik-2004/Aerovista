#include "render/GrassRenderer.hpp"
#include "render/Renderer.hpp"
#include "render/Frustum.hpp"
#include "render/Fog.hpp"
#include "assets/ModelAsset.hpp"
#include "core/Log.hpp"
#include <cstddef>
#include <algorithm>
#include <cmath>
namespace av {
struct GrassRenderer::BladeMesh {
    struct Vertex {glm::vec3 position,normal;glm::vec2 uv;};
    GLuint vao=0,vertices=0,indices=0;GLsizei count=0;
    BladeMesh(const ModelPrimitive& source,GLuint instances){
        std::vector<Vertex> data;for(const auto& v:source.vertices)data.push_back({v.position,v.normal,v.uv});count=static_cast<GLsizei>(source.indices.size());
        glGenVertexArrays(1,&vao);glBindVertexArray(vao);glGenBuffers(1,&vertices);glBindBuffer(GL_ARRAY_BUFFER,vertices);glBufferData(GL_ARRAY_BUFFER,data.size()*sizeof(Vertex),data.data(),GL_STATIC_DRAW);
        const std::size_t offsets[]={offsetof(Vertex,position),offsetof(Vertex,normal),offsetof(Vertex,uv)};
        for(int i=0;i<3;++i){glEnableVertexAttribArray(i);glVertexAttribPointer(i,i==2?2:3,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<const void*>(offsets[i]));}
        glGenBuffers(1,&indices);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,indices);glBufferData(GL_ELEMENT_ARRAY_BUFFER,source.indices.size()*sizeof(unsigned),source.indices.data(),GL_STATIC_DRAW);
        glBindBuffer(GL_ARRAY_BUFFER,instances);const std::size_t placement[]={offsetof(GrassInstance,placement),offsetof(GrassInstance,orientation),offsetof(GrassInstance,variation)};
        for(int i=0;i<3;++i){glEnableVertexAttribArray(i+3);glVertexAttribPointer(i+3,4,GL_FLOAT,GL_FALSE,sizeof(GrassInstance),reinterpret_cast<const void*>(placement[i]));glVertexAttribDivisor(i+3,1);}
        glBindVertexArray(0);
    }
    ~BladeMesh(){if(indices)glDeleteBuffers(1,&indices);if(vertices)glDeleteBuffers(1,&vertices);if(vao)glDeleteVertexArrays(1,&vao);}
    void draw(std::size_t instances)const{glBindVertexArray(vao);glDrawElementsInstanced(GL_TRIANGLES,count,GL_UNSIGNED_INT,nullptr,static_cast<GLsizei>(instances));}
};
GrassRenderer::GrassRenderer(const std::filesystem::path& root,const Terrain& terrain,bool low)
    :shader_(root/"shaders/grass.vert",root/"shaders/grass.frag"),field_(terrain,low?12:20),low_(low),capacity_(low?1600:6500){
    glGenBuffers(1,&instances_);glBindBuffer(GL_ARRAY_BUFFER,instances_);glBufferData(GL_ARRAY_BUFFER,capacity_*sizeof(GrassInstance),nullptr,GL_STREAM_DRAW);
    world_.reserve(capacity_);visible_.reserve(capacity_);near_.reserve(1000);
    ModelCache cache;const auto asset=cache.load(root/"assets/models/grass/meadow.gltf");
    for(const auto& node:asset->nodes)if(!node.primitives.empty()){
        if(node.name=="grass.base")base_=std::make_unique<BladeMesh>(asset->primitives[node.primitives[0]],instances_);
        if(node.name=="grass.detail")detail_=std::make_unique<BladeMesh>(asset->primitives[node.primitives[0]],instances_);
    }
    if(!base_||!detail_)throw std::runtime_error("Grass asset is missing base or detail geometry");
    log::info("3D grass assets loaded: persistent curved blades and near-detail mesh; instanced, terrain-aligned and bounded");
}
GrassRenderer::~GrassRenderer(){detail_.reset();base_.reset();if(instances_)glDeleteBuffers(1,&instances_);}
void GrassRenderer::upload(const std::vector<GrassInstance>& data){
    glBindBuffer(GL_ARRAY_BUFFER,instances_);glBufferData(GL_ARRAY_BUFFER,capacity_*sizeof(GrassInstance),nullptr,GL_STREAM_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER,0,data.size()*sizeof(GrassInstance),data.data());
}
GrassDrawStats GrassRenderer::draw(const RenderFrame& frame){
    GrassDrawStats stats;if(frame.normals||frame.wireframe)return stats;
    const float radius=low_?40.f:75.f;field_.nearby(frame.eye,radius,capacity_*4,world_);visible_.clear();near_.clear();
    const Frustum frustum(frame.viewProjection);const auto origin=frame.hasProjection?frame.preciseEye:glm::dvec3(frame.eye);
    for(auto instance:world_){const glm::vec3 p(instance.placement);
        if(frame.culling&&!frustum.visible(p-glm::vec3(.4f,.05f,.4f),p+glm::vec3(.4f,.8f,.4f)))continue;
        if(visible_.size()>=capacity_)break;
        const float distance=glm::length(p-frame.eye);const auto relative=glm::vec3(glm::dvec3(p)-origin);
        instance.placement={relative,instance.placement.w};visible_.push_back(instance);if(distance<(low_?17.f:24.f))near_.push_back(instance);
    }
    if(visible_.empty())return stats;
    shader_.use();frame.shadow.uniforms(shader_);setFogUniforms(shader_,frame.environment);
    const auto projection=frame.hasProjection?frame.projection:glm::mat4(glm::dmat4(frame.viewProjection)*glm::inverse(glm::dmat4(frame.view)));
    shader_.set("uRelativeVP",projection*glm::mat4(glm::mat3(frame.view)));
    shader_.set("uEye",frame.eye);shader_.set("uSunDirection",frame.environment.sunDirection);shader_.set("uSunColour",frame.environment.sunColour);shader_.set("uAmbient",frame.lighting?frame.environment.ambient:glm::vec3(1));shader_.set("uSunStrength",frame.lighting?frame.environment.sunStrength:0.f);
    shader_.set("uWind",frame.actualWind);shader_.set("uTime",static_cast<float>(std::fmod(frame.seconds*.8,6.283185307179586)));
    shader_.set("uRange",radius);shader_.set("uDetailRange",low_?17.f:24.f);shader_.set("uWetness",frame.weather.rain);
    glDisable(GL_CULL_FACE);glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);
    shader_.set("uDetail",0);upload(visible_);base_->draw(visible_.size());++stats.draws;stats.triangles+=static_cast<int>(visible_.size())*base_->count/3;
    if(!near_.empty()){shader_.set("uDetail",1);upload(near_);detail_->draw(near_.size());++stats.draws;stats.triangles+=static_cast<int>(near_.size())*detail_->count/3;}
    stats.instances=static_cast<int>(visible_.size());glEnable(GL_CULL_FACE);return stats;
}
}

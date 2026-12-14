#include "render/SmokeRenderer.hpp"
#include "render/Renderer.hpp"
#include "render/Fog.hpp"
#include <cstddef>
#include <stdexcept>
namespace av {
SmokeRenderer::SmokeRenderer(const std::filesystem::path& root, std::size_t capacity)
    : shader_(root/"shaders/smoke.vert",root/"shaders/smoke.frag"),atlasCache_(capacity<=3072?1024:2048,1), capacity_(capacity) {
    explosionAtlas_=atlasCache_.load(root/"assets/effects/explosions.png");
    glGenVertexArrays(1,&vao_);
    glGenBuffers(1,&buffer_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER,buffer_);
    glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(capacity*sizeof(SmokeSprite)),nullptr,GL_STREAM_DRAW);
    for (unsigned i=0;i<10;++i) {
        glEnableVertexAttribArray(i);
        glVertexAttribDivisor(i,1);
    }
    glBindVertexArray(0);
}
SmokeRenderer::~SmokeRenderer() {
    glDeleteBuffers(1,&buffer_);
    glDeleteVertexArrays(1,&vao_);
}
void SmokeRenderer::upload(const RenderFrame& frame, const std::vector<SmokeSprite>& sprites, GLuint opaqueDepth) {
    if (sprites.size()>capacity_) throw std::runtime_error("Smoke GPU capacity exceeded");
    glBindBuffer(GL_ARRAY_BUFFER,buffer_);
    // Orphan storage instead of waiting for the previous frame to finish reading it.
    glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(capacity_*sizeof(SmokeSprite)),nullptr,GL_STREAM_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER,0,static_cast<GLsizeiptr>(sprites.size()*sizeof(SmokeSprite)),sprites.data());
    shader_.use();
    shader_.set("uViewProjection",frame.hasProjection?frame.projection*glm::mat4(glm::mat3(frame.view)):frame.viewProjection);shader_.set("uRasterOrigin",frame.hasProjection?frame.eye:glm::vec3(0));
    shader_.set("uView",frame.view);
    const auto projection=frame.hasProjection?frame.projection:glm::mat4(glm::dmat4(frame.viewProjection)*glm::inverse(glm::dmat4(frame.view)));
    shader_.set("uInverseProjection",glm::inverse(projection));
    shader_.set("uEye",frame.eye);
    shader_.set("uSmokeLight",glm::vec3(.64f)*(frame.environment.ambient +
                frame.environment.sunColour*frame.environment.sunStrength*.32f));
    shader_.set("uRainLight",frame.environment.ambient+frame.environment.sunColour*frame.environment.sunStrength*.18f);
    shader_.set("uExplosionAtlas",6);explosionAtlas_->bind(6);glBindSampler(6,0);
    shader_.set("uSoft",opaqueDepth?1:0);
    shader_.set("uOpaqueDepth",7);
    setFogUniforms(shader_,frame.environment);
    glActiveTexture(GL_TEXTURE7);
    glBindSampler(7,0);
    glBindTexture(GL_TEXTURE_2D,opaqueDepth);
    glActiveTexture(GL_TEXTURE0);
}
void SmokeRenderer::draw(std::size_t first, std::size_t count) {
    if (!count) return;
    shader_.use();
    glDisable(GL_CULL_FACE);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER,buffer_);
    const std::size_t offsets[]={offsetof(SmokeSprite,position),offsetof(SmokeSprite,radius),
                                 offsetof(SmokeSprite,opacity),offsetof(SmokeSprite,angle),offsetof(SmokeSprite,streak),offsetof(SmokeSprite,tint),offsetof(SmokeSprite,emissive),offsetof(SmokeSprite,kind),offsetof(SmokeSprite,animation),offsetof(SmokeSprite,seed)};
    for (unsigned i=0;i<10;++i)
        glVertexAttribPointer(i,i==0||i==4||i==5?3:1,GL_FLOAT,GL_FALSE,sizeof(SmokeSprite),
                              reinterpret_cast<const void*>(first*sizeof(SmokeSprite)+offsets[i]));
    glDrawArraysInstanced(GL_TRIANGLES,0,6,static_cast<GLsizei>(count));
}
}

#include "render/SunShadow.hpp"
#include <algorithm>
#include <stdexcept>
namespace av {
namespace { constexpr int shadowUnit = 6; }

void ShadowSample::uniforms(Shader& shader) const {
    shader.set("uShadowMap", shadowUnit);
    shader.set("uShadowQuality", static_cast<int>(quality));
    if (quality == ShadowQuality::Off) return;
    shader.set("uLightVP", projection.matrix);
    shader.set("uShadowBias", bias * projection.texelMetres / ShadowProjection::depth);
}

SunShadow::SunShadow(const std::filesystem::path& root)
    : depthShader(root/"shaders/depth.vert", root/"shaders/depth.frag"),
      debugShader_(root/"shaders/depth_view.vert", root/"shaders/depth_view.frag") {
    glGenSamplers(1, &compareSampler_);
    glSamplerParameteri(compareSampler_, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glSamplerParameteri(compareSampler_, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glSamplerParameteri(compareSampler_, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glSamplerParameteri(compareSampler_, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glSamplerParameteri(compareSampler_, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
    glSamplerParameteri(compareSampler_, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
}
SunShadow::~SunShadow() {
    glDeleteSamplers(1, &compareSampler_);
    glDeleteTextures(1, &texture_);
    glDeleteFramebuffers(1, &framebuffer_);
}
void SunShadow::resize(int resolution) {
    if (size_ == resolution) return;
    if (!texture_) glGenTextures(1, &texture_);
    if (!framebuffer_) glGenFramebuffers(1, &framebuffer_);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, resolution, resolution, 0,
                 GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, texture_, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        throw std::runtime_error("Cannot create sun depth framebuffer");
    size_ = resolution;
}
ShadowSample SunShadow::begin(glm::vec3 focus, glm::vec3 sun, ShadowQuality quality, float bias) {
    glActiveTexture(GL_TEXTURE0 + shadowUnit);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    resize(quality == ShadowQuality::High ? 1024 : 512);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_);
    glViewport(0, 0, size_, size_);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_CULL_FACE);
    glEnable(GL_POLYGON_OFFSET_FILL);
    // High samples neighbours one texel farther out on sloping receivers.
    glPolygonOffset(quality == ShadowQuality::High ? 2.75f : 1.25f, 2.f);
    glClear(GL_DEPTH_BUFFER_BIT);
    ShadowSample sample{fitSunShadow(focus, sun, size_), quality, bias};
    depthShader.use();depthShader.set("uDamage",glm::vec4(0));
    depthShader.set("uLightVP", sample.projection.matrix);
    depthShader.set("uMasked", 0);
    depthShader.set("uAlbedo", 0);
    return sample;
}
void SunShadow::end() {
    glDisable(GL_POLYGON_OFFSET_FILL);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glActiveTexture(GL_TEXTURE0 + shadowUnit);
    glBindTexture(GL_TEXTURE_2D, texture_);
    glBindSampler(shadowUnit, compareSampler_);
    glActiveTexture(GL_TEXTURE0);
}
void SunShadow::debugView(int width, int height, GLuint vao) {
    // Keep the depth image square, including when the scene is upscaled.
    const int side = std::min(width, height);
    glClearColor(.025f,.025f,.025f,1);
    glClear(GL_COLOR_BUFFER_BIT);
    glViewport((width-side)/2, (height-side)/2, side, side);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture_); // unit zero uses raw nearest depth
    debugShader_.use();
    debugShader_.set("uDepth", 0);
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindVertexArray(0);
    glUseProgram(0);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glViewport(0,0,width,height);
}
}

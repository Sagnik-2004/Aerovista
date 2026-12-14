#pragma once
#include "render/Shader.hpp"
#include "render/ShadowProjection.hpp"

namespace av {
enum class ShadowQuality { Off, Low, High };
struct ShadowSample {
    ShadowProjection projection;
    ShadowQuality quality = ShadowQuality::Off;
    float bias = 1.f;
    void uniforms(Shader& shader) const;
};

class SunShadow {
public:
    explicit SunShadow(const std::filesystem::path& root);
    ~SunShadow();
    SunShadow(const SunShadow&) = delete;
    SunShadow& operator=(const SunShadow&) = delete;
    ShadowSample begin(glm::vec3 focus, glm::vec3 sun, ShadowQuality quality, float bias);
    void end();
    void debugView(int width, int height, GLuint vao);
    Shader depthShader;
private:
    void resize(int resolution);
    Shader debugShader_;
    GLuint framebuffer_ = 0, texture_ = 0, compareSampler_ = 0;
    int size_ = 0;
};
}

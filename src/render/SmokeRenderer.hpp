#pragma once
#include "effects/Smoke.hpp"
#include "render/Shader.hpp"
#include "render/Texture.hpp"
namespace av {
struct RenderFrame;
class SmokeRenderer {
public:
    SmokeRenderer(const std::filesystem::path& root, std::size_t capacity);
    ~SmokeRenderer();
    SmokeRenderer(const SmokeRenderer&) = delete;
    SmokeRenderer& operator=(const SmokeRenderer&) = delete;
    void upload(const RenderFrame& frame, const std::vector<SmokeSprite>& sprites, GLuint opaqueDepth);
    void draw(std::size_t first, std::size_t count);
private:
    Shader shader_;
    TextureCache atlasCache_;std::shared_ptr<Texture> explosionAtlas_;
    GLuint vao_=0, buffer_=0;
    std::size_t capacity_;
};
}

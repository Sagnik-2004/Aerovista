#pragma once
#include "render/Shader.hpp"
#include "world/Grass.hpp"
#include <memory>
namespace av {
struct RenderFrame;
struct GrassDrawStats {int draws=0,triangles=0,instances=0;};
class GrassRenderer {
public:
    GrassRenderer(const std::filesystem::path& root,const Terrain& terrain,bool low);
    ~GrassRenderer();
    GrassDrawStats draw(const RenderFrame& frame);
private:
    struct BladeMesh;
    Shader shader_;GrassField field_;bool low_;
    GLuint instances_=0;std::size_t capacity_;
    std::unique_ptr<BladeMesh> base_,detail_;
    std::vector<GrassInstance> world_,visible_,near_;
    void upload(const std::vector<GrassInstance>& data);
};
}

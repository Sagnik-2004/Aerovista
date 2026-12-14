#pragma once
#include "assets/ModelAsset.hpp"
#include "render/Shader.hpp"
#include "render/Texture.hpp"
#include <memory>
namespace av {
class Aircraft;struct RenderFrame;
struct ModelDrawStats {int draws=0,triangles=0;glm::mat4 selectedFrame{1};};
class ModelRenderer {
public:
    ModelRenderer(const std::filesystem::path& root,int textureCap,bool low);
    ~ModelRenderer();
    bool load(const std::filesystem::path& path);
    std::shared_ptr<const ModelAsset> asset()const;
    const std::string& status()const{return status_;}
    std::size_t uploads()const{return uploads_;}std::size_t textures()const{return textures_.size();}
    std::size_t cpuLoads()const{return cpu_.loads();}std::size_t cpuHits()const{return cpu_.hits();}
    ModelDrawStats drawDepth(Shader& depth, const RenderFrame& frame, const Aircraft& aircraft,
                             const glm::mat4& placement, bool animate, int clip);
    ModelDrawStats draw(const RenderFrame& frame,const Aircraft& aircraft,const glm::mat4& placement,bool animate,int clip,int selected,bool deferTransparent=false);
    ModelDrawStats drawStatic(const RenderFrame& frame,const glm::mat4& root);
    ModelDrawStats drawStaticDepth(Shader& depth,const glm::mat4& root);
    ModelDrawStats drawPose(const RenderFrame& frame,const glm::mat4& root,const std::vector<glm::mat4>& world);
    ModelDrawStats drawPoseDepth(Shader& depth,const glm::mat4& root,const std::vector<glm::mat4>& world);
    void cachePose(int key,const std::vector<glm::mat4>& world,bool child=false);
    ModelDrawStats drawCachedPose(const RenderFrame& frame,const glm::mat4& root,int key,glm::vec3 shirt,glm::vec3 trousers);
    ModelDrawStats drawCachedPoseDepth(Shader& depth,const glm::mat4& root,int key);
    void trimCache();
    void setGroundEquipment(bool visible){groundEquipment_=visible;}
    void clearTransparent() { transparent_.clear(); }
    std::size_t transparentCount() const { return transparent_.size(); }
    float transparentDepth(std::size_t i) const { return transparent_[i].depth; }
    int drawTransparent(std::size_t i);
private:
    ModelDrawStats drawNodes(const RenderFrame&,const glm::mat4&,const std::vector<glm::mat4>&,int,bool,bool prepared=false);
    ModelDrawStats drawDepthNodes(Shader&,const glm::mat4&,const std::vector<glm::mat4>&,bool prepared=false);
    struct DrawItem {int primitive;glm::mat4 model;float depth;};
    void drawItem(const DrawItem& item);
    void prepareSkin(const std::vector<glm::mat4>& world);
    std::vector<DrawItem> transparent_,solid_;
    struct GpuAsset;
    Shader shader_;int cap_;bool low_;ModelCache cpu_;
    std::unordered_map<std::string,std::shared_ptr<GpuAsset>> models_;
    std::unordered_map<std::string,std::shared_ptr<Texture>> textures_;
    std::shared_ptr<GpuAsset> current_;std::string status_;std::size_t uploads_=0;
    int lastMaterial_=-2;
    bool groundEquipment_=false,cockpitInstruments_=false;
    bool commercialExterior_=false;glm::mat4 bodyInverse_{1};
    bool humanPalette_=false;glm::vec3 humanShirt_{1},humanTrousers_{1};
};
}

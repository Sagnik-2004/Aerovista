#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <filesystem>
#include <vector>
#include <string>
#include <memory>
#include <unordered_map>
namespace av {
struct ModelVertex {glm::vec3 position{0},normal{0,1,0};glm::vec2 uv{0};glm::vec4 colour{1};glm::uvec4 joints{0};glm::vec4 weights{1,0,0,0};};
struct ModelPrimitive {std::vector<ModelVertex> vertices;std::vector<unsigned> indices;int material=-1;glm::vec3 centre{0};};
struct ModelImage {std::string name,mime;std::vector<unsigned char> encoded;};
struct ModelSampler {int minFilter=9987,magFilter=9729,wrapS=10497,wrapT=10497;};
struct ModelTexture {int image=-1;ModelSampler sampler;};
enum class ModelAlpha {Opaque,Mask,Blend};
struct ModelMaterial {
    std::string name;glm::vec4 baseColour{1};glm::vec3 emissive{0};float metallic=1,roughness=1,cutoff=.5;
    int texture=-1,normalTexture=-1,mrTexture=-1,aoTexture=-1,emissiveTexture=-1;
    float normalScale=1,aoStrength=1;
    bool doubleSided=false,unlit=false;ModelAlpha alpha=ModelAlpha::Opaque;
};
struct ModelNode {std::string name;int parent=-1,skin=-1;std::vector<int> children,primitives;glm::mat4 local{1};glm::vec3 translation{0},scale{1};glm::quat rotation{1,0,0,0};};
struct ModelSkin {std::vector<int> joints;std::vector<glm::mat4> inverseBind;};
struct ModelTrack {int node=-1,path=0;bool step=false,cubic=false;std::vector<float> times;std::vector<glm::vec4> values;};
struct ModelAnimation {std::string name;float duration=0;std::vector<ModelTrack> tracks;};
struct ModelAsset {
    std::filesystem::path path;std::vector<ModelPrimitive> primitives;std::vector<ModelNode> nodes;std::vector<int> roots;
    std::vector<ModelMaterial> materials;std::vector<ModelImage> images;std::vector<ModelTexture> textures;std::vector<ModelAnimation> animations;
    std::vector<ModelSkin> skins;
    glm::vec3 minimum{0},maximum{0};std::size_t triangles=0;std::vector<std::string> warnings;
};
// CPU only: no GL context, decoding, uploads or mutable per-instance pose in this cache.
class ModelCache {
public:
    std::shared_ptr<const ModelAsset> load(const std::filesystem::path& path);
    void retain(const std::shared_ptr<const ModelAsset>& asset){assets_.clear();if(asset)assets_.emplace(asset->path.string(),asset);}
    std::size_t loads()const{return loads_;}std::size_t hits()const{return hits_;}std::size_t size()const{return assets_.size();}
private:std::unordered_map<std::string,std::shared_ptr<const ModelAsset>> assets_;std::size_t loads_=0,hits_=0;
};
// Each caller owns its pose; a shared asset is never modified by animation.
std::vector<glm::mat4> modelWorldMatrices(const ModelAsset& asset,float seconds=0,int clip=-1,const std::unordered_map<std::string,glm::mat4>& deltas={});
// Bounded CPU deformation for the single nearby character; rigid aircraft use
// their original buffers. Shadow and colour passes share the deformed mesh.
std::vector<ModelVertex> skinModelPrimitive(const ModelAsset& asset,int node,int primitive,const std::vector<glm::mat4>& world);
}

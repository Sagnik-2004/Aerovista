#include "render/ModelRenderer.hpp"
#include "render/ImageFilter.hpp"
#include "render/Renderer.hpp"
#include "render/Fog.hpp"
#include "render/Frustum.hpp"
#include "flight/Aircraft.hpp"
#include "assets/AircraftRig.hpp"
#include "core/Log.hpp"
#include <stb_image.h>
#include <GLFW/glfw3.h>
#include <cstdint>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <functional>
#include <array>
namespace av {
namespace {
class ModelMesh {
    struct PackedVertex {glm::vec3 position,normal;glm::vec2 uv;glm::vec4 colour;};
    std::vector<PackedVertex> packed_;
    static std::vector<PackedVertex> pack(const std::vector<ModelVertex>& vertices){
        std::vector<PackedVertex> result;result.reserve(vertices.size());for(const auto& v:vertices)result.push_back({v.position,v.normal,v.uv,v.colour});return result;
    }
public:
    explicit ModelMesh(const ModelPrimitive& primitive):count_(static_cast<GLsizei>(primitive.indices.size())){
        glGenVertexArrays(1,&vao_);glGenBuffers(1,&vbo_);glGenBuffers(1,&ebo_);glBindVertexArray(vao_);
        const auto vertices=pack(primitive.vertices);glBindBuffer(GL_ARRAY_BUFFER,vbo_);glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(vertices.size()*sizeof(PackedVertex)),vertices.data(),GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ebo_);glBufferData(GL_ELEMENT_ARRAY_BUFFER,static_cast<GLsizeiptr>(primitive.indices.size()*sizeof(unsigned)),primitive.indices.data(),GL_STATIC_DRAW);
        for(unsigned i=0;i<4;++i){const int sizes[]={3,3,2,4};const std::size_t offsets[]={offsetof(PackedVertex,position),offsetof(PackedVertex,normal),offsetof(PackedVertex,uv),offsetof(PackedVertex,colour)};glEnableVertexAttribArray(i);glVertexAttribPointer(i,sizes[i],GL_FLOAT,GL_FALSE,sizeof(PackedVertex),reinterpret_cast<const void*>(offsets[i]));}
        glBindVertexArray(0);
    }
    ~ModelMesh(){if(ebo_)glDeleteBuffers(1,&ebo_);if(vbo_)glDeleteBuffers(1,&vbo_);if(vao_)glDeleteVertexArrays(1,&vao_);}
    ModelMesh(const ModelMesh&)=delete;ModelMesh& operator=(const ModelMesh&)=delete;
    void draw()const{glBindVertexArray(vao_);glDrawElements(GL_TRIANGLES,count_,GL_UNSIGNED_INT,nullptr);}
    void update(const std::vector<ModelVertex>& vertices){
        packed_.resize(vertices.size());for(std::size_t i=0;i<vertices.size();++i){const auto& v=vertices[i];packed_[i]={v.position,v.normal,v.uv,v.colour};}
        glBindBuffer(GL_ARRAY_BUFFER,vbo_);
        glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(packed_.size()*sizeof(PackedVertex)),packed_.data(),GL_STREAM_DRAW);
    }
private:GLuint vao_=0,vbo_=0,ebo_=0;GLsizei count_=0;
};
std::vector<glm::mat4> posedNodes(const ModelAsset& asset, const RenderFrame& frame,
                                 const Aircraft& aircraft, bool animate, int clip) {
    if(animate&&clip<0){const auto a=aircraft.visualState();const AircraftRigState state{a.propeller,a.aileron,a.elevator,a.rudder,a.gear,a.flaps,a.steering,a.wheel,aircraft.transport,frame.stairsVisible};
        return modelWorldMatrices(asset,static_cast<float>(frame.seconds),-1,aircraftRigDeltas(asset,state));
    }
    return modelWorldMatrices(asset,static_cast<float>(frame.seconds),animate?clip:-1);
}
}
struct ModelRenderer::GpuAsset {
    struct Bounds{glm::vec3 centre,half;};
    struct CachedPose{std::vector<Bounds> bounds;std::vector<std::unique_ptr<ModelMesh>> meshes;std::vector<glm::mat4> world;};
    std::unordered_map<int,CachedPose> poses;
    std::vector<Bounds> bounds;std::vector<glm::mat4> bindPose,lastSkinPose;
    std::shared_ptr<const ModelAsset> source;std::vector<std::unique_ptr<ModelMesh>> meshes;
    std::vector<std::shared_ptr<Texture>> textures,linearTextures;
};
ModelRenderer::ModelRenderer(const std::filesystem::path& root,int cap,bool low):shader_(root/"shaders/imported.vert",root/"shaders/imported.frag"),cap_(cap),low_(low){}
ModelRenderer::~ModelRenderer()=default;
void ModelRenderer::prepareSkin(const std::vector<glm::mat4>& world){
    if(!current_||current_->source->skins.empty()||current_->lastSkinPose==world)return;
    const auto& asset=*current_->source;
    for(std::size_t node=0;node<asset.nodes.size();++node)if(asset.nodes[node].skin>=0)for(int primitive:asset.nodes[node].primitives){
        const auto vertices=skinModelPrimitive(asset,static_cast<int>(node),primitive,world);
        current_->meshes[primitive]->update(vertices);
        glm::vec3 lo(1e9f),hi(-1e9f);for(const auto& v:vertices){lo=glm::min(lo,v.position);hi=glm::max(hi,v.position);}
        current_->bounds[primitive]={(lo+hi)*.5f,(hi-lo)*.5f};
    }
    current_->lastSkinPose=world;
}
ModelDrawStats ModelRenderer::drawPose(const RenderFrame& frame,const glm::mat4& root,const std::vector<glm::mat4>& world){return drawNodes(frame,root,world,-1,false);}
ModelDrawStats ModelRenderer::drawPoseDepth(Shader& depth,const glm::mat4& root,const std::vector<glm::mat4>& world){return drawDepthNodes(depth,root,world);}
void ModelRenderer::cachePose(int key,const std::vector<glm::mat4>& world,bool child){
    if(!current_||current_->poses.count(key))return;
    if(current_->poses.size()>=40)throw std::runtime_error("Crowd pose budget exceeded");
    const auto& asset=*current_->source;GpuAsset::CachedPose pose;pose.world=world;
    pose.meshes.resize(asset.primitives.size());pose.bounds.resize(asset.primitives.size());
    for(std::size_t n=0;n<asset.nodes.size();++n)for(int primitive:asset.nodes[n].primitives){
        auto source=asset.primitives[primitive];source.vertices=skinModelPrimitive(asset,static_cast<int>(n),primitive,world);
        if(child){const auto inverse=glm::inverse(world[n]);const auto centre=(asset.minimum+asset.maximum)*.5f;const float height=asset.maximum.y-asset.minimum.y;
            for(auto& vertex:source.vertices){auto p=glm::vec3(world[n]*glm::vec4(vertex.position,1));const float h=(p.y-asset.minimum.y)/height;
                const float head=glm::smoothstep(.72f,.90f,h),width=glm::mix(.78f,1.12f,head);
                p.x=centre.x+(p.x-centre.x)*width;p.z=centre.z+(p.z-centre.z)*width;
                const float y=h<.52f?h*.9f:h<.85f?.468f+(h-.52f)*1.03f:.8079f+(h-.85f)*1.3f;
                p.y=asset.minimum.y+y*height;vertex.position=inverse*glm::vec4(p,1);
            }
        }
        glm::vec3 lo(1e9f),hi(-1e9f);for(const auto& vertex:source.vertices){lo=glm::min(lo,vertex.position);hi=glm::max(hi,vertex.position);}
        pose.bounds[primitive]={(lo+hi)*.5f,(hi-lo)*.5f};pose.meshes[primitive]=std::make_unique<ModelMesh>(source);
    }
    current_->poses.emplace(key,std::move(pose));
}
ModelDrawStats ModelRenderer::drawCachedPose(const RenderFrame& frame,const glm::mat4& root,int key,glm::vec3 shirt,glm::vec3 trousers){
    if(!current_)return {};
    const auto i=current_->poses.find(key);if(i==current_->poses.end())return {};
    auto& pose=i->second;current_->meshes.swap(pose.meshes);current_->bounds.swap(pose.bounds);
    humanPalette_=true;humanShirt_=shirt;humanTrousers_=trousers;
    const auto stats=drawNodes(frame,root,pose.world,-1,false,true);humanPalette_=false;
    current_->meshes.swap(pose.meshes);current_->bounds.swap(pose.bounds);return stats;
}
ModelDrawStats ModelRenderer::drawCachedPoseDepth(Shader& depth,const glm::mat4& root,int key){
    if(!current_)return {};
    const auto i=current_->poses.find(key);if(i==current_->poses.end())return {};
    auto& pose=i->second;current_->meshes.swap(pose.meshes);current_->bounds.swap(pose.bounds);
    const auto stats=drawDepthNodes(depth,root,pose.world,true);
    current_->meshes.swap(pose.meshes);current_->bounds.swap(pose.bounds);return stats;
}
void ModelRenderer::trimCache(){
    models_.clear();textures_.clear();cpu_.retain(current_?current_->source:nullptr);
    if(!current_)return;
    const auto key=current_->source->path.string();models_.emplace(key,current_);
    for(std::size_t i=0;i<current_->textures.size();++i){if(current_->textures[i])textures_[key+"|colour|"+std::to_string(i)]=current_->textures[i];if(current_->linearTextures[i])textures_[key+"|linear|"+std::to_string(i)]=current_->linearTextures[i];}
}
std::shared_ptr<const ModelAsset> ModelRenderer::asset()const{return current_?current_->source:nullptr;}
bool ModelRenderer::load(const std::filesystem::path& path){try{
    const auto key=std::filesystem::canonical(path).string();
    if(auto it=models_.find(key);it!=models_.end()){current_=it->second;status_="Imported asset reused from CPU/GPU cache";return true;}
    auto source=cpu_.load(path);
    static std::unordered_map<std::string,std::weak_ptr<GpuAsset>> shared;
    const auto sharedKey=std::to_string(reinterpret_cast<std::uintptr_t>(glfwGetCurrentContext()))+"|"+key+"|"+std::to_string(cap_)+"|"+std::to_string(low_);
    // Rigid meshes are immutable. Skinned characters retain private buffers,
    // bounds and cached crowd poses. Never share resources across GL contexts.
    if(source->skins.empty())if(auto it=shared.find(sharedKey);it!=shared.end())if(auto cached=it->second.lock()){
        current_=cached;models_.emplace(key,cached);status_="Imported rigid asset reused across renderer instances";
        for(std::size_t i=0;i<cached->textures.size();++i){if(cached->textures[i])textures_[key+"|colour|"+std::to_string(i)]=cached->textures[i];if(cached->linearTextures[i])textures_[key+"|linear|"+std::to_string(i)]=cached->linearTextures[i];}
        return true;
    }
    auto gpu=std::make_shared<GpuAsset>();gpu->source=source;gpu->bindPose=modelWorldMatrices(*source);solid_.reserve(source->primitives.size());transparent_.reserve(source->primitives.size());gpu->textures.resize(source->textures.size());gpu->linearTextures.resize(source->textures.size());
    for(const auto& material:source->materials)for(const auto& map:std::array<std::pair<int,bool>,5>{{{material.texture,true},{material.normalTexture,false},{material.mrTexture,false},{material.aoTexture,false},{material.emissiveTexture,true}}})if(map.first>=0){const bool srgb=map.second;auto& target=srgb?gpu->textures:gpu->linearTextures;const auto i=static_cast<std::size_t>(map.first);const auto& t=source->textures.at(i);const auto& im=source->images.at(static_cast<std::size_t>(t.image));const auto& s=t.sampler;
        const auto textureKey=key+"|image="+std::to_string(t.image)+(srgb?"|sRGB|":"|linear|")+std::to_string(s.minFilter)+":"+std::to_string(s.magFilter)+":"+std::to_string(s.wrapS)+":"+std::to_string(s.wrapT);
        if(auto it=textures_.find(textureKey);it!=textures_.end())target[i]=it->second;
        else{
            int width=0,height=0,channels=0;const auto size=static_cast<int>(im.encoded.size());
            if(!stbi_info_from_memory(im.encoded.data(),size,&width,&height,&channels)||width<1||height<1||width>4096||height>4096)throw std::runtime_error("Unsupported/oversized model image: "+im.name);
            // glTF UV origin is top-left: encoded top row must remain the v=0 row.
            stbi_set_flip_vertically_on_load(0);auto* pixels=stbi_load_from_memory(im.encoded.data(),size,&width,&height,&channels,4);
            if(!pixels)throw std::runtime_error("Model PNG/JPEG decode failed: "+im.name);
            const float scale=std::min(1.f,static_cast<float>(cap_)/std::max(width,height));const int w=std::max(1,static_cast<int>(width*scale)),h=std::max(1,static_cast<int>(height*scale));std::vector<unsigned char> rgba(static_cast<std::size_t>(w)*h*4);
            rgba=filterImage(pixels,width,height,w,h,srgb);
            stbi_image_free(pixels);auto texture=std::make_shared<Texture>(rgba,w,h,srgb,false,low_?2.f:8.f);texture->bind(0);
            const int minFilter=s.minFilter==GL_LINEAR?GL_LINEAR_MIPMAP_LINEAR:s.minFilter==GL_NEAREST?GL_NEAREST_MIPMAP_LINEAR:s.minFilter;
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,minFilter);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,s.magFilter);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,s.wrapS);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,s.wrapT);
            textures_.emplace(textureKey,texture);target[i]=texture;log::info("Model texture decoded: "+im.name+" "+std::to_string(w)+"x"+std::to_string(h)+(srgb?" sRGB":" linear")+", glTF UV orientation");
        }
    }
    for(const auto& p:source->primitives){
        gpu->meshes.push_back(std::make_unique<ModelMesh>(p));
        glm::vec3 minimum(1e9f),maximum(-1e9f);
        for(const auto& vertex:p.vertices){minimum=glm::min(minimum,vertex.position);maximum=glm::max(maximum,vertex.position);}
        gpu->bounds.push_back({(minimum+maximum)*.5f,(maximum-minimum)*.5f});
    }
    if(glGetError()!=GL_NO_ERROR)throw std::runtime_error("OpenGL model upload failed");
    if(source->skins.empty()){for(auto it=shared.begin();it!=shared.end();)if(it->second.expired())it=shared.erase(it);else ++it;shared[sharedKey]=gpu;}
    models_.emplace(key,gpu);current_=gpu;++uploads_;status_="Imported "+source->path.filename().string()+" ("+std::to_string(source->triangles)+" triangles, "+std::to_string(source->nodes.size())+" nodes)";log::info(status_);
    for(const auto& w:source->warnings)log::warn(w);
    return true;
}catch(const std::exception& e){while(glGetError()!=GL_NO_ERROR){}current_.reset();status_=std::string("Procedural fallback: ")+e.what();log::warn(status_);return false;}}
ModelDrawStats ModelRenderer::drawDepth(Shader& depth, const RenderFrame& frame, const Aircraft& aircraft,
                                       const glm::mat4& placement, bool animate, int clip) {
    if(!current_)return {};
    return drawDepthNodes(depth,aircraft.renderedPose().matrix()*placement,posedNodes(*current_->source,frame,aircraft,animate,clip));
}
ModelDrawStats ModelRenderer::drawStaticDepth(Shader& depth,const glm::mat4& root){
    if(!current_)return {};
    return drawDepthNodes(depth,root,current_->bindPose);
}
ModelDrawStats ModelRenderer::drawDepthNodes(Shader& depth,const glm::mat4& root,const std::vector<glm::mat4>& world,bool prepared){
    ModelDrawStats stats;
    if (!current_) return stats;
    if(!prepared)prepareSkin(world);
    const auto& asset = *current_->source;
    const ModelMaterial defaultMaterial;
    auto visit = [&](auto&& self, int node) -> void {
        if(!groundEquipment_&&asset.nodes[node].name.rfind("ground.",0)==0)return;
        const glm::mat4 model = root * world[node];
        depth.set("uModel", model);
        glFrontFace(glm::determinant(glm::mat3(model)) < 0 ? GL_CW : GL_CCW);
        for (int i : asset.nodes[node].primitives) {
            const auto& p = asset.primitives[i];
            const auto& m = p.material < 0 ? defaultMaterial : asset.materials[p.material];
            if (m.alpha == ModelAlpha::Blend) continue;
            if (m.doubleSided) glDisable(GL_CULL_FACE); else glEnable(GL_CULL_FACE);
            const bool masked = m.alpha == ModelAlpha::Mask;
            depth.set("uMasked", masked ? 1 : 0);
            if (masked) {
                depth.set("uHasTexture", m.texture >= 0 ? 1 : 0);
                depth.set("uBaseAlpha", m.baseColour.a);
                depth.set("uCutoff", m.cutoff);
                if (m.texture >= 0) current_->textures.at(m.texture)->bind(0);
            }
            current_->meshes[i]->draw();
            ++stats.draws;
            stats.triangles += static_cast<int>(p.indices.size()/3);
        }
        for (int child : asset.nodes[node].children) self(self, child);
    };
    for (int node : asset.roots) visit(visit, node);
    glFrontFace(GL_CCW);
    glEnable(GL_CULL_FACE);
    depth.set("uMasked",0);
    return stats;
}
ModelDrawStats ModelRenderer::draw(const RenderFrame& frame,const Aircraft& aircraft,const glm::mat4& placement,bool animate,int clip,int selected,bool deferTransparent){
    if(!current_)return {};
    return drawNodes(frame,aircraft.renderedPose().matrix()*placement,posedNodes(*current_->source,frame,aircraft,animate,clip),selected,deferTransparent);
}
ModelDrawStats ModelRenderer::drawStatic(const RenderFrame& frame,const glm::mat4& root){
    if(!current_)return {};
    return drawNodes(frame,root,current_->bindPose,-1,false);
}
ModelDrawStats ModelRenderer::drawNodes(const RenderFrame& frame,const glm::mat4& root,const std::vector<glm::mat4>& world,int selected,bool deferTransparent,bool prepared){
    ModelDrawStats stats;if(!current_)return stats;const auto& asset=*current_->source;
    if(!prepared)prepareSkin(world);
    if(selected>=0&&selected<static_cast<int>(world.size()))stats.selectedFrame=root*world[selected];else stats.selectedFrame=root;
    transparent_.clear();
    solid_.clear();lastMaterial_=-2;
    const Frustum frustum(frame.viewProjection);
    auto walk = [&](auto&& self, int node) -> void {
        if(!groundEquipment_&&asset.nodes[node].name.rfind("ground.",0)==0)return;
        const auto model=root*world[node];
        for(int primitive:asset.nodes[node].primitives) {
            const auto& p=asset.primitives[primitive];
            if(frame.culling){
                const auto& bounds=current_->bounds[primitive];
                const auto centre=glm::vec3(model*glm::vec4(bounds.centre,1));
                const auto half=glm::abs(glm::vec3(model[0]))*bounds.half.x+
                                glm::abs(glm::vec3(model[1]))*bounds.half.y+
                                glm::abs(glm::vec3(model[2]))*bounds.half.z;
                if(!frustum.visible(centre-half,centre+half))continue;
            }
            const bool blend=p.material>=0 && asset.materials[p.material].alpha==ModelAlpha::Blend;
            const glm::vec4 at=model*glm::vec4(p.centre,1);
            (blend?transparent_:solid_).push_back({primitive,model,-(frame.view*at).z});
        }
        for(int child:asset.nodes[node].children)self(self,child);
    };
    for(int node:asset.roots)walk(walk,node);
    std::sort(transparent_.begin(),transparent_.end(),[](const auto& a,const auto& b){return a.depth>b.depth;});
    cockpitInstruments_=frame.cockpitInstruments;
    commercialExterior_=(asset.path.filename()!="cockpit.glb")&&(asset.path.parent_path().filename()=="b738"||asset.path.parent_path().filename()=="b757"||asset.path.parent_path().filename()=="etihad"||asset.path.parent_path().filename()=="beluga");bodyInverse_=glm::inverse(root);
    shader_.use();shader_.set("uBodyInverse",bodyInverse_);shader_.set("uNight",frame.environment.night);shader_.set("uWindowMinimum",asset.path.parent_path().filename()=="beluga"?-2.5f:-.35f);shader_.set("uEnvironmentHorizon",frame.environment.horizon);shader_.set("uEnvironmentZenith",frame.environment.zenith);frame.shadow.uniforms(shader_);frame.localLights.uniforms(shader_);shader_.set("uDoorFrame",glm::inverse(frame.aircraft.matrix()));shader_.set("uDoorOpen",0);shader_.set("uCabinCut",frame.windowSeat?glm::vec4(frame.eye,1.7f):glm::vec4(0));shader_.set("uViewProjection",frame.hasProjection?frame.projection*glm::mat4(glm::mat3(frame.view)):frame.viewProjection);shader_.set("uRasterOrigin",frame.hasProjection?frame.eye:glm::vec3(0));shader_.set("uEye",frame.eye);shader_.set("uSunDirection",frame.environment.sunDirection);shader_.set("uSunColour",frame.environment.sunColour);shader_.set("uAmbient",frame.environment.ambient);shader_.set("uSunStrength",frame.environment.sunStrength);setFogUniforms(shader_,frame.environment);shader_.set("uTextures",frame.textures?1:0);shader_.set("uLighting",frame.lighting?1:0);shader_.set("uNormals",frame.normals?1:0);shader_.set("uAlbedo",0);shader_.set("uFlightData",frame.flightData);shader_.set("uNavigationData",frame.navigationData);
    shader_.set("uSystemsData",glm::vec4(frame.cockpit.gear,frame.cockpit.flaps,frame.cockpit.throttle,frame.cockpit.trim));
    shader_.set("uControlData",glm::vec4(frame.cockpit.parkingBrake?1.f:0.f,frame.cockpit.engineOn?1.f:0.f,frame.cockpit.lights?1.f:0.f,frame.cockpit.spool));
    shader_.set("uEngineCount",aircraftFleet()[std::clamp(frame.fleetIndex,0,5)].engines);
    shader_.set("uLampPosition",glm::vec3(frame.aircraft.matrix()*glm::vec4(frame.transport?glm::vec3(0,-1.2f,-16.f):glm::vec3(0,.1f,-2.7f),1)));shader_.set("uLampDirection",frame.aircraft.rotation*glm::normalize(glm::vec3(0,-.14f,-1)));shader_.set("uLampStrength",frame.aircraftLights?14.f*frame.environment.night:0.f);
    std::stable_sort(solid_.begin(),solid_.end(),[&](const auto& a,const auto& b){return asset.primitives[a.primitive].material<asset.primitives[b.primitive].material;});
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    for(const auto& item:solid_){
        drawItem(item);++stats.draws;
        stats.triangles+=static_cast<int>(asset.primitives[item.primitive].indices.size()/3);
    }
    if(!deferTransparent && !transparent_.empty()){
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        for(std::size_t i=0;i<transparent_.size();++i){stats.triangles+=drawTransparent(i);++stats.draws;}
    }
    glDisable(GL_BLEND);glDepthMask(GL_TRUE);glFrontFace(GL_CCW);glEnable(GL_CULL_FACE);return stats;
}
void ModelRenderer::drawItem(const DrawItem& item) {
    const auto& asset=*current_->source;const auto& p=asset.primitives[item.primitive];const ModelMaterial defaultMaterial;const auto& m=p.material<0?defaultMaterial:asset.materials[p.material];const auto model=item.model;glm::vec4 base=m.baseColour;
    if(humanPalette_){if(m.name=="AeroVista.Human.Shirt"||m.name=="female blueshirt1")base=glm::vec4(humanShirt_,1);
        if(m.name=="AeroVista.Human.Trousers"||m.name=="girljeams1")base=glm::vec4(humanTrousers_,1);}
    const bool window= commercialExterior_&&(m.name.find("Glass")!=std::string::npos||m.name.find("windows")!=std::string::npos);
    shader_.set("uModel",model);shader_.set("uNormalMatrix",glm::transpose(glm::inverse(glm::mat3(model))));
    if(lastMaterial_!=p.material){lastMaterial_=p.material;
    shader_.set("uCabinGlass",window?1:0);shader_.set("uBase",base);shader_.set("uEmissive",m.emissive);shader_.set("uMetallic",m.metallic);shader_.set("uRoughness",m.roughness);shader_.set("uCutoff",m.cutoff);shader_.set("uAlphaMode",m.alpha==ModelAlpha::Blend?2:m.alpha==ModelAlpha::Mask?1:0);shader_.set("uUnlit",m.unlit?1:0);shader_.set("uDoubleSided",m.doubleSided?1:0);shader_.set("uHasTexture",m.texture>=0?1:0);
        shader_.set("uInstrument",!cockpitInstruments_?0:m.name=="AeroVista.Systems"?5:m.name=="AeroVista.FighterHUD"?4:m.name=="AeroVista.PFD"?1:m.name=="AeroVista.ND"?2:m.name=="AeroVista.EICAS"?3:0);
        shader_.set("uHasNormal",m.normalTexture>=0?1:0);shader_.set("uHasMR",m.mrTexture>=0?1:0);shader_.set("uHasAO",m.aoTexture>=0?1:0);shader_.set("uHasEmissive",m.emissiveTexture>=0?1:0);shader_.set("uNormalScale",m.normalScale);shader_.set("uAOStrength",m.aoStrength);
        shader_.set("uNormalMap",1);shader_.set("uMRMap",2);shader_.set("uAOMap",3);shader_.set("uEmissiveMap",4);
        }
        // Texture bindings belong to the context; particles and other model
        // programs can change them between deferred transparent draws.
        if(m.normalTexture>=0)current_->linearTextures.at(m.normalTexture)->bind(1);
        if(m.mrTexture>=0)current_->linearTextures.at(m.mrTexture)->bind(2);
        if(m.aoTexture>=0)current_->linearTextures.at(m.aoTexture)->bind(3);
        if(m.emissiveTexture>=0)current_->textures.at(m.emissiveTexture)->bind(4);
        if(m.texture>=0)current_->textures.at(static_cast<std::size_t>(m.texture))->bind(0);
        if(m.doubleSided)glDisable(GL_CULL_FACE);else glEnable(GL_CULL_FACE);glFrontFace(glm::determinant(glm::mat3(model))<0?GL_CW:GL_CCW);current_->meshes[item.primitive]->draw();
}


int ModelRenderer::drawTransparent(std::size_t i) {
    shader_.use();
    drawItem(transparent_.at(i));
    return static_cast<int>(current_->source->primitives[transparent_[i].primitive].indices.size()/3);
}
}

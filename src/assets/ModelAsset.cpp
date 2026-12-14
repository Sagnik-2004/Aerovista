#include "assets/ModelAsset.hpp"
#include <cgltf.h>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <fstream>
#include <algorithm>
#include <functional>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <cstring>
#include <mutex>
namespace av {
namespace {
constexpr std::size_t byteLimit=64*1024*1024;
std::vector<unsigned char> bytes(const std::filesystem::path& path){
    const auto size=std::filesystem::file_size(path);if(size>byteLimit)throw std::runtime_error("Model resource exceeds 64 MiB limit");
    std::ifstream in(path,std::ios::binary);std::vector<unsigned char> data(size);if(!in.read(reinterpret_cast<char*>(data.data()),static_cast<std::streamsize>(size)))throw std::runtime_error("Cannot read model resource: "+path.string());return data;
}
std::filesystem::path localResource(const std::filesystem::path& root,const char* uri){
    const std::string name=uri?uri:"";if(name.empty()||name.find(':')!=std::string::npos||name.find('\\')!=std::string::npos||name.find('%')!=std::string::npos)throw std::runtime_error("Only plain local relative model resources are supported");
    const auto rel=std::filesystem::path(name);if(rel.is_absolute())throw std::runtime_error("Absolute model URI rejected");
    const auto file=std::filesystem::weakly_canonical(root/rel),base=std::filesystem::weakly_canonical(root);const auto relative=file.lexically_relative(base);
    if(relative.empty()||*relative.begin()=="..")throw std::runtime_error("Model resource escapes asset directory");return file;
}
std::string name(const char* s,const std::string& fallback){return s?s:fallback;}
void require(bool b,const std::string& why){if(!b)throw std::runtime_error(why);}
bool finite(glm::vec4 v){for(int i=0;i<4;++i)if(!std::isfinite(v[i]))return false;return true;}
int index(cgltf_texture* t,const cgltf_data* d){return t?static_cast<int>(t-d->textures):-1;}
glm::vec4 read(const cgltf_accessor* a,std::size_t i,int width){glm::vec4 v(0);require(cgltf_accessor_read_float(a,i,&v.x,width)!=0,"Invalid float accessor");require(finite(v),"Non-finite model accessor");return v;}
std::shared_ptr<ModelAsset> parse(const std::filesystem::path& file){
    const auto source=bytes(file);cgltf_options options{};cgltf_data* raw=nullptr;
    require(cgltf_parse(&options,source.data(),source.size(),&raw)==cgltf_result_success,"glTF/GLB parse failed");
    std::unique_ptr<cgltf_data,decltype(&cgltf_free)> hold(raw,cgltf_free);auto* d=raw;
    require(d->asset.version&&std::string(d->asset.version)=="2.0","Only glTF 2.0 assets are supported");
    require(d->nodes_count<=2048&&d->meshes_count<=512&&d->materials_count<=256&&d->images_count<=128,"Model resource count exceeds limits");
    require(d->skins_count<=64,"Too many model skins");
    for(std::size_t i=0;i<d->extensions_required_count;++i){const std::string e=d->extensions_required[i];require(e=="KHR_materials_unlit"||e=="KHR_texture_transform"||e=="KHR_mesh_quantization","Unsupported required glTF extension: "+e);}
    std::size_t totalBytes=0;
    for(std::size_t i=0;i<d->buffers_count;++i){auto& b=d->buffers[i];require(b.size<=byteLimit&&totalBytes<=byteLimit-b.size,"Model buffer budget exceeded");totalBytes+=b.size;
        if(b.uri&&std::strncmp(b.uri,"data:",5)!=0)localResource(file.parent_path(),b.uri);
    }
    require(cgltf_load_buffers(&options,d,file.string().c_str())==cgltf_result_success,"glTF buffer loading failed");
    require(cgltf_validate(d)==cgltf_result_success,"glTF validation failed");
    auto asset=std::make_shared<ModelAsset>();asset->path=file;std::size_t imageBytes=0;
    for(std::size_t i=0;i<d->images_count;++i){const auto& im=d->images[i];ModelImage image;image.name=name(im.name,"image"+std::to_string(i));image.mime=im.mime_type?im.mime_type:"";
        if(im.buffer_view){const auto* ptr=cgltf_buffer_view_data(im.buffer_view);require(ptr&&im.buffer_view->size<=byteLimit,"Invalid embedded image");image.encoded.assign(ptr,ptr+im.buffer_view->size);}
        else if(im.uri&&std::strncmp(im.uri,"data:",5)==0){const std::string uri=im.uri;const auto comma=uri.find(',');require(comma!=std::string::npos&&uri.substr(0,comma).find(";base64")!=std::string::npos,"Only base64 image data URIs are supported");const auto payload=uri.substr(comma+1);require(payload.size()<byteLimit&&payload.size()>=4&&payload.size()%4==0,"Invalid/oversized image URI");void* decoded=nullptr;std::size_t padding=0;if(!payload.empty()&&payload.back()=='=')++padding;if(payload.size()>1&&payload[payload.size()-2]=='=')++padding;const std::size_t count=(payload.size()/4)*3-padding;require(cgltf_load_buffer_base64(&options,count,payload.c_str(),&decoded)==cgltf_result_success,"Invalid image data URI");auto* p=static_cast<unsigned char*>(decoded);image.encoded.assign(p,p+count);std::free(decoded);}
        else if(im.uri)image.encoded=bytes(localResource(file.parent_path(),im.uri));
        else throw std::runtime_error("Image has no data");
        require(image.encoded.size()<=byteLimit-imageBytes,"Model image budget exceeded");imageBytes+=image.encoded.size();asset->images.push_back(std::move(image));
    }
    for(std::size_t i=0;i<d->textures_count;++i){const auto& t=d->textures[i];require(t.image,"Texture lacks a supported image");ModelTexture out;out.image=static_cast<int>(t.image-d->images);
        if(t.sampler){out.sampler={static_cast<int>(t.sampler->min_filter?t.sampler->min_filter:9987),static_cast<int>(t.sampler->mag_filter?t.sampler->mag_filter:9729),static_cast<int>(t.sampler->wrap_s),static_cast<int>(t.sampler->wrap_t)};}
        require((out.sampler.minFilter==9728||out.sampler.minFilter==9729||(out.sampler.minFilter>=9984&&out.sampler.minFilter<=9987))&&(out.sampler.magFilter==9728||out.sampler.magFilter==9729),"Invalid texture sampler filter");
        for(int wrap:{out.sampler.wrapS,out.sampler.wrapT})require(wrap==10497||wrap==33648||wrap==33071,"Invalid texture sampler wrap");
        asset->textures.push_back(out);
    }
    for(std::size_t i=0;i<d->materials_count;++i){const auto& m=d->materials[i];const auto& p=m.pbr_metallic_roughness;ModelMaterial out;out.name=name(m.name,"material"+std::to_string(i));
        out.baseColour=glm::make_vec4(p.base_color_factor);out.emissive=glm::make_vec3(m.emissive_factor);out.metallic=p.metallic_factor;out.roughness=p.roughness_factor;out.texture=index(p.base_color_texture.texture,d);out.normalTexture=index(m.normal_texture.texture,d);out.mrTexture=index(p.metallic_roughness_texture.texture,d);out.aoTexture=index(m.occlusion_texture.texture,d);out.emissiveTexture=index(m.emissive_texture.texture,d);out.normalScale=m.normal_texture.scale;out.aoStrength=m.occlusion_texture.scale;
        const int uv=p.base_color_texture.has_transform&&p.base_color_texture.transform.has_texcoord?p.base_color_texture.transform.texcoord:p.base_color_texture.texcoord;
        auto compatible=[&](const cgltf_texture_view& view,int& map){if(map>=0&&(view.texcoord!=uv||view.has_transform)){map=-1;asset->warnings.push_back("Material "+out.name+": additional map uses an unsupported UV transform/set; map omitted");}};
        require(std::isfinite(out.normalScale)&&std::isfinite(out.aoStrength),"Non-finite material map scale");
        compatible(m.normal_texture,out.normalTexture);compatible(p.metallic_roughness_texture,out.mrTexture);compatible(m.occlusion_texture,out.aoTexture);compatible(m.emissive_texture,out.emissiveTexture);
        out.doubleSided=m.double_sided;out.unlit=m.unlit;out.cutoff=m.alpha_cutoff;out.alpha=m.alpha_mode==cgltf_alpha_mode_blend?ModelAlpha::Blend:m.alpha_mode==cgltf_alpha_mode_mask?ModelAlpha::Mask:ModelAlpha::Opaque;
        require(finite(out.baseColour)&&finite(glm::vec4(out.emissive,0))&&std::isfinite(out.metallic)&&std::isfinite(out.roughness)&&std::isfinite(out.cutoff),"Non-finite material");
        if(m.has_specular||m.has_ior)asset->warnings.push_back("Material "+out.name+": optional specular/IOR extensions are not shaded");
        asset->materials.push_back(out);
    }
    std::vector<std::vector<int>> meshPrimitives(d->meshes_count);std::size_t totalVertices=0;
    for(std::size_t m=0;m<d->meshes_count;++m)for(std::size_t p=0;p<d->meshes[m].primitives_count;++p){const auto& prim=d->meshes[m].primitives[p];
        require(prim.type==cgltf_primitive_type_triangles,"Only triangle primitives are supported");require(prim.targets_count==0&&!prim.has_draco_mesh_compression,"Morph/Draco geometry is not supported");
        const cgltf_accessor *positions=nullptr,*normals=nullptr,*uv=nullptr,*colours=nullptr,*joints=nullptr,*weights=nullptr;int texcoord=0;const cgltf_texture_view* tv=prim.material?&prim.material->pbr_metallic_roughness.base_color_texture:nullptr;if(tv){texcoord=tv->texcoord;if(tv->has_transform&&tv->transform.has_texcoord)texcoord=tv->transform.texcoord;}
        for(std::size_t a=0;a<prim.attributes_count;++a){const auto& at=prim.attributes[a];if(at.type==cgltf_attribute_type_position)positions=at.data;else if(at.type==cgltf_attribute_type_normal)normals=at.data;else if(at.type==cgltf_attribute_type_texcoord&&at.index==texcoord)uv=at.data;else if(at.type==cgltf_attribute_type_color&&at.index==0)colours=at.data;else if(at.type==cgltf_attribute_type_joints&&at.index==0)joints=at.data;else if(at.type==cgltf_attribute_type_weights&&at.index==0)weights=at.data;}
        require(positions&&positions->type==cgltf_type_vec3&&positions->count>0,"Mesh has no valid POSITION");require(positions->count<=500000&&totalVertices<=500000-positions->count,"Model exceeds 500k vertex budget");totalVertices+=positions->count;
        require(!normals||(normals->type==cgltf_type_vec3&&normals->count==positions->count),"Invalid normals");require(!uv||(uv->type==cgltf_type_vec2&&uv->count==positions->count),"Invalid UV accessor");require(!colours||((colours->type==cgltf_type_vec3||colours->type==cgltf_type_vec4)&&colours->count==positions->count),"Invalid vertex colours");
        require((!joints&&!weights)||(joints&&weights&&joints->type==cgltf_type_vec4&&weights->type==cgltf_type_vec4&&joints->count==positions->count&&weights->count==positions->count),"Invalid skin attributes");
        if(tv&&tv->texture)require(uv,"Textured primitive has no selected UV set");
        ModelPrimitive out;out.material=prim.material?static_cast<int>(prim.material-d->materials):-1;out.vertices.resize(positions->count);
        glm::vec3 lo(std::numeric_limits<float>::max()),hi(-std::numeric_limits<float>::max());
        for(std::size_t v=0;v<positions->count;++v){auto& vertex=out.vertices[v];vertex.position=read(positions,v,3);lo=glm::min(lo,vertex.position);hi=glm::max(hi,vertex.position);vertex.normal=normals?glm::vec3(read(normals,v,3)):glm::vec3(0);if(uv)vertex.uv=read(uv,v,2);
            if(tv&&tv->has_transform){const auto& x=tv->transform;const auto s=vertex.uv*glm::vec2(x.scale[0],x.scale[1]);vertex.uv=glm::vec2(x.offset[0],x.offset[1])+glm::vec2(std::cos(x.rotation)*s.x-std::sin(x.rotation)*s.y,std::sin(x.rotation)*s.x+std::cos(x.rotation)*s.y);}
            if(joints){const auto indices=read(joints,v,4);vertex.joints=glm::uvec4(indices);vertex.weights=read(weights,v,4);const float sum=glm::dot(vertex.weights,glm::vec4(1));require(glm::all(glm::greaterThanEqual(indices,glm::vec4(0)))&&glm::all(glm::lessThan(indices,glm::vec4(128)))&&glm::all(glm::greaterThanEqual(vertex.weights,glm::vec4(0)))&&sum>1e-6f,"Invalid bone weights or indices");vertex.weights/=sum;}
            if(colours){vertex.colour=read(colours,v,colours->type==cgltf_type_vec4?4:3);if(colours->type==cgltf_type_vec3)vertex.colour.a=1;}
        }
        const std::size_t count=prim.indices?prim.indices->count:positions->count;require(count%3==0&&count<=1500000,"Invalid/oversized triangle index count");out.indices.reserve(count);
        for(std::size_t k=0;k<count;++k){const auto ix=prim.indices?cgltf_accessor_read_index(prim.indices,k):k;require(ix<positions->count,"Vertex index out of bounds");out.indices.push_back(static_cast<unsigned>(ix));}
        if(!normals)for(std::size_t k=0;k<count;k+=3){auto& a=out.vertices[out.indices[k]];auto& b=out.vertices[out.indices[k+1]];auto& c=out.vertices[out.indices[k+2]];const auto n=glm::cross(b.position-a.position,c.position-a.position);a.normal+=n;b.normal+=n;c.normal+=n;}
        for(auto& v:out.vertices)v.normal=glm::length(v.normal)>1e-8f?glm::normalize(v.normal):glm::vec3(0,1,0);
        out.centre=(lo+hi)*.5f;asset->triangles+=count/3;require(asset->triangles<=500000,"Model exceeds 500k triangle budget");meshPrimitives[m].push_back(static_cast<int>(asset->primitives.size()));asset->primitives.push_back(std::move(out));
    }
    asset->nodes.resize(d->nodes_count);
    for(std::size_t i=0;i<d->nodes_count;++i){const auto& n=d->nodes[i];auto& out=asset->nodes[i];out.name=name(n.name,"node"+std::to_string(i));out.parent=n.parent?static_cast<int>(n.parent-d->nodes):-1;out.skin=n.skin?static_cast<int>(n.skin-d->skins):-1;cgltf_float matrix[16];cgltf_node_transform_local(&n,matrix);out.local=glm::make_mat4(matrix);out.translation=glm::make_vec3(n.translation);out.scale=glm::make_vec3(n.scale);out.rotation=glm::quat(n.rotation[3],n.rotation[0],n.rotation[1],n.rotation[2]);
        require(std::isfinite(glm::determinant(out.local))&&std::abs(glm::determinant(out.local))>1e-10f,"Singular/non-finite node matrix");for(int c=0;c<4;++c)require(finite(out.local[c]),"Non-finite node transform");
        if(n.mesh)out.primitives=meshPrimitives[static_cast<std::size_t>(n.mesh-d->meshes)];for(std::size_t c=0;c<n.children_count;++c)out.children.push_back(static_cast<int>(n.children[c]-d->nodes));
    }
    for(std::size_t i=0;i<d->skins_count;++i){
        const auto& input=d->skins[i];ModelSkin skin;
        require(input.joints_count>0&&input.joints_count<=128,"Skin joint budget exceeded");
        require(!input.inverse_bind_matrices||(input.inverse_bind_matrices->type==cgltf_type_mat4&&input.inverse_bind_matrices->count==input.joints_count),"Invalid inverse bind matrices");
        for(std::size_t k=0;k<input.joints_count;++k){
            require(input.joints[k],"Null skin joint");skin.joints.push_back(static_cast<int>(input.joints[k]-d->nodes));glm::mat4 inverse(1);
            if(input.inverse_bind_matrices)require(cgltf_accessor_read_float(input.inverse_bind_matrices,k,&inverse[0][0],16),"Unreadable inverse bind matrix");
            for(int col=0;col<4;++col)require(finite(inverse[col]),"Non-finite inverse bind matrix");skin.inverseBind.push_back(inverse);
        }
        asset->skins.push_back(std::move(skin));
    }
    for(const auto& node:asset->nodes)if(node.skin>=0)for(int primitive:node.primitives)for(const auto& vertex:asset->primitives[primitive].vertices)
        for(int k=0;k<4;++k)if(vertex.weights[k]>0)require(vertex.joints[k]<asset->skins[node.skin].joints.size(),"Skin joint index out of range");
    if(d->scene){for(std::size_t i=0;i<d->scene->nodes_count;++i)asset->roots.push_back(static_cast<int>(d->scene->nodes[i]-d->nodes));}else if(d->scenes_count){for(std::size_t i=0;i<d->scenes[0].nodes_count;++i)asset->roots.push_back(static_cast<int>(d->scenes[0].nodes[i]-d->nodes));}else for(std::size_t i=0;i<d->nodes_count;++i)if(!d->nodes[i].parent)asset->roots.push_back(static_cast<int>(i));
    for(std::size_t a=0;a<d->animations_count;++a){require(a<64,"Too many animation clips");ModelAnimation anim;anim.name=name(d->animations[a].name,"clip"+std::to_string(a));
        for(std::size_t c=0;c<d->animations[a].channels_count;++c){const auto& ch=d->animations[a].channels[c];require(ch.target_node&&ch.target_path!=cgltf_animation_path_type_weights&&!ch.target_node->has_matrix,"Unsupported animation target");const auto& sample=*ch.sampler;ModelTrack track;track.node=static_cast<int>(ch.target_node-d->nodes);track.path=ch.target_path==cgltf_animation_path_type_translation?0:ch.target_path==cgltf_animation_path_type_rotation?1:2;track.step=sample.interpolation==cgltf_interpolation_type_step;track.cubic=sample.interpolation==cgltf_interpolation_type_cubic_spline;require(sample.input->count<=65536&&sample.input->count>0,"Invalid animation length");
            for(std::size_t k=0;k<sample.input->count;++k){const float t=read(sample.input,k,1).x;require(t>=0&&(track.times.empty()||t>track.times.back()),"Animation times must increase");track.times.push_back(t);}const int width=track.path==1?4:3;require(sample.output->count==sample.input->count*(track.cubic?3:1),"Invalid animation output");for(std::size_t k=0;k<sample.output->count;++k)track.values.push_back(read(sample.output,k,width));anim.duration=std::max(anim.duration,track.times.back());anim.tracks.push_back(std::move(track));}
        asset->animations.push_back(std::move(anim));
    }
    const auto world=modelWorldMatrices(*asset);asset->minimum=glm::vec3(std::numeric_limits<float>::max());asset->maximum=-asset->minimum;bool hasGeometry=false;
    std::function<void(int)> bounds=[&](int i){for(int pr:asset->nodes[i].primitives)for(const auto& v:asset->primitives[pr].vertices){const glm::vec3 p=world[i]*glm::vec4(v.position,1);asset->minimum=glm::min(asset->minimum,p);asset->maximum=glm::max(asset->maximum,p);hasGeometry=true;}for(int child:asset->nodes[i].children)bounds(child);};for(int i:asset->roots)bounds(i);require(hasGeometry,"Selected scene is empty");return asset;
}
}
std::shared_ptr<const ModelAsset> ModelCache::load(const std::filesystem::path& input){
    const auto path=std::filesystem::canonical(input);const auto key=path.string();
    if(auto it=assets_.find(key);it!=assets_.end()){++hits_;return it->second;}
    // Aircraft exteriors and native cockpits can refer to the same large GLB.
    // Share immutable CPU data across renderer instances; weak entries do not
    // keep an unused fleet or a destroyed GL context alive.
    static std::mutex mutex;static std::unordered_map<std::string,std::weak_ptr<const ModelAsset>> shared;
    std::shared_ptr<const ModelAsset> asset;
    {std::lock_guard<std::mutex> lock(mutex);if(auto it=shared.find(key);it!=shared.end())asset=it->second.lock();}
    if(asset)++hits_;
    else{asset=parse(path);++loads_;std::lock_guard<std::mutex> lock(mutex);
        for(auto it=shared.begin();it!=shared.end();)if(it->second.expired())it=shared.erase(it);else ++it;
        shared[key]=asset;
    }
    assets_.emplace(key,asset);return asset;
}
std::vector<glm::mat4> modelWorldMatrices(const ModelAsset& asset,float seconds,int clip,const std::unordered_map<std::string,glm::mat4>& deltas){
    require(std::isfinite(seconds),"Invalid model animation time");std::vector<glm::mat4> local;for(const auto& n:asset.nodes)local.push_back(n.local);
    if(clip>=0&&clip<static_cast<int>(asset.animations.size())){const auto& anim=asset.animations[clip];const float t=anim.duration>0?std::fmod(std::max(seconds,0.f),anim.duration):0;std::vector<bool> changed(asset.nodes.size(),false);std::vector<glm::vec3> ts,ss;std::vector<glm::quat> qs;for(const auto& n:asset.nodes){ts.push_back(n.translation);ss.push_back(n.scale);qs.push_back(n.rotation);}
        for(const auto& tr:anim.tracks){std::size_t b=static_cast<std::size_t>(std::upper_bound(tr.times.begin(),tr.times.end(),t)-tr.times.begin());b=std::min(b,tr.times.size()-1);std::size_t a=b>0?b-1:0;if(t>=tr.times.back())a=b;const float span=tr.times[b]-tr.times[a],u=span>0?std::clamp((t-tr.times[a])/span,0.f,1.f):0;glm::vec4 value;
            if(tr.cubic){const auto va=tr.values[a*3+1],vb=tr.values[b*3+1];value=(2*u*u*u-3*u*u+1)*va+(u*u*u-2*u*u+u)*span*tr.values[a*3+2]+(-2*u*u*u+3*u*u)*vb+(u*u*u-u*u)*span*tr.values[b*3];}
            else if(tr.path==1&&!tr.step){auto qa=tr.values[a],qb=tr.values[b];const auto q=glm::slerp(glm::normalize(glm::quat(qa.w,qa.x,qa.y,qa.z)),glm::normalize(glm::quat(qb.w,qb.x,qb.y,qb.z)),u);value={q.x,q.y,q.z,q.w};}
            else value=tr.step?tr.values[a]:glm::mix(tr.values[a],tr.values[b],u);
            changed[tr.node]=true;if(tr.path==0)ts[tr.node]=value;else if(tr.path==2)ss[tr.node]=value;else{require(glm::length(value)>1e-8f,"Invalid animation quaternion");qs[tr.node]=glm::normalize(glm::quat(value.w,value.x,value.y,value.z));}
        }
        for(std::size_t i=0;i<local.size();++i)if(changed[i])local[i]=glm::translate(glm::mat4(1),ts[i])*glm::mat4_cast(qs[i])*glm::scale(glm::mat4(1),ss[i]);
    }
    for(std::size_t i=0;i<asset.nodes.size();++i)if(auto it=deltas.find(asset.nodes[i].name);it!=deltas.end())local[i]*=it->second;
    std::vector<glm::mat4> world(local.size(),glm::mat4(1));std::vector<int> state(local.size(),0);
    std::function<void(int,int)> visit=[&](int i,int depth){require(i>=0&&i<static_cast<int>(local.size())&&depth<256,"Invalid/deep node graph");require(state[i]!=1,"Cyclic model hierarchy");if(state[i]==2)return;state[i]=1;const int parent=asset.nodes[i].parent;if(parent>=0){visit(parent,depth+1);world[i]=world[parent]*local[i];}else world[i]=local[i];state[i]=2;};for(std::size_t i=0;i<local.size();++i)visit(static_cast<int>(i),0);return world;
}
std::vector<ModelVertex> skinModelPrimitive(const ModelAsset& asset,int nodeIndex,int primitive,const std::vector<glm::mat4>& world){
    const auto& node=asset.nodes.at(nodeIndex);const auto& source=asset.primitives.at(primitive);
    if(node.skin<0)return source.vertices;
    const auto& skin=asset.skins.at(node.skin);require(world.size()==asset.nodes.size(),"Skin pose size mismatch");
    const auto inverseNode=glm::inverse(world.at(nodeIndex));std::vector<glm::mat4> bones;std::vector<glm::mat3> normals;
    for(std::size_t i=0;i<skin.joints.size();++i){const auto m=inverseNode*world.at(skin.joints[i])*skin.inverseBind[i];bones.push_back(m);normals.push_back(glm::transpose(glm::inverse(glm::mat3(m))));}
    auto vertices=source.vertices;
    for(auto& vertex:vertices){glm::vec3 position(0),normal(0);for(int i=0;i<4;++i)if(vertex.weights[i]>0){const auto joint=vertex.joints[i];require(joint<bones.size(),"Skin joint out of range");position+=glm::vec3(bones[joint]*glm::vec4(vertex.position,1))*vertex.weights[i];normal+=normals[joint]*vertex.normal*vertex.weights[i];}
        require(finite(glm::vec4(position,1))&&finite(glm::vec4(normal,0)),"Non-finite skinned vertex");vertex.position=position;vertex.normal=glm::length(normal)>1e-6f?glm::normalize(normal):vertex.normal;
    }
    return vertices;
}

}

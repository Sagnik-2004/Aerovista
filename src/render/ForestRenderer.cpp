#include "render/ForestRenderer.hpp"
#include "render/Renderer.hpp"
#include "render/Fog.hpp"
#include "render/Frustum.hpp"
#include "core/Log.hpp"
#include <cstddef>
#include <algorithm>
namespace av {
namespace {
Geometry treeMesh(int species,bool far){
    Geometry g;auto append=[&](const Geometry& source,glm::vec3 p,glm::vec3 scale,glm::vec3 tint,bool bark){const auto base=g.vertices.size();for(auto v:source.vertices){v.position=p+v.position*scale;v.normal=glm::normalize(v.normal/scale);v.tint=tint;v.uv.x=bark?1:0;g.vertices.push_back(v);}for(auto i:source.indices)g.indices.push_back(base+i);};
    const auto trunk=cylinderGeometry(far?4:7);append(trunk,{0,.32f,0},{.018f,.32f,.018f},species==1?glm::vec3(.55,.56,.48):glm::vec3(.16,.105,.065),true);
    if(species==2||species==3){
        // Layered evergreen whorls with a taper; snow caps remain below treeline.
        const int layers=far?2:5;for(int k=0;k<layers;++k){const float y=.30f+k*(.58f/layers),w=.22f*(1-k/float(layers+1));
            const int sides=far?5:9;const unsigned base=g.vertices.size();
            for(int j=0;j<sides;++j){const float a=j*glm::two_pi<float>()/sides,b=(j+1)*glm::two_pi<float>()/sides;const glm::vec3 p(w*cos(a),y,w*sin(a)),q(w*cos(b),y,w*sin(b)),r(0,y+.35f,0);const auto n=glm::normalize(glm::cross(r-p,q-p));
                for(const auto v:{p,r,q})g.vertices.push_back({v,n,{species==3?1.f:0.f,0},species==3?glm::vec3(.58,.65,.65):glm::vec3(1)});
                g.indices.insert(g.indices.end(),{base+unsigned(j*3),base+unsigned(j*3+1),base+unsigned(j*3+2)});
            }
        }
    }else if(species==4){
        append(trunk,{.015,.73,0},{.014,.18,.014},{.22,.18,.10},true);
        for(int leaf=0;leaf<(far?5:9);++leaf){const float a=leaf*2.39996f;const auto d=glm::vec3(cos(a),0,sin(a)),side=glm::vec3(-sin(a),0,cos(a));
            for(int j=0;j<(far?1:3);++j){const float t=j/(far?1.f:3.f),u=(j+1)/(far?1.f:3.f);const auto centre=[&](float f){return glm::vec3(0,.91f,0)+d*(f*.36f)+glm::vec3(0,.10f*sin(f*3.14f)-f*f*.19f,0);};const auto p=centre(t),q=centre(u);const unsigned start=g.vertices.size();
                for(const auto v:{p-side*(.035f*(1-t)+.004f),p+side*(.035f*(1-t)+.004f),q+side*(.035f*(1-u)+.004f),q-side*(.035f*(1-u)+.004f)})g.vertices.push_back({v,{0,1,0},{0,0},{1,1,1}});
                for(unsigned n:{0u,2u,1u,0u,3u,2u})g.indices.push_back(start+n);
            }
        }
    }else{
        const auto crown=sphereGeometry(far?2:4,far?5:7);const int clusters=far?1:7;
        for(int i=0;i<clusters;++i){const float a=i*2.39996f,r=i? .13f:0;const auto p=glm::vec3(cos(a)*r,.72f+(i%3)*.055f,sin(a)*r);const bool acacia=species==5;
            append(crown,p,{acacia?.32f:.16f,acacia?.08f:species==1?.23f:.20f,acacia?.32f:.16f},{1,1,1},false);
        }
    }return g;
}
}
struct ForestRenderer::TreeMesh {
    GLuint vao=0,vbo=0,ebo=0;int count=0;
    TreeMesh(const Geometry& g,GLuint instances){count=g.indices.size();glGenVertexArrays(1,&vao);glBindVertexArray(vao);glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,g.vertices.size()*sizeof(Vertex),g.vertices.data(),GL_STATIC_DRAW);glGenBuffers(1,&ebo);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ebo);glBufferData(GL_ELEMENT_ARRAY_BUFFER,g.indices.size()*sizeof(unsigned),g.indices.data(),GL_STATIC_DRAW);
        const std::size_t offsets[]={offsetof(Vertex,position),offsetof(Vertex,normal),offsetof(Vertex,uv),offsetof(Vertex,tint)};for(int i=0;i<4;++i){glEnableVertexAttribArray(i);glVertexAttribPointer(i,i==2?2:3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsets[i]);}
        glBindBuffer(GL_ARRAY_BUFFER,instances);for(int i=0;i<2;++i){glEnableVertexAttribArray(i+4);glVertexAttribPointer(i+4,4,GL_FLOAT,GL_FALSE,sizeof(TreeInstance),(void*)(i*sizeof(glm::vec4)));glVertexAttribDivisor(i+4,1);}glBindVertexArray(0);
    }
    ~TreeMesh(){glDeleteBuffers(1,&vbo);glDeleteBuffers(1,&ebo);glDeleteVertexArrays(1,&vao);}
};
ForestRenderer::ForestRenderer(const std::filesystem::path& root,const Terrain& terrain,bool low,bool software):shader_(root/"shaders/forest.vert",root/"shaders/forest.frag"),depth_(root/"shaders/forest_depth.vert",root/"shaders/depth.frag"),forest_(terrain),low_(low),software_(software),budget_(software?1250:low?6500:32000){glGenBuffers(1,&buffer_);glBindBuffer(GL_ARRAY_BUFFER,buffer_);glBufferData(GL_ARRAY_BUFFER,40000*sizeof(TreeInstance),nullptr,GL_STREAM_DRAW);for(int i=0;i<12;++i)meshes_[i]=std::make_unique<TreeMesh>(treeMesh(i/2,i%2),buffer_);log::info("Biome forests: "+std::to_string(forest_.count())+" trees; six species, two geometry LODs, bounded instancing");}
ForestRenderer::~ForestRenderer(){for(auto& m:meshes_)m.reset();glDeleteBuffers(1,&buffer_);}
void ForestRenderer::draw(const RenderFrame& frame,int& draws,int& triangles,const BoxOcclusion* occlusion){
    for(auto& v:instances_)v.clear();
    const Frustum frustum(frame.viewProjection);const auto origin=frame.hasProjection?frame.preciseEye:glm::dvec3(frame.eye);
    std::vector<const ForestPatch*> patches;for(const auto& patch:forest_.patches()){const auto c=(patch.minimum+patch.maximum)*.5f;if(glm::length(c-frame.eye)>(low_?11000:22000)||(frame.culling&&!frustum.visible(patch.minimum,patch.maximum)))continue;patches.push_back(&patch);}
    std::sort(patches.begin(),patches.end(),[&](auto a,auto b){return glm::length((a->minimum+a->maximum)*.5f-frame.eye)<glm::length((b->minimum+b->maximum)*.5f-frame.eye);});
    std::size_t count=0;const std::size_t budget=budget_;
    for(const auto* patch:patches){if(count>=budget)break;for(int s=0;s<6;++s)for(auto t:patch->trees[s]){if(count>=budget)break;const auto p=glm::vec3(t.position);const float d=glm::length(p-frame.eye);if(d>(low_?10000:21000))continue;
        if(frame.culling&&!frustum.visible(p-glm::vec3(t.position.w*.4f,0,t.position.w*.4f),p+glm::vec3(t.position.w*.4f,t.position.w*1.2f,t.position.w*.4f)))continue;
        if(frame.culling&&occlusion&&occlusion->hidden(p-glm::vec3(t.position.w*.4f,0,t.position.w*.4f),p+glm::vec3(t.position.w*.4f,t.position.w*1.2f,t.position.w*.4f)))continue;
        if(low_&&d>3500&&static_cast<int>(t.colourYaw.w*100)%3)continue;
        const int lod=d<(software_?180:low_?550:1800)?0:1;t.position=glm::vec4(glm::vec3(glm::dvec3(t.position)-origin),t.position.w);instances_[s*2+lod].push_back(t);++count;}}
    shader_.use();frame.shadow.uniforms(shader_);setFogUniforms(shader_,frame.environment);const auto projection=frame.hasProjection?frame.projection:glm::mat4(glm::dmat4(frame.viewProjection)*glm::inverse(glm::dmat4(frame.view)));
    shader_.set("uRelativeVP",projection*glm::mat4(glm::mat3(frame.view)));shader_.set("uEye",frame.eye);shader_.set("uSunDirection",frame.environment.sunDirection);shader_.set("uSunColour",frame.environment.sunColour);shader_.set("uAmbient",frame.lighting?frame.environment.ambient:glm::vec3(1));shader_.set("uSunStrength",frame.lighting?frame.environment.sunStrength:0.f);shader_.set("uTime",float(std::fmod(frame.seconds,1000.)));shader_.set("uWind",glm::length(frame.actualWind)*.025f);glDisable(GL_CULL_FACE);
    for(int i=0;i<12;++i)if(!instances_[i].empty()){glBindBuffer(GL_ARRAY_BUFFER,buffer_);glBufferData(GL_ARRAY_BUFFER,instances_[i].size()*sizeof(TreeInstance),instances_[i].data(),GL_STREAM_DRAW);glBindVertexArray(meshes_[i]->vao);glDrawElementsInstanced(GL_TRIANGLES,meshes_[i]->count,GL_UNSIGNED_INT,nullptr,instances_[i].size());++draws;triangles+=meshes_[i]->count/3*instances_[i].size();}
    glEnable(GL_CULL_FACE);
}
glm::vec3 ForestRenderer::location(glm::vec2 near)const{
    glm::vec3 result(near.x,0,near.y);float best=1e30f;
    for(const auto& patch:forest_.patches()){std::size_t count=0;for(const auto& species:patch.trees)count+=species.size();if(!count)continue;const auto centre=(patch.minimum+patch.maximum)*.5f;
        const float score=glm::length(glm::vec2(centre.x,centre.z)-near)+(count<150?15000.f:0.f);
        if(score>=best)continue;
        best=score;for(const auto& species:patch.trees)if(!species.empty()){result=glm::vec3(species.front().position);break;}
    }return result;
}

void ForestRenderer::shadow(const glm::mat4& projection,int& draws,int& triangles){
    for(auto& instances:instances_)instances.clear();
    const Frustum frustum(projection);std::size_t count=0;const std::size_t budget=low_?800:3500;
    for(const auto& patch:forest_.patches())if(count<budget&&frustum.visible(patch.minimum,patch.maximum))for(int s=0;s<6;++s)for(const auto& t:patch.trees[s]){if(count>=budget)break;const auto p=glm::vec3(t.position);if(!frustum.visible(p-glm::vec3(t.position.w*.3f,0,t.position.w*.3f),p+glm::vec3(t.position.w*.3f,t.position.w,t.position.w*.3f)))continue;instances_[s*2].push_back(t);++count;}
    depth_.use();depth_.set("uLightVP",projection);depth_.set("uDamage",glm::vec4(0));depth_.set("uMasked",0);glDisable(GL_CULL_FACE);
    for(int i=0;i<12;i+=2)if(!instances_[i].empty()){glBindBuffer(GL_ARRAY_BUFFER,buffer_);glBufferData(GL_ARRAY_BUFFER,instances_[i].size()*sizeof(TreeInstance),instances_[i].data(),GL_STREAM_DRAW);glBindVertexArray(meshes_[i]->vao);glDrawElementsInstanced(GL_TRIANGLES,meshes_[i]->count,GL_UNSIGNED_INT,nullptr,instances_[i].size());++draws;triangles+=meshes_[i]->count/3*instances_[i].size();}
    glEnable(GL_CULL_FACE);
}

}

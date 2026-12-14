#include "render/ForestRenderer.hpp"
#include "render/Renderer.hpp"
#include "render/AircraftLOD.hpp"
#include "render/TerrainLOD.hpp"
#include <map>
#include "render/GrassRenderer.hpp"
#include "render/WaterEffects.hpp"
#include "game/BoardingStairs.hpp"
#include "render/Frustum.hpp"
#include "render/Fog.hpp"
#include "world/Airport.hpp"
#include "world/AirportLayout.hpp"
#include "world/Scenery.hpp"
#include "world/Infrastructure.hpp"
#include "world/Region.hpp"
#include "flight/Aircraft.hpp"
#include "assets/AircraftRig.hpp"
#include <algorithm>
#include "core/Log.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <stb_image_write.h>
#include <stdexcept>
#include <cmath>
namespace av {
namespace {
Geometry oceanGeometry(int cells){
    Geometry g;g.vertices.reserve((cells+1)*(cells+1));
    const auto coordinate=[](float t){return std::sinh(t*10.5f)/std::sinh(10.5f)*200000.f;};
    for(int z=0;z<=cells;++z)for(int x=0;x<=cells;++x)g.vertices.push_back({{coordinate(x*2.f/cells-1),0,coordinate(z*2.f/cells-1)},{0,1,0},{0,0},{1,1,1}});
    for(int z=0;z<cells;++z)for(int x=0;x<cells;++x){const unsigned a=z*(cells+1)+x,b=a+1,c=a+cells+1,d=c+1;for(auto i:{a,c,b,b,c,d})g.indices.push_back(i);}
    return g;
}
Geometry airlinerBodyGeometry(){
    Geometry g;const float z[]={-19.8f,-19.4f,-18.5f,-17.f,-15.f,-12.f,-4.f,4.f,10.f,14.f,17.f,19.5f};
    const float radius[]={.02f,.45f,1.1f,1.65f,1.9f,1.9f,1.9f,1.9f,1.85f,1.4f,.8f,.05f};constexpr int sides=24;
    for(int ring=0;ring<12;++ring){const int lo=std::max(0,ring-1),hi=std::min(11,ring+1);const float slope=(radius[hi]-radius[lo])/(z[hi]-z[lo]);
        for(int i=0;i<sides;++i){const float a=i*glm::two_pi<float>()/sides;g.vertices.push_back({{cos(a)*radius[ring],sin(a)*radius[ring],z[ring]},glm::normalize(glm::vec3(cos(a),sin(a),-slope)),{i/float(sides),ring/11.f},{1,1,1}});}}
    for(int ring=0;ring<11;++ring)for(int i=0;i<sides;++i){const unsigned a=ring*sides+i,b=ring*sides+(i+1)%sides,c=a+sides,d=b+sides;g.indices.insert(g.indices.end(),{a,b,c,b,d,c});}
    return g;
}
struct TransportPart {Shape shape;glm::mat4 model;glm::vec3 colour;};
constexpr float parkedClearance=2.f;
std::vector<TransportPart> pilotParts(const RenderFrame& frame){
    std::vector<TransportPart> parts;
    const float yaw=std::atan2(-frame.pilotDirection.x,-frame.pilotDirection.z);
    const auto root=pose(frame.pilotFeet,glm::vec3(1),{0,yaw,0});
    auto part=[&](Shape shape,glm::vec3 p,glm::vec3 s,glm::vec3 c,glm::vec3 r=glm::vec3(0)){
        parts.push_back({shape,root*pose(p,s,r),c});
    };
    const glm::vec3 shirt(.72f,.76f,.75f),trousers(.035f,.055f,.08f),skin(.48f,.29f,.18f);
    part(Shape::Box,{0,1.18f,0},{.19f,.24f,.125f},shirt);
    part(Shape::Sphere,{0,1.39f,0},{.235f,.115f,.14f},shirt);
    part(Shape::Sphere,{0,.95f,0},{.18f,.10f,.12f},trousers);
    part(Shape::Sphere,{0,1.64f,0},{.13f,.17f,.125f},skin);
    part(Shape::Sphere,{0,1.63f,-.125f},{.035f,.04f,.035f},skin);
    part(Shape::Sphere,{0,1.77f,.015f},{.135f,.055f,.13f},{.055f,.045f,.035f});
    part(Shape::Box,{0,1.23f,-.15f},{.035f,.18f,.015f},trousers);
    part(Shape::Box,{0,1.42f,-.12f},{.25f,.025f,.035f},trousers);
    for(float side:{-1.f,1.f}){
        const float swing=std::sin(frame.pilotStride)*.48f*side;
        const auto hip=root*glm::translate(glm::mat4(1),{side*.12f,.88f,0})*glm::rotate(glm::mat4(1),swing,glm::vec3(1,0,0));
        parts.push_back({Shape::Cylinder,hip*pose({0,-.34f,0},{.085f,.34f,.085f}),trousers});
        parts.push_back({Shape::Sphere,hip*pose({0,-.73f,-.065f},{.095f,.075f,.17f}),{.025f,.023f,.022f}});
        const auto shoulder=root*glm::translate(glm::mat4(1),{side*.27f,1.4f,0})*glm::rotate(glm::mat4(1),-swing*.65f,glm::vec3(1,0,0));
        parts.push_back({Shape::Cylinder,shoulder*pose({0,-.16f,0},{.065f,.16f,.065f}),shirt});
        parts.push_back({Shape::Cylinder,shoulder*pose({0,-.41f,0},{.049f,.1f,.049f}),skin});
        parts.push_back({Shape::Sphere,shoulder*pose({0,-.54f,0},{.055f,.075f,.05f}),skin});
    }
    return parts;
}
std::vector<TransportPart> parkedGear(glm::vec3 origin){
    std::vector<TransportPart> parts;
    const auto root=pose(origin,glm::vec3(1),{0,glm::pi<float>(),0});
    for(auto location:{glm::vec3(-1,0,-2.8f),glm::vec3(-1,0,2.8f),glm::vec3(14,0,0)}){
        const float radius=location.x>5?.40f:.55f;
        parts.push_back({Shape::Cylinder,root*pose(location+glm::vec3(0,2.25f,0),{.095f,1.75f,.095f}),{.40f,.43f,.44f}});
        for(float side:{-1.f,1.f}){
            const auto wheel=location+glm::vec3(0,radius+.015f,side*.23f);
            parts.push_back({Shape::Cylinder,root*pose(wheel,{radius,.18f,radius},{glm::half_pi<float>(),0,0}),{.018f,.020f,.022f}});
            parts.push_back({Shape::Cylinder,root*pose(wheel+glm::vec3(0,0,side*.185f),{radius*.46f,.012f,radius*.46f},{glm::half_pi<float>(),0,0}),{.32f,.35f,.36f}});
        }
    }
    return parts;
}
Geometry mergeParts(const std::vector<TransportPart>& parts){
    Geometry combined;const auto box=boxGeometry(),sphere=sphereGeometry(12,20),cylinder=cylinderGeometry(16),wing=wingGeometry(),leftWing=wingGeometry(true),fin=finGeometry(),body=airlinerBodyGeometry();
    for(const auto& part:parts){const auto& source=part.shape==Shape::Cylinder?cylinder:part.shape==Shape::Sphere?sphere:part.shape==Shape::Wing?wing:part.shape==Shape::WingLeft?leftWing:part.shape==Shape::Fin?fin:part.shape==Shape::AirlinerBody?body:box;
        const auto base=static_cast<unsigned>(combined.vertices.size());const auto normal=glm::transpose(glm::inverse(glm::mat3(part.model)));
        for(auto vertex:source.vertices){vertex.position=part.model*glm::vec4(vertex.position,1);vertex.normal=glm::normalize(normal*vertex.normal);vertex.tint=part.colour;combined.vertices.push_back(vertex);}
        for(auto index:source.indices)combined.indices.push_back(base+index);
    }
    return combined;
}
std::vector<TransportPart> stairParts(bool flight,float height=3){
    std::vector<TransportPart> parts;const glm::vec3 white(.69f,.73f,.74f),metal(.24f,.28f,.30f),rubber(.018f,.021f,.024f),yellow(.83f,.52f,.045f);
    auto add=[&](Shape shape,glm::vec3 p,glm::vec3 half,glm::vec3 colour,glm::vec3 rotation=glm::vec3(0)){parts.push_back({shape,pose(p,half,rotation),colour});};
    auto beam=[&](glm::vec3 a,glm::vec3 b,float radius,glm::vec3 colour){
        const auto y=glm::normalize(b-a);auto x=glm::cross(y,glm::vec3(0,0,1));if(glm::length(x)<.01f)x=glm::cross(y,glm::vec3(1,0,0));x=glm::normalize(x);const auto z=glm::cross(x,y);
        glm::mat4 model(1);model[0]=glm::vec4(x*radius,0);model[1]=glm::vec4((b-a)*.5f,0);model[2]=glm::vec4(z*radius,0);model[3]=glm::vec4((a+b)*.5f,1);parts.push_back({Shape::Cylinder,model,colour});
    };
    constexpr float z=BoardingStairs::doorZ;const float lower=BoardingStairs::lowerX(height),length=BoardingStairs::run(height),cx=BoardingStairs::truckX(height);
    if(!flight){
        const auto body=BoardingStairs::vehicleBodies(height);for(int i=0;i<4;++i)add(Shape::Box,body[i].centre,body[i].half,i==1?metal:white);
        // Driver cab sits alongside the staircase, leaving its lower approach clear.
        add(Shape::Box,{cx-.8f,1.41f,z-2.035f},{.78f,.24f,.025f},{.055f,.14f,.19f});
        add(Shape::Box,{cx-1.97f,1.35f,z-1.4f},{.025f,.25f,.50f},{.055f,.14f,.19f});
        add(Shape::Sphere,{cx-.5f,1.91f,z-1.4f},{.10f,.09f,.10f},yellow);
        add(Shape::Box,{cx-.8f,.91f,z-2.075f},{.95f,.07f,.025f},yellow);
        for(float x:{cx-length*.26f,cx+length*.26f})for(float side:{-1.f,1.f}){
            add(Shape::Cylinder,{x,.42f,z+side*1.04f},{.40f,.16f,.40f},rubber,{glm::half_pi<float>(),0,0});
            add(Shape::Cylinder,{x,.42f,z+side*1.21f},{.19f,.02f,.19f},metal,{glm::half_pi<float>(),0,0});
            add(Shape::Box,{x,.48f,z+side*1.3f},{.08f,.40f,.08f},metal);
            add(Shape::Box,{x,.08f,z+side*1.3f},{.23f,.045f,.20f},yellow);
        }
        return parts;
    }
    const int count=BoardingStairs::stepCount(height);const float run=length/count;
    for(int i=0;i<count;++i){
        const float x=lower+(i+.5f)*run,y=(i+1)*height/count;
        add(Shape::Box,{x,y-.035f,z},{run*.5f,.035f,BoardingStairs::halfWidth},white);
        add(Shape::Box,{x-run*.5f+.015f,y-.09f,z},{.015f,.09f,BoardingStairs::halfWidth},metal);
        add(Shape::Box,{x-run*.5f+.025f,y+.004f,z},{.026f,.006f,BoardingStairs::halfWidth},yellow);
    }
    add(Shape::Box,{(BoardingStairs::topX+BoardingStairs::doorX)*.5f,height-.035f,z},{(BoardingStairs::doorX-BoardingStairs::topX)*.5f,.035f,BoardingStairs::halfWidth},white);
    // A thin adjustable bridge and rubber docking bumper meet the actual sill.
    add(Shape::Box,{BoardingStairs::doorX-.11f,height-.02f,z},{.14f,.02f,BoardingStairs::halfWidth},metal);
    for(float side:{-1.f,1.f})add(Shape::Box,{BoardingStairs::doorX-.025f,height+.025f,z+side*(BoardingStairs::halfWidth+.015f)},{.035f,.045f,.045f},rubber);
    for(float side:{-1.f,1.f}){
        const float edge=z+side*(BoardingStairs::halfWidth+.035f);
        beam({lower,.94f,edge},{BoardingStairs::topX,height+.94f,edge},.035f,white);
        beam({BoardingStairs::topX,height+.94f,edge},{BoardingStairs::doorX,height+.94f,edge},.035f,white);
        beam({lower,-.10f,edge},{BoardingStairs::topX,height-.1f,edge},.065f,metal);
        for(int i=0;i<=16;i+=4){const float t=i/16.f,x=glm::mix(lower,BoardingStairs::topX,t);beam({x,t*height,edge},{x,t*height+.94f,edge},.025f,white);}
    }
    return parts;
}
std::vector<TransportPart> fallbackParts(float gear,int variant=0){
    std::vector<TransportPart> parts={
        {Shape::AirlinerBody,glm::mat4(1),{.72f,.73f,.72f}},
        {Shape::Wing,pose({0,1.6f,15.8f},{1.15f,.7f,1.5f}),{.45f,.46f,.46f}},
        {Shape::WingLeft,pose({0,1.6f,15.8f},{1.15f,.7f,1.5f}),{.45f,.46f,.46f}},
        {Shape::Fin,pose({0,1.6f,16.6f},{1,4.9f,2}),{.22f,.31f,.38f}}};
    for(float side:{-1.f,1.f}){auto wing=pose({0,-.3f,.2f},{4.02f,1.4f,3.1f});wing[0].z=side*1.8f;parts.push_back({side>0?Shape::Wing:Shape::WingLeft,wing,{.45f,.47f,.48f}});}
    if(variant==2)parts.push_back({Shape::Sphere,pose({0,1.9f,-6},{1.4f,1.f,11.8f}),{.73f,.74f,.72f}});
    for(float side:{-1.f,1.f}){
        for(int e=0;e<(variant==2?2:1);++e){const float x=side*(5.2f+e*5),z=-5+e*3;
            parts.push_back({Shape::Box,pose({x,-.7f,z},{.13f,.65f,.7f}),{.31f,.33f,.34f}});
            parts.push_back({Shape::Cylinder,pose({x,-1.5f,z},{.95f,2.2f,.95f},{glm::half_pi<float>(),0,0}),{.66f,.68f,.67f}});
            parts.push_back({Shape::Cylinder,pose({x,-1.5f,z-2.23f},{.77f,.035f,.77f},{glm::half_pi<float>(),0,0}),{.035f,.045f,.05f}});
        }
        for(int window=0;window<28;++window)parts.push_back({Shape::Box,pose({side*1.83f,.65f,-13+window*.93f},{.055f,.16f,.12f}),{.045f,.12f,.16f}});
    }
    if(gear>.97f)for(const auto p:{glm::vec3(-2.7f,0,.4f),glm::vec3(2.7f,0,.4f),glm::vec3(0,0,-16.3f)}){
        parts.push_back({Shape::Box,pose(p+glm::vec3(0,-1.8f,0),{.1f,.8f,.1f}),{.3f,.31f,.31f}});
        parts.push_back({Shape::Cylinder,pose(p+glm::vec3(0,-2.7f,0),{.31f,.15f,.31f},{0,0,glm::half_pi<float>()}),{.025f,.026f,.027f}});
    }
    return parts;
}
std::vector<TransportPart> sportParts(bool gear){
    std::vector<TransportPart> p={{Shape::Sphere,pose({0,0,0},{.67f,.64f,3.25f}),{.72f,.12f,.055f}},
        {Shape::Box,pose({0,-.22f,0},{4.7f,.07f,.68f}),{.79f,.76f,.66f}},
        {Shape::Sphere,pose({0,.62f,-.50f},{.58f,.55f,1.12f}),{.075f,.15f,.20f}},
        {Shape::Box,pose({0,.28f,2.7f},{1.55f,.05f,.48f}),{.72f,.12f,.055f}},
        {Shape::Box,pose({0,1.0f,2.75f},{.06f,.75f,.55f}),{.72f,.12f,.055f}}};
    if(gear){for(const auto v:{glm::vec3(-1.05f,-.955f,.3f),glm::vec3(1.05f,-.955f,.3f),glm::vec3(0,-.955f,-1.9f)}){p.push_back({Shape::Cylinder,pose(v+glm::vec3(0,.3f,0),{.045f,.3f,.045f}),{.38,.4,.4}});p.push_back({Shape::Cylinder,pose(v,{.14f,.07f,.14f},{0,0,glm::half_pi<float>()}),{.018,.02,.022}});}}
    return p;
}
std::vector<TransportPart> cabinParts(int type){
    const glm::vec3 panel=type==1?glm::vec3(.17f,.24f,.25f):type==2?glm::vec3(.20f,.16f,.12f):glm::vec3(.12f,.14f,.16f);
    std::vector<TransportPart> p;
    auto box=[&](glm::vec3 at,glm::vec3 half,glm::vec3 c){p.push_back({Shape::Box,pose(at,half),c});};
    const bool jet=type<3;const float z=jet?-18.7f:-1.75f,y=jet?.55f:.22f,w=jet?1.65f:.7f;
    box({0,y,z},{w,.48f,.18f},panel);box({0,jet?-.9f:-.4f,jet?-17.f:-.5f},{w,.05f,jet?1.6f:.7f},{.10,.11,.12});
    if(jet){box({0,2.5f,-17.3f},{.65f,.10f,.8f},panel);for(float side:{-1.f,1.f}){box({side*1.8f,1.55f,-18.25f},{.06f,.80f,.055f},panel);box({side*.58f,-.4f,-16.7f},{.35f,.5f,.45f},{.13,.14,.15});}
        box({0,-.15f,-17.2f},{.26f,.55f,.8f},panel);for(int i=0;i<(type==2?4:2);++i)box({-.15f+i*.10f,.46f,-17.35f},{.035f,.18f,.055f},{.63,.63,.59});
        for(int i=0;i<18;++i)box({-.53f+(i%6)*.2f,2.38f,-17.8f+(i/6)*.23f},{.028f,.035f,.035f},i%4?glm::vec3(.42f):glm::vec3(.3f,.5f,.55f));
        if(type==1)box({-1.32f,.60f,-17.0f},{.045f,.20f,.06f},{.065,.07,.07});
        else for(float side:{-1.f,1.f}){box({side*.65f,.21f,-17.35f},{.035f,.3f,.045f},{.07,.075,.08});box({side*.65f,.47f,-17.35f},{.19f,.035f,.035f},{.07,.075,.08});}
    }else {box({0,-.15f,-.95f},{.025f,.25f,.03f},{.08,.08,.08});box({0,.08f,-.95f},{.16f,.025f,.025f},{.08,.08,.08});}
    if(type==2)for(auto& part:p)part.model=glm::translate(glm::mat4(1),{0,1,0})*part.model;
    return p;
}

}
Renderer::Renderer(const std::filesystem::path& root,const Terrain& terrain,const Quality& quality)
    :shader_(root/(quality.low?"shaders/low.vert":"shaders/basic.vert"),root/(quality.low?"shaders/low.frag":"shaders/basic.frag")),
     sky_(root/"shaders/sky.vert",root/(quality.low?"shaders/sky_low.frag":"shaders/sky.frag")),
     present_(root/"shaders/present.vert",root/"shaders/present.frag"),
     tonemap_(root/"shaders/present.vert",root/"shaders/tonemap.frag"),
     smoke_(root,quality.low?3072:8192),low_(quality.low),
     shadows_(root), box_(boxGeometry()),sphere_(sphereGeometry()),cylinder_(cylinderGeometry()),wing_(wingGeometry()),leftWing_(wingGeometry(true)),fin_(finGeometry()),
     cache_(quality.textureSize,quality.low?2.f:8.f),scale_(quality.scale),extent_(terrain.extent()){
    resourceRoot_=root;
    airlinerHull_=std::make_unique<Mesh>(airlinerBodyGeometry());
    ocean_=std::make_unique<Mesh>(oceanGeometry(quality.low?64:192));
    oceanAnimation_=cache_.load(root/"assets/effects/water/ocean_animation.png",false);
    waterEffects_=std::make_unique<WaterEffects>(root);
    lights_=worldLights(terrain);lightBeacons_=worldLightBeacons(terrain);
    expanded_=terrain.expanded();terrainCells_=terrain.cells();coreExtent_=terrain.coreExtent();coreCells_=terrain.coreCells();outerCells_=terrain.outerCells();
    softwareProfile_=quality.name=="software";
    std::vector<float> heights;for(const auto& vertex:terrain.geometry().vertices)heights.push_back(vertex.position.y);
    glGenTextures(1,&heightField_);glBindTexture(GL_TEXTURE_2D,heightField_);
    glTexImage2D(GL_TEXTURE_2D,0,GL_R32F,terrainCells_+1,terrainCells_+1,0,GL_RED,GL_FLOAT,heights.data());
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    smokeSprites_.reserve(quality.low?3072:8192);
    surfaceWorld_=std::make_unique<SurfaceWorld>(&terrain);
    grassRenderer_=std::make_unique<GrassRenderer>(root,terrain,quality.low);
    forestRenderer_=std::make_unique<ForestRenderer>(root,terrain,quality.low,softwareProfile_);
    cockpit_=std::make_unique<ModelRenderer>(root,quality.low?1024:2048,quality.low);
    cockpit_->load(root/"assets/models/b738/cockpit.glb");cockpitFleet_=0;
    if(expanded_){
        parkedBoeing_=std::make_unique<ModelRenderer>(root,quality.textureSize,quality.low);
        parked757_=std::make_unique<ModelRenderer>(root,quality.textureSize,quality.low);
        parkedBoeing_->load(root/"assets/models/b738/exterior.glb");
        parked757_->load(root/"assets/models/b757/aircraft.glb");
        parked757LOD_=std::make_unique<ModelRenderer>(root,quality.textureSize,quality.low);parked757LOD_->load(root/"assets/models/b757/parked.glb");
        parkedWidebody_=std::make_unique<ModelRenderer>(root,quality.textureSize,quality.low);parkedWidebody_->load(root/"assets/models/etihad/aircraft.glb");
    }
    for(int i=0;i<6;++i){fleetBodies_[i]=std::make_unique<Mesh>(mergeParts(i<3?fallbackParts(0,i):sportParts(false)));
        auto complete=i<3?fallbackParts(1,i):sportParts(true);const auto base=i<3?fallbackParts(0,i):sportParts(false);complete.erase(complete.begin(),complete.begin()+base.size());fleetGears_[i]=std::make_unique<Mesh>(mergeParts(complete));fleetCabins_[i]=std::make_unique<Mesh>(mergeParts(cabinParts(i)));}
    fleetTrainer_=std::make_unique<ModelRenderer>(root,quality.low?512:1024,quality.low);fleetTrainer_->load(root/"assets/models/c182/aircraft.glb");fleetTrainer_->setGroundEquipment(true);
    fleetTrainerLOD_=std::make_unique<ModelRenderer>(root,quality.low?512:1024,quality.low);fleetTrainerLOD_->load(root/"assets/models/c182/parked.glb");
    parkedFighter_=std::make_unique<ModelRenderer>(root,quality.textureSize,quality.low);parkedFighter_->load(root/"assets/models/mig29/aircraft.glb");
    parkedBeluga_=std::make_unique<ModelRenderer>(root,quality.textureSize,quality.low);parkedBeluga_->load(root/"assets/models/beluga/aircraft.glb");
    if(expanded_){const ModelRenderer* source[]={parkedBoeing_.get(),parked757_.get(),parkedWidebody_.get(),fleetTrainer_.get(),parkedFighter_.get(),parkedBeluga_.get()};
        for(int f=0;f<6;++f)if(source[f]->asset()){auto lod=parkedAircraftLOD(*source[f]->asset(),f==3?.18f:f==4?.30f:f==2?.9f:.6f);parkedLOD_[f]=std::make_unique<Mesh>(lod);log::info("Static aircraft LOD "+std::to_string(f)+": "+std::to_string(parkedLOD_[f]->triangles())+" triangles, one batch");}}
    parkedGearMesh_=std::make_unique<Mesh>(mergeParts(parkedGear({0,0,0})));
    stairTruckMesh_=std::make_unique<Mesh>(mergeParts(stairParts(false)));stairFlightMesh_=std::make_unique<Mesh>(mergeParts(stairParts(true)));
    for(int f=0;f<4;++f){const int type=f==3?5:f;parkedStairHeights_[f]=fleetBoardingStairs(type,fleetPose(type,0),*surfaceWorld_).height;
        parkedStairFlights_[f]=std::make_unique<Mesh>(mergeParts(stairParts(true,parkedStairHeights_[f])));parkedStairTrucks_[f]=std::make_unique<Mesh>(mergeParts(stairParts(false,parkedStairHeights_[f])));}
    pilotModel_=std::make_unique<ModelRenderer>(root,1024,quality.low);
    if(pilotModel_->load(root/"assets/models/pilot/pilot.gltf")){
        const auto asset=pilotModel_->asset();pilotBindPose_=modelWorldMatrices(*asset);
        pilotRig_.bind(*asset);
        pilotScale_=1.8f/(asset->maximum.y-asset->minimum.y);
        pilotOrigin_={-(asset->minimum.x+asset->maximum.x)*.5f,-asset->minimum.y,-(asset->minimum.z+asset->maximum.z)*.5f};
        updatePilotPose(RenderFrame{});
    }
    population_=std::make_unique<AirportPopulation>(terrain);people_.reserve(96);
    for(int gender=0;gender<2;++gender){
        peopleModels_[gender]=std::make_unique<ModelRenderer>(root,512,quality.low);
        if(!peopleModels_[gender]->load(root/(gender?"assets/models/passengers/female.gltf":"assets/models/pilot/civilian.gltf")))continue;
        const auto asset=peopleModels_[gender]->asset();peopleScale_[gender]=1.f/(asset->maximum.y-asset->minimum.y);
        peopleOrigin_[gender]={-(asset->minimum.x+asset->maximum.x)*.5f,-asset->minimum.y,-(asset->minimum.z+asset->maximum.z)*.5f};
        HumanRig rig;if(!gender)rig.bind(*asset);
        int walk=-1,idle=-1;for(std::size_t i=0;i<asset->animations.size();++i){if(asset->animations[i].name=="walk")walk=static_cast<int>(i);if(asset->animations[i].name=="idol")idle=static_cast<int>(i);}
        for(int pose=0;pose<=16;++pose){
            const float phase=(pose-1)*glm::two_pi<float>()/16;
            const auto world=gender?modelWorldMatrices(*asset,pose&&walk>=0?asset->animations[walk].duration*(pose-1)/16.f:0,pose?walk:idle):rig.pose({pose?phase:0,pose?1.f:0,false,{0,0}});
            peopleModels_[gender]->cachePose(pose,world);peopleModels_[gender]->cachePose(pose+20,world,true);
        }
    }
    suitcaseMesh_=std::make_unique<Mesh>(mergeParts({
        {Shape::Box,pose({.31f,.28f,.28f},{.16f,.25f,.11f}),{.10f,.15f,.20f}},
        {Shape::Box,pose({.31f,.70f,.26f},{.011f,.22f,.011f}),{.35f,.37f,.39f}},
        {Shape::Box,pose({.31f,.92f,.26f},{.085f,.012f,.012f}),{.04f,.04f,.045f}},
        {Shape::Cylinder,pose({.19f,.055f,.28f},{.045f,.03f,.045f},{0,0,glm::half_pi<float>()}),{.02f,.02f,.02f}},
        {Shape::Cylinder,pose({.43f,.055f,.28f},{.045f,.03f,.045f},{0,0,glm::half_pi<float>()}),{.02f,.02f,.02f}}}));
    staffVestMesh_=std::make_unique<Mesh>(mergeParts({
        {Shape::Box,pose({0,1.19f,-.105f},{.16f,.025f,.005f}),{.8f,.82f,.78f}},
        {Shape::Box,pose({0,1.31f,-.12f},{.17f,.022f,.005f}),{.8f,.82f,.78f}},
        {Shape::Box,pose({0,1.19f,.135f},{.16f,.025f,.005f}),{.8f,.82f,.78f}},
        {Shape::Box,pose({0,1.31f,.14f},{.17f,.022f,.005f}),{.8f,.82f,.78f}}}));
    facade_=cache_.load(root/"assets/textures/facade.png");
    for(auto& patch:sceneryGeometry(terrain))scenery_.push_back({Mesh(patch.nearMesh),Mesh(patch.farMesh),patch.minimum,patch.maximum,patch.vegetation});
    models_=std::make_unique<ModelRenderer>(root,quality.textureSize,quality.low);
    paint_=cache_.load(root/"assets/textures/aircraft_paint.png");grass_=cache_.load(root/"assets/textures/meadow_albedo.jpg");meadowNormal_=cache_.load(root/"assets/textures/meadow_normal.jpg",false);sand_=cache_.load(root/"assets/textures/sand.jpg");rock_=cache_.load(root/"assets/textures/rock.jpg");asphalt_=cache_.load(root/"assets/textures/asphalt.jpg");
    roads_=std::make_unique<Texture>(makeRoadMask(terrain.expanded()?2048:quality.roadSize,coreExtent_),terrain.expanded()?2048:quality.roadSize,terrain.expanded()?2048:quality.roadSize,false,false,1.f,true);
    const auto& geometry=terrain.geometry();const int cells=terrain.cells(),n=cells+1,block=terrain.expanded()?32:16;
    for(int z=0;z<cells;z+=block)for(int x=0;x<cells;x+=block){
        Geometry part;const int w=std::min(block,cells-x),h=std::min(block,cells-z);glm::vec3 minimum(1e9f),maximum(-1e9f);
        for(int j=0;j<=h;++j)for(int i=0;i<=w;++i){const auto& v=geometry.vertices[static_cast<std::size_t>(z+j)*n+x+i];part.vertices.push_back(v);minimum=glm::min(minimum,v.position);maximum=glm::max(maximum,v.position);}
        for(int j=0;j<h;++j)for(int i=0;i<w;++i){const unsigned a=j*(w+1)+i,b=a+1,c=a+w+1,d=c+1;part.indices.insert(part.indices.end(),{a,c,b,b,c,d});}
        if(maximum.y<=Terrain::seaLevel)continue; // Fully submerged seabed is covered by ocean.
        int airports=0,districts=0;
        for(std::size_t i=0;i<regionAirports().size();++i){const auto& a=regionAirports()[i];if(maximum.x>=a.centre.x-80&&minimum.x<=a.centre.x+400&&maximum.z>=a.centre.y-a.halfLength-100&&minimum.z<=a.centre.y+a.halfLength+100)airports|=1<<i;}
        for(std::size_t i=0;i<regionTowns().size();++i){const auto p=regionTowns()[i];const float radius=settlementRadius(i);if(maximum.x>=p.x-radius&&minimum.x<=p.x+radius&&maximum.z>=p.y-radius&&minimum.z<=p.y+radius)districts|=1<<i;}
        chunks_.push_back({Mesh(part),Mesh(terrainChunkLOD(part,w,h)),minimum,maximum,airports,districts});
    }
    const auto airport=airportGeometry(terrain.expanded());
    for(int group:{0,1,2,3,5}){
        std::map<std::pair<int,int>,Geometry> bins;const auto& geometry=airport[group];
        for(std::size_t t=0;t+2<geometry.indices.size();t+=3){const auto& a=geometry.vertices[geometry.indices[t]];const auto& b=geometry.vertices[geometry.indices[t+1]];const auto& c=geometry.vertices[geometry.indices[t+2]];const auto centre=(a.position+b.position+c.position)/3.f;
            auto& bin=bins[{int(std::floor(centre.x/512)),int(std::floor(centre.z/512))}];const auto base=unsigned(bin.vertices.size());bin.vertices.insert(bin.vertices.end(),{a,b,c});bin.indices.insert(bin.indices.end(),{base,base+1,base+2});}
        for(auto& pair:bins){const auto& geometry=pair.second;glm::vec3 lo(1e9f),hi(-1e9f);for(const auto& v:geometry.vertices){lo=glm::min(lo,v.position);hi=glm::max(hi,v.position);}airport_.push_back({Mesh(geometry),lo,hi,group});}
    }
    if(expanded_)for(const auto& group:infrastructureGeometry(terrain))infrastructure_.emplace_back(group);
    glGenVertexArrays(1,&skyVao_);glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);glCullFace(GL_BACK);
    shader_.use();shader_.set("uAirportMask",63);shader_.set("uDistrictMask",33554431);shader_.set("uHeightField",9);shader_.set("uTerrainCells",terrainCells_);shader_.set("uCoreCells",coreCells_);shader_.set("uOuterCells",outerCells_);shader_.set("uCoreHalf",coreExtent_*.5f);shader_.set("uRoadExtent",coreExtent_);shader_.set("uExpanded",expanded_?1:0);
    for(std::size_t i=0;i<regionTowns().size();++i){const auto p=regionTowns()[i];shader_.set(("uTowns["+std::to_string(i)+"]").c_str(),glm::vec4(p,settlementRadius(i),settlementStreet(i)));}
    for(std::size_t i=0;i<regionAirports().size();++i){const auto& a=regionAirports()[i];shader_.set(("uAirports["+std::to_string(i)+"]").c_str(),glm::vec4(a.centre.x,a.centre.y,a.halfWidth,a.halfLength));}shader_.set("uArchitecture",8);shader_.set("uAlbedo",0);shader_.set("uGrass",1);shader_.set("uSand",2);shader_.set("uRock",3);shader_.set("uAsphalt",4);shader_.set("uRoadMask",5);
    log::info("GLSL 330 shaders compiled; terrain/sky/water and procedural mesh buffers uploaded");
    log::info("Graphics: quality="+quality.name+", texture cap="+std::to_string(quality.textureSize)+", terrain triangles="+std::to_string(cells*cells*2)+", culling chunks="+std::to_string(chunks_.size())+", spatial airport batches="+std::to_string(airport_.size()));
    shader_.set("uGrassNormal",10);
    log::info("Terrain colour/normal maps use mipmaps and anisotropic filtering; grass material repeats at its authored 1.4 m size");
}
Renderer::~Renderer(){
    if(skyColour_)glDeleteTextures(1,&skyColour_);
    if(skyTarget_)glDeleteFramebuffers(1,&skyTarget_);
    if(localShadowTexture_)glDeleteTextures(1,&localShadowTexture_);
    if(localShadowTarget_)glDeleteFramebuffers(1,&localShadowTarget_);
    if(displayColour_)glDeleteTextures(1,&displayColour_);
    if(displayTarget_)glDeleteFramebuffers(1,&displayTarget_);
    if(msDepth_)glDeleteRenderbuffers(1,&msDepth_);
    if(msColour_)glDeleteRenderbuffers(1,&msColour_);
    if(msTarget_)glDeleteFramebuffers(1,&msTarget_);
    if(heightField_)glDeleteTextures(1,&heightField_);
    if(opaqueDepth_)glDeleteTextures(1,&opaqueDepth_);
    if(skyVao_)glDeleteVertexArrays(1,&skyVao_);
    if(depthTarget_)glDeleteRenderbuffers(1,&depthTarget_);
    if(colourTarget_)glDeleteTextures(1,&colourTarget_);
    if(target_)glDeleteFramebuffers(1,&target_);
}
void Renderer::setAntialiasing(int requested){
    if(requested!=0&&requested!=2&&requested!=4&&requested!=8)throw std::invalid_argument("MSAA must be 0, 2, 4 or 8");
    if(requested==requestedSamples_)return;
    requestedSamples_=requested;
    if(maxSamples_<0){GLint maximum=0;glGetIntegerv(GL_MAX_SAMPLES,&maximum);maxSamples_=maximum;}
    samples_=requested>1?std::min(requested,maxSamples_):0;
    if(samples_<2)samples_=0;
}
void Renderer::resolve(GLbitfield mask){
    if(samples_<=1)return;
    glBindFramebuffer(GL_READ_FRAMEBUFFER,msTarget_);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,target_);
    glBlitFramebuffer(0,0,sceneWidth_,sceneHeight_,0,0,sceneWidth_,sceneHeight_,mask,GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER,msTarget_);
}
void Renderer::resizeTarget(int width,int height){
    if(target_&&allocatedWidth_==width&&allocatedHeight_==height&&allocatedSamples_==samples_)return;
    if(!target_)glGenFramebuffers(1,&target_);
    if(!colourTarget_)glGenTextures(1,&colourTarget_);
    if(!opaqueDepth_)glGenTextures(1,&opaqueDepth_);
    if(!depthTarget_)glGenRenderbuffers(1,&depthTarget_);
    glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,colourTarget_);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA16F,width,height,0,GL_RGBA,GL_FLOAT,nullptr);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D,opaqueDepth_);
    glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,width,height,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glBindRenderbuffer(GL_RENDERBUFFER,depthTarget_);glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,width,height);
    glBindFramebuffer(GL_FRAMEBUFFER,target_);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,colourTarget_,0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depthTarget_);
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)throw std::runtime_error("Scene framebuffer is incomplete");
    if(!displayTarget_)glGenFramebuffers(1,&displayTarget_);
    if(!displayColour_)glGenTextures(1,&displayColour_);
    glBindTexture(GL_TEXTURE_2D,displayColour_);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glBindFramebuffer(GL_FRAMEBUFFER,displayTarget_);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,displayColour_,0);
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)throw std::runtime_error("Display-colour framebuffer is incomplete");
    if(samples_>1){
        if(!msTarget_)glGenFramebuffers(1,&msTarget_);
        if(!msColour_)glGenRenderbuffers(1,&msColour_);
        if(!msDepth_)glGenRenderbuffers(1,&msDepth_);
        glBindFramebuffer(GL_FRAMEBUFFER,msTarget_);
        glBindRenderbuffer(GL_RENDERBUFFER,msColour_);glRenderbufferStorageMultisample(GL_RENDERBUFFER,samples_,GL_RGBA16F,width,height);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,msColour_);
        glBindRenderbuffer(GL_RENDERBUFFER,msDepth_);glRenderbufferStorageMultisample(GL_RENDERBUFFER,samples_,GL_DEPTH_COMPONENT24,width,height);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,msDepth_);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)throw std::runtime_error("Multisample scene framebuffer is incomplete");
    }
    if(softwareProfile_){
        if(!skyTarget_)glGenFramebuffers(1,&skyTarget_);
        if(!skyColour_)glGenTextures(1,&skyColour_);
        glBindTexture(GL_TEXTURE_2D,skyColour_);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA16F,std::max(1,width/2),std::max(1,height/2),0,GL_RGBA,GL_FLOAT,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glBindFramebuffer(GL_FRAMEBUFFER,skyTarget_);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,skyColour_,0);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)throw std::runtime_error("Software sky framebuffer is incomplete");
    }
    allocatedWidth_=width;allocatedHeight_=height;allocatedSamples_=samples_;
    log::info("Scene framebuffer: "+std::to_string(width)+"x"+std::to_string(height)+", MSAA="+std::to_string(samples_)+", FXAA="+(fxaa_?"on":"off"));
}
void Renderer::shadowPass(RenderFrame& frame, ShadowQuality quality, float bias, bool debug,
                          const Aircraft& aircraft, bool imported, const glm::mat4& placement,
                          bool animate, int clip) {
    models_->setGroundEquipment(frame.groundEquipment);
    frame_=frame;casterDraws_ = casterTriangles_ = 0;
    if(frame.stairsVisible)prepareStairs(frame.stairsHeight);
    preparePeople(frame);
    frame.shadow = {};frame.localLights={};
    if(frame.crash&&frame.crash->active()){
        const auto& crash=*frame.crash;
        frame.localLights.firePosition={crash.building()?crash.buildingFlameAnchor(0):(crash.water()?crash.waterOrigin():crash.impact())+glm::vec3(0,3,0),frame.transport?85.f:35.f};
        frame.localLights.fireStrength=crash.fireStrength()*18.f;
    }
    if(frame.lighting&&frame.environment.night>.01f){
        auto sorted=lights_;std::sort(sorted.begin(),sorted.end(),[&](const auto& a,const auto& b){return glm::length(a.position-frame.eye)<glm::length(b.position-frame.eye);});
        const int budget=low_?3:8;const float boundary=sorted.empty()?1.f:glm::length(sorted[std::min(int(sorted.size())-1,budget-1)].position-frame.eye)+1.f;
        float localNear=.5f;
        for(const auto& lamp:sorted){if(frame.localLights.count>=budget)break;const float distance=glm::length(lamp.position-frame.eye);if(distance>lamp.range*2+180)continue;
            const float weight=(1-glm::smoothstep(boundary*.55f,boundary,distance))*lightDistanceWeight(lamp,frame.eye);
            const int i=frame.localLights.count++;if(i==0)localNear=lamp.marker()||lamp.ceiling()?.1f:.5f;frame.localLights.positions[i]={lamp.position,lamp.range};frame.localLights.colours[i]={lamp.colour*frame.environment.night*(lamp.ceiling()?10.f:8.f)*weight,1};}
        if(frame.localLights.count&&!softwareProfile_&&quality!=ShadowQuality::Off){
            if(!localShadowTarget_){glGenFramebuffers(1,&localShadowTarget_);glGenTextures(1,&localShadowTexture_);glActiveTexture(GL_TEXTURE12);glBindTexture(GL_TEXTURE_2D,localShadowTexture_);
                glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,512,512,0,GL_DEPTH_COMPONENT,GL_FLOAT,nullptr);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_FUNC,GL_LEQUAL);
                glBindFramebuffer(GL_FRAMEBUFFER,localShadowTarget_);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,localShadowTexture_,0);glDrawBuffer(GL_NONE);glReadBuffer(GL_NONE);if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)throw std::runtime_error("Local light shadow target incomplete");}
            glActiveTexture(GL_TEXTURE12);glBindSampler(12,0);glBindTexture(GL_TEXTURE_2D,localShadowTexture_);glBindFramebuffer(GL_FRAMEBUFFER,localShadowTarget_);glViewport(0,0,512,512);glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glClear(GL_DEPTH_BUFFER_BIT);
            const auto eye=glm::vec3(frame.localLights.positions[0]);frame.localLights.projection=glm::perspective(glm::radians(125.f),1.f,localNear,frame.localLights.positions[0].w)*glm::lookAt(eye,eye+glm::vec3(0,-1,0),glm::vec3(0,0,-1));frame.localLights.shadow=true;
            auto& depth=shadows_.depthShader;depth.use();depth.set("uLightVP",frame.localLights.projection);depth.set("uDamage",frame.crash?frame.crash->damage():glm::vec4(0));depth.set("uModel",glm::mat4(1));const Frustum localFrustum(frame.localLights.projection);
            const auto cast=[&](const Mesh& mesh){mesh.draw();++casterDraws_;casterTriangles_+=mesh.triangles();};
            for(const auto& chunk:chunks_)if(localFrustum.visible(chunk.minimum,chunk.maximum))cast(chunk.mesh);
            for(const auto& patch:scenery_)if(localFrustum.visible(patch.minimum,patch.maximum))cast(patch.nearMesh);
            for(const auto& batch:airport_)if((batch.group==0||batch.group==5)&&localFrustum.visible(batch.minimum,batch.maximum))cast(batch.mesh);
            if(frame.pilotVisible&&pilotModel_->asset()){updatePilotPose(frame);const auto stats=pilotModel_->drawPoseDepth(depth,pilotPlacement(frame),pilotPose_);casterDraws_+=stats.draws;casterTriangles_+=stats.triangles;}
            parkedFleetDepth(depth,frame,localFrustum);
            if(frame.aircraftVisible&&imported){const auto stats=models_->drawDepth(depth,frame,aircraft,placement,animate,clip);casterDraws_+=stats.draws;casterTriangles_+=stats.triangles;}
            else if(frame.aircraftVisible&&(frame.transport||fleetIndex_==4)){depth.set("uModel",frame.aircraft.matrix());cast(*fleetBodies_[fleetIndex_]);if(frame.gearFraction>.03f)cast(*fleetGears_[fleetIndex_]);}
            glBindFramebuffer(GL_FRAMEBUFFER,0);
        }
    }
    if(frame.crash&&frame.crash->flash()>.005f){auto& light=frame.localLights;if(light.count==0)light.shadow=false;const int i=std::min(light.count,7);light.count=std::min(light.count+1,8);light.positions[i]={(frame.crash->water()?frame.crash->waterOrigin():frame.crash->impact())+glm::vec3(0,4,0),75};light.colours[i]={glm::vec3(1,.28f,.045f)*frame.crash->flash()*50.f,1};}
    // Nearby burning sections illuminate the surfaces they fall past, within
    // the existing eight-light budget. The first lamp retains its shadow map.
    if(frame.crash&&frame.crash->fireStrength()>.01f){auto& light=frame.localLights;
        for(int section:{3,4,5,6}){if(light.count>=8)break;const auto& p=frame.crash->parts()[section];
            if(frame.crash->water()&&p.position.y<frame.crash->impact().y)continue;
            const int i=light.count++;light.positions[i]={p.position+glm::vec3(0,2,0),30};light.colours[i]={glm::vec3(1,.22f,.025f)*frame.crash->fireStrength()*10.f,1};}
    }
    if(frame.fleetIndex==4&&frame.engineOn&&!frame.crash){auto& lights=frame.localLights;const auto exhaust=fleetExhausts(4);const auto at=glm::vec3(frame.aircraft.matrix()*glm::vec4((exhaust[0]+exhaust[1])*.5f,1));
        const int i=std::min(lights.count,7);lights.count=std::min(lights.count+1,8);lights.positions[i]={at,10};lights.colours[i]={fighterExhaustColour(frame.throttle)*(.4f+frame.throttle*2),1};}
    depthView_ = false;
    if (quality == ShadowQuality::Off || frame.environment.sunStrength <= .001f ||
        (!debug && (!frame.lighting || frame.normals))) return;
    depthView_ = debug;
    const auto focus=frame.pilotVisible?frame.pilotFeet+glm::vec3(0,1,0):frame.aircraft.position;
    frame.shadow = shadows_.begin(focus, frame.environment.sunDirection, quality, bias);
    Shader& depth = shadows_.depthShader;
    const Frustum frustum(frame.shadow.projection.matrix);
    auto cast = [&](const Mesh& mesh) {
        mesh.draw();
        ++casterDraws_;
        casterTriangles_ += mesh.triangles();
    };
    depth.set("uDamage",frame.crash?frame.crash->damage():glm::vec4(0));
    forestRenderer_->shadow(frame.shadow.projection.matrix,casterDraws_,casterTriangles_);depth.use();
    depth.set("uModel", glm::mat4(1));
    for (const auto& chunk : chunks_)
        if (frustum.visible(chunk.minimum, chunk.maximum)) cast(chunk.mesh);
    // Pavement and markings receive shadows. The terrain beneath casts
    // their ground plane, so millimetre-high paint cannot shadow the asphalt.
    for(const auto& patch:scenery_)if(frustum.visible(patch.minimum,patch.maximum))cast(patch.nearMesh);
    for(const auto& group:infrastructure_)cast(group);
    for(const auto& batch:airport_)if(batch.group!=1&&frustum.visible(batch.minimum,batch.maximum))cast(batch.mesh);
    if(frame.pilotVisible){
        if(pilotModel_->asset()){updatePilotPose(frame);const auto stats=pilotModel_->drawPoseDepth(depth,pilotPlacement(frame),pilotPose_);casterDraws_+=stats.draws;casterTriangles_+=stats.triangles;}
        else for(const auto& part:pilotParts(frame)){depth.set("uModel",part.model);cast(mesh(part.shape));}
    }
    for(const auto& p:people_){if(glm::length(p.feet-focus)>65)continue;auto& model=peopleModels_[p.female?1:0];if(!model->asset())continue;
        const auto stats=model->drawCachedPoseDepth(depth,personPlacement(p),personPose(p));casterDraws_+=stats.draws;casterTriangles_+=stats.triangles;
    }
    if(frame.stairsVisible){depth.set("uModel",frame.stairsRoot);cast(*stairTruckMesh_);depth.set("uModel",frame.stairsRoot);cast(*stairFlightMesh_);}
    parkedFleetDepth(depth,frame,frustum);
    if(frame.crash&&frame.crash->active()){
        for(int i=0;i<CrashSequence::sections;++i)if(wreckMeshes_[i]){const auto& p=frame.crash->parts()[i];depth.set("uModel",glm::translate(glm::mat4(1),p.position)*glm::mat4_cast(p.rotation)*glm::scale(glm::mat4(1),frame.crash->scale()));cast(*wreckMeshes_[i]);}
    }
    if(!frame.aircraftVisible){shadows_.end();return;}
    if (imported) {
        const auto stats = models_->drawDepth(depth, frame, aircraft, placement, animate, clip);
        casterDraws_ += stats.draws;
        casterTriangles_ += stats.triangles;
    } else if(frame.transport||fleetIndex_==4){
        depth.set("uModel",frame.aircraft.matrix());cast(*fleetBodies_[fleetIndex_]);if(frame.gearFraction>.03f)cast(*fleetGears_[fleetIndex_]);
    } else {
        for (const auto& part : aircraft.visualParts()) {
            if (!(part.visibility & 1)) continue;
            depth.set("uModel", aircraft.scene().node(part.node).world);
            cast(mesh(part.shape));
        }
    }
    shadows_.end();
}
void Renderer::showDepthMap(int width, int height) {
    rainVisible_=0;
    sceneWidth_ = width;
    sceneHeight_ = height;
    visibleChunks_ = 0;
    draws_ = casterDraws_ + 1;
    triangles_ = casterTriangles_ + 1;
    shadows_.debugView(width, height, skyVao_);
}
void Renderer::begin(int width,int height,const RenderFrame& frame){
    frame_=frame;if(frame.stairsVisible)prepareStairs(frame.stairsHeight);draws_=casterDraws_;triangles_=casterTriangles_;visibleChunks_=0;windowWidth_=width;windowHeight_=height;
    occlusion_.reset(frame.viewProjection,frame.eye);
    if(frame.culling&&!frame.wireframe){
        if(expanded_){for(const auto& a:regionAirports())if(glm::length(glm::vec2(frame.eye.x-a.centre.x,frame.eye.z-a.centre.y))<1000)for(const auto& wall:fleetHangars(a))occlusion_.add(glm::vec3(wall.centre),glm::vec3(wall.half));}
        else for(const auto& wall:hangarStructure())occlusion_.add(glm::vec3(wall.centre),glm::vec3(wall.half));
    }
    const float scale=scale_; // Explicit scene scale is honoured on every driver.
    sceneWidth_=std::max(1,static_cast<int>(std::lround(width*scale)));sceneHeight_=std::max(1,static_cast<int>(std::lround(height*scale)));
    resizeTarget(sceneWidth_,sceneHeight_);
    glBindFramebuffer(GL_FRAMEBUFFER,sceneTarget());glEnable(GL_MULTISAMPLE);
    models_->clearTransparent();
    glViewport(0,0,sceneWidth_,sceneHeight_);glDisable(GL_FRAMEBUFFER_SRGB);glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    const auto& e=frame.environment;
    // Full-screen sky is independent of scene geometry and never writes depth.
    glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);glDisable(GL_CULL_FACE);glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);
    const auto projection=frame.hasProjection?glm::dmat3(frame.projection):glm::dmat3(frame.viewProjection)*glm::inverse(glm::dmat3(frame.view));
    sky_.use();sky_.set("uRayScale",glm::vec3(1.f/projection[0][0],1.f/projection[1][1],-1));sky_.set("uCameraRotation",glm::transpose(glm::mat3(frame.view)));sky_.set("uEye",frame.eye);sky_.set("uSunDirection",e.sunDirection);sky_.set("uSunColour",e.sunColour);sky_.set("uSunStrength",e.sunStrength);sky_.set("uHorizon",e.horizon);sky_.set("uZenith",e.zenith);setFogUniforms(sky_,e);sky_.set("uNight",e.night);
    sky_.set("uCloudCover",frame.weather.clouds);sky_.set("uCloudOffset",frame.weatherDrift);
    sky_.set("uCloudSeed",static_cast<float>(frame.weather.seed%65536));sky_.set("uAmbient",e.ambient);
    // Clouds/atmosphere dominated the software-renderer diagnostic. Filter
    // this background at half scene resolution, keeping world geometry and
    // cockpit detail at the selected scene resolution. Hardware stays native.
    const bool filteredSky=softwareProfile_&&samples_==0&&sceneWidth_>=64&&sceneHeight_>=64;
    if(filteredSky){glBindFramebuffer(GL_FRAMEBUFFER,skyTarget_);glViewport(0,0,sceneWidth_/2,sceneHeight_/2);}
    glBindVertexArray(skyVao_);glDrawArrays(GL_TRIANGLES,0,3);++draws_;++triangles_;
    if(filteredSky){glBindFramebuffer(GL_READ_FRAMEBUFFER,skyTarget_);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,sceneTarget());glBlitFramebuffer(0,0,sceneWidth_/2,sceneHeight_/2,0,0,sceneWidth_,sceneHeight_,GL_COLOR_BUFFER_BIT,GL_LINEAR);glBindFramebuffer(GL_FRAMEBUFFER,sceneTarget());glViewport(0,0,sceneWidth_,sceneHeight_);}
    glDepthMask(GL_TRUE);glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);glPolygonMode(GL_FRONT_AND_BACK,frame.wireframe?GL_LINE:GL_FILL);
    shader_.use();frame.shadow.uniforms(shader_);frame.localLights.uniforms(shader_);shader_.set("uViewProjection",frame.hasProjection?frame.projection*glm::mat4(glm::mat3(frame.view)):frame.viewProjection);shader_.set("uRasterOrigin",frame.hasProjection?frame.eye:glm::vec3(0));shader_.set("uEye",frame.eye);shader_.set("uUnlit",0.f);
    shader_.set("uSunDirection",e.sunDirection);shader_.set("uSunColour",e.sunColour);shader_.set("uSunStrength",e.sunStrength);shader_.set("uAmbient",e.ambient);shader_.set("uHorizon",e.horizon);shader_.set("uZenith",e.zenith);setFogUniforms(shader_,e);
    shader_.set("uTextures",frame.textures?1.f:0.f);shader_.set("uLighting",frame.lighting?1.f:0.f);shader_.set("uNormals",frame.normals?1.f:0.f);shader_.set("uTerrainExtent",extent_);shader_.set("uSeaLevel",Terrain::seaLevel);shader_.set("uTime",static_cast<float>(frame.seconds));shader_.set("uCityNight",e.night);
    shader_.set("uDoorOpen",0);shader_.set("uDoorFrame",glm::inverse(frame.aircraft.matrix()));
    shader_.set("uDamage",frame.crash?frame.crash->damage():glm::vec4(0));shader_.set("uCabinCut",glm::vec4(0));
    shader_.set("uInstrument",0);shader_.set("uFlightData",frame.flightData);shader_.set("uNavigationData",frame.navigationData);
    shader_.set("uWetness",frame.weather.rain);
    shader_.set("uWaveWind",glm::vec2(frame.actualWind.x,frame.actualWind.z));shader_.set("uWaveStrength",std::clamp(glm::length(frame.actualWind)*.06f+frame.weather.rain*.45f,0.f,2.f));
    shader_.set("uWaveEye",glm::vec2(frame.eye.x,frame.eye.z));shader_.set("uOceanAnimation",13);oceanAnimation_->bind(13);glBindSampler(13,0);
    const auto& lake=inlandLake();shader_.set("uLake",expanded_?glm::vec4(lake.centre.x,lake.centre.y,lake.half.x,lake.half.y):glm::vec4(1e7f,1e7f,1,1));shader_.set("uLakeLevel",float(lake.level));
    shader_.set("uWaterImpact",frame.crash&&frame.crash->water()?glm::vec4(frame.crash->impact().x,frame.crash->impact().z,frame.crash->age(),frame.crash->severity()*1.2f*frame.crash->waterSize()):glm::vec4(0,0,-1,0));
    shader_.set("uWaterBlast",frame.crash&&frame.crash->water()&&frame.crash->fragmented()?glm::vec4(frame.crash->waterOrigin().x,frame.crash->waterOrigin().z,frame.crash->age()-3.2f,frame.crash->severity()*1.2f*frame.crash->waterSize()):glm::vec4(0,0,-1,0));
    shader_.set("uLampPosition",glm::vec3(frame.aircraft.matrix()*glm::vec4(frame.transport?glm::vec3(0,-1.2f,-16.f):glm::vec3(0,.1f,-2.7f),1)));shader_.set("uLampDirection",frame.aircraft.rotation*glm::normalize(glm::vec3(0,-.14f,-1)));shader_.set("uLampStrength",frame.aircraftLights?14.f*e.night:0.f);
    glActiveTexture(GL_TEXTURE9);glBindTexture(GL_TEXTURE_2D,heightField_);
    grass_->bind(1);sand_->bind(2);rock_->bind(3);asphalt_->bind(4);roads_->bind(5);paint_->bind(0);
    meadowNormal_->bind(10);
}
const Mesh& Renderer::mesh(Shape kind)const{
    switch(kind){case Shape::Sphere:return sphere_;case Shape::Cylinder:return cylinder_;case Shape::Wing:return wing_;case Shape::WingLeft:return leftWing_;case Shape::Fin:return fin_;case Shape::AirlinerBody:return *airlinerHull_;case Shape::Box:return box_;}return box_;
}
void Renderer::submit(const Mesh& mesh,const glm::mat4& model,glm::vec3 colour,float shininess,int material,float worldUV,float emission){
    shader_.set("uModel",model);shader_.set("uNormalMatrix",glm::transpose(glm::inverse(glm::mat3(model))));shader_.set("uColour",colour);shader_.set("uShininess",shininess);shader_.set("uMaterial",material);shader_.set("uWorldUV",worldUV);shader_.set("uEmission",emission);mesh.draw();++draws_;triangles_+=mesh.triangles();
}
void Renderer::draw(Shape kind,const glm::mat4& model,const glm::vec3& colour,float shininess,float emission){submit(mesh(kind),model,colour,shininess,0,0,emission);}
void Renderer::drawPainted(Shape kind,const glm::mat4& model,const glm::vec3& colour){paint_->bind(0);submit(mesh(kind),model,colour,64,1,0);}
void Renderer::drawAsphalt(Shape kind,const glm::mat4& model,const glm::vec3& colour){asphalt_->bind(0);submit(mesh(kind),model,colour,6,1,1);}
void Renderer::terrain(){
    // Raster-only bias keeps centimetre-thick runway/markings stable in distant views.
    // Pavement is clipped analytically; the terrain needs no depth offset.
    const Frustum frustum(frame_.viewProjection);
    for(const auto& chunk:chunks_)if(!frame_.culling || (frustum.visible(chunk.minimum,chunk.maximum)&&!occlusion_.hidden(chunk.minimum,chunk.maximum))){
        shader_.set("uAirportMask",chunk.airportMask);shader_.set("uDistrictMask",chunk.districtMask);
        const float distance=glm::distance((chunk.minimum+chunk.maximum)*.5f,frame_.eye);
        // Keep shores at full detail; the coarse grid preserves every outer
        // edge sample, avoiding cracks between full and distant chunks.
        const bool coarse=chunk.minimum.y>Terrain::seaLevel+1&&distance>(softwareProfile_?1800.f:low_?3500.f:12000.f);
        submit(coarse?chunk.farMesh:chunk.mesh,glm::mat4(1),glm::vec3(1),6,2,1);++visibleChunks_;
    }
    shader_.set("uAirportMask",63);shader_.set("uDistrictMask",33554431);
    glDisable(GL_POLYGON_OFFSET_FILL);
}
void Renderer::airport(){
    if(!expanded_&&frame_.culling && !Frustum(frame_.viewProjection).visible({-12,-.1f,-262},{58,7.4f,262}))return;
    const auto identity=glm::mat4(1);asphalt_->bind(0);facade_->bind(8);
    // Paint is shaded on this same pavement fragment: no coplanar geometry.
    const Frustum frustum(frame_.viewProjection);
    for(int group:{1,0,2,3,5})for(const auto& batch:airport_){if(batch.group!=group||(frame_.culling&&(!frustum.visible(batch.minimum,batch.maximum)||occlusion_.hidden(batch.minimum,batch.maximum))))continue;
        submit(batch.mesh,identity,glm::vec3(1),group==1?6:group==5?48:4,group==1?7:group==0&&expanded_?5:0,group==1?1:0,group==2?3.f*nightWeight():group==3&&frame_.runwayLights?2.f+8.f*nightWeight():0.f);
    }
}
void Renderer::water(){
    const auto centre=frame_.crash&&frame_.crash->water()?frame_.crash->impact():frame_.eye;
    shader_.set("uWaterCalm",1.f);shader_.set("uWaterBounds",glm::vec4(0,0,200000,200000));shader_.set("uWaterLevel",Terrain::seaLevel);
    submit(*ocean_,glm::translate(glm::mat4(1),{centre.x,Terrain::seaLevel,centre.z}),glm::vec3(1),90,3,1);
    if(expanded_){const auto& l=inlandLake();shader_.set("uWaterCalm",.45f);shader_.set("uWaterBounds",glm::vec4(l.centre.x,l.centre.y,l.half.x,l.half.y));shader_.set("uWaterLevel",float(l.level));
        submit(*ocean_,glm::translate(glm::mat4(1),{centre.x,l.level,centre.z}),glm::vec3(1),90,3,1);}

}
void Renderer::scenery(){
    if(!expanded_)return;
    asphalt_->bind(0);submit(infrastructure_[0],glm::mat4(1),glm::vec3(1),6,8,1);submit(infrastructure_[1],glm::mat4(1),glm::vec3(1),24,0,0);
    const Frustum frustum(frame_.viewProjection);
    for(const auto& patch:scenery_){
        const auto centre=(patch.minimum+patch.maximum)*.5f;
        const float distance=glm::length(centre-frame_.eye);
        if(distance>(patch.vegetation?11000:23000) || (frame_.culling&&(!frustum.visible(patch.minimum,patch.maximum)||occlusion_.hidden(patch.minimum,patch.maximum))))continue;
        submit(distance<(softwareProfile_?550.f:1600.f)?patch.nearMesh:patch.farMesh,glm::mat4(1),glm::vec3(1),12,patch.vegetation?0:5,0);
    }
    parkedFleet();
    shader_.use();paint_->bind(0);
}
void Renderer::parkedFleet(){
    if(!expanded_)return;
    const Frustum frustum(frame_.viewProjection);
    for(int a=0;a<6;++a)for(int f=0;f<6;++f){if(a==frame_.departureAirport&&f==frame_.fleetIndex)continue;const auto t=fleetPose(f,a);const auto p=t.position;
        if(glm::length(p-frame_.eye)>(low_?2500.f:6500.f)||(frame_.culling&&!frustum.visible(p-glm::vec3(65,5,65),p+glm::vec3(65,60,65))))continue;
        const glm::vec3 half=(f==4?glm::vec3(10,5,7):(aircraftFleet()[f].stairs?glm::vec3(25,14,25):glm::vec3(6,3,6))*t.scale);
        if(frame_.culling&&occlusion_.hidden(p-half,p+half))continue;
        if(parkedLOD_[f]&&glm::distance(p,frame_.eye)>(softwareProfile_?125.f:low_?250.f:600.f)){
            shader_.use();glDisable(GL_CULL_FACE);submit(*parkedLOD_[f],t.matrix()*fleetModelTransform(f),glm::vec3(1),24,0,0);glEnable(GL_CULL_FACE);
            continue;
        }
        if(f==0||f==1){auto& model=f?(glm::length(t.position-frame_.eye)>(softwareProfile_?150.f:350.f)?parked757LOD_:parked757_):parkedBoeing_;if(model&&model->asset()){const auto stats=model->drawStatic(frame_,t.matrix()*fleetModelTransform(f));draws_+=stats.draws;triangles_+=stats.triangles;shader_.use();}}
        else if(f==2){const auto stats=parkedWidebody_->drawStatic(frame_,t.matrix()*fleetModelTransform(2));draws_+=stats.draws;triangles_+=stats.triangles;shader_.use();}
        else {auto& model=f==3?(glm::length(t.position-frame_.eye)>(softwareProfile_?150.f:350.f)?fleetTrainerLOD_:fleetTrainer_):f==4?parkedFighter_:parkedBeluga_;const auto stats=model->drawStatic(frame_,t.matrix()*fleetModelTransform(f));draws_+=stats.draws;triangles_+=stats.triangles;shader_.use();}
        if(aircraftFleet()[f].stairs)parkedBoarding(t,f);
    }
    for(int a=0;a<6;++a){const auto style=airportStyle(a);for(int i=0;i<style.gates;++i){const auto t=terminalStandPose(a,i);const auto stand=t.position-glm::vec3(0,3.034f,0);
        if(glm::length(stand-frame_.eye)>(low_?2000:5500)||(frame_.culling&&!frustum.visible(stand-glm::vec3(25,2,25),stand+glm::vec3(25,16,25))))continue;
        if(frame_.culling&&occlusion_.hidden(stand-glm::vec3(24,0,24),stand+glm::vec3(24,15,24)))continue;
        const int f=terminalFleetIndex(a,i);
        if(parkedLOD_[f]&&glm::distance(t.position,frame_.eye)>(softwareProfile_?125.f:low_?250.f:600.f)){
            shader_.use();glDisable(GL_CULL_FACE);submit(*parkedLOD_[f],t.matrix()*fleetModelTransform(f),glm::vec3(1),24,0,0);glEnable(GL_CULL_FACE);continue;
        }
        auto& model=f?(glm::length(t.position-frame_.eye)>(softwareProfile_?150.f:350.f)?parked757LOD_:parked757_):parkedBoeing_;const auto root=t.matrix()*fleetModelTransform(f);const auto stats=model->drawStatic(frame_,root);draws_+=stats.draws;triangles_+=stats.triangles;shader_.use();
    }}
}
void Renderer::parkedFleetDepth(Shader& depth,const RenderFrame& frame,const Frustum& frustum){
    if(!expanded_)return;
    const auto stats=[&](const ModelDrawStats& s){casterDraws_+=s.draws;casterTriangles_+=s.triangles;};
    for(int a=0;a<6;++a)for(int f=0;f<6;++f){if(a==frame.departureAirport&&f==frame.fleetIndex)continue;const auto t=fleetPose(f,a);const auto p=t.position;const auto half=(f==4?glm::vec3(10,5,7):(aircraftFleet()[f].stairs?glm::vec3(25,14,25):glm::vec3(6,3,6))*t.scale);if(!frustum.visible(p-half,p+half))continue;
        if(parkedLOD_[f]&&glm::distance(p,frame.eye)>(softwareProfile_?125.f:low_?250.f:600.f)){
            depth.set("uModel",t.matrix()*fleetModelTransform(f));glDisable(GL_CULL_FACE);parkedLOD_[f]->draw();glEnable(GL_CULL_FACE);++casterDraws_;casterTriangles_+=parkedLOD_[f]->triangles();continue;
        }
        if(f<2){auto& model=f?(glm::length(t.position-frame_.eye)>(softwareProfile_?150.f:350.f)?parked757LOD_:parked757_):parkedBoeing_;stats(model->drawStaticDepth(depth,t.matrix()*fleetModelTransform(f)));}
        else if(f==2)stats(parkedWidebody_->drawStaticDepth(depth,t.matrix()*fleetModelTransform(2)));
        else {auto& model=f==3?(glm::length(t.position-frame_.eye)>(softwareProfile_?150.f:350.f)?fleetTrainerLOD_:fleetTrainer_):f==4?parkedFighter_:parkedBeluga_;stats(model->drawStaticDepth(depth,t.matrix()*fleetModelTransform(f)));}
        if(aircraftFleet()[f].stairs)parkedBoarding(t,f,&depth);
    }
    for(int a=0;a<6;++a){const auto style=airportStyle(a);for(int i=0;i<style.gates;++i){const auto t=terminalStandPose(a,i);const auto p=t.position-glm::vec3(0,3.034f,0);if(!frustum.visible(p-glm::vec3(24,0,24),p+glm::vec3(24,15,24)))continue;
        const int f=terminalFleetIndex(a,i);auto& model=f?(glm::length(t.position-frame_.eye)>(softwareProfile_?150.f:350.f)?parked757LOD_:parked757_):parkedBoeing_;stats(model->drawStaticDepth(depth,t.matrix()*fleetModelTransform(f)));
    }}
}
glm::mat4 Renderer::pilotPlacement(const RenderFrame& frame)const{
    const float yaw=std::atan2(-frame.pilotDirection.x,-frame.pilotDirection.z)+glm::pi<float>();
    return pose(frame.pilotFeet,glm::vec3(pilotScale_),{0,yaw,0})*glm::translate(glm::mat4(1),pilotOrigin_);
}
void Renderer::updatePilotPose(const RenderFrame& frame){
    if(!pilotModel_->asset())return;
    const HumanMotion motion{frame.pilotStride,frame.pilotMovement,frame.pilotClimbing,frame.pilotSupport,frame.pilotDuck};
    if(pilotPosed_&&motion.phase==pilotMotion_.phase&&motion.amount==pilotMotion_.amount&&motion.climbing==pilotMotion_.climbing&&motion.support==pilotMotion_.support&&motion.duck==pilotMotion_.duck)return;
    pilotPose_=pilotRig_.pose(motion);pilotMotion_=motion;pilotPosed_=true;
}
void Renderer::prepareStairs(float height){if(std::abs(height-stairMeshHeight_)<.01f)return;stairMeshHeight_=height;stairTruckMesh_=std::make_unique<Mesh>(mergeParts(stairParts(false,height)));stairFlightMesh_=std::make_unique<Mesh>(mergeParts(stairParts(true,height)));}
void Renderer::parkedBoarding(const Transform& aircraft,int aircraftIndex,Shader* depth){
    if(glm::length(aircraft.position-frame_.eye)>(softwareProfile_||low_?220.f:650.f))return;
    const auto stairs=fleetBoardingStairs(aircraftIndex,aircraft,*surfaceWorld_);
    if(!stairs.valid)return;
    int variant=0;for(int i=1;i<4;++i)if(std::abs(stairs.height-parkedStairHeights_[i])<std::abs(stairs.height-parkedStairHeights_[variant]))variant=i;
    // The three immutable heights share a truck mesh; no per-frame mesh uploads.
    for(const auto* mesh:{parkedStairTrucks_[variant].get(),parkedStairFlights_[variant].get()}){
        if(depth){depth->set("uModel",stairs.root);mesh->draw();++casterDraws_;casterTriangles_+=mesh->triangles();}
        else submit(*mesh,stairs.root,glm::vec3(1),24,0,0);
    }
}
void Renderer::boardingVehicle(){
    if(!frame_.stairsVisible)return;
    submit(*stairTruckMesh_,frame_.stairsRoot,glm::vec3(1),32,0,0);
    submit(*stairFlightMesh_,frame_.stairsRoot,glm::vec3(1),24,0,0);
    // A recessed vestibule behind the open L1 aperture, with a continuous floor.
    const auto cabin=frame_.stairsRoot;const float sill=frame_.stairsHeight;constexpr float z=BoardingStairs::doorZ;
    draw(Shape::Box,cabin*pose({-.94f,sill+.80f,z},{.025f,.80f,.49f}),{.025f,.031f,.037f},8);
    draw(Shape::Box,cabin*pose({-1.39f,sill-.025f,z},{.45f,.025f,.49f}),{.16f,.18f,.19f},12);
    for(float side:{-1.f,1.f})draw(Shape::Box,cabin*pose({-1.36f,sill+.80f,z+side*.505f},{.47f,.80f,.016f}),{.27f,.30f,.32f},12);
}
void Renderer::prepareWreck(bool transport){
    for(auto& mesh:wreckMeshes_)mesh.reset();
    Geometry geometry;
    if(!models_->asset())geometry=mergeParts(transport?fallbackParts(1,fleetIndex_):sportParts(true));
    else{const auto& asset=*models_->asset();const auto bind=modelWorldMatrices(asset);const auto conversion=fleetModelTransform(fleetIndex_);
        for(std::size_t node=0;node<asset.nodes.size();++node)for(int primitive:asset.nodes[node].primitives){if(asset.nodes[node].name.rfind("ground.",0)==0)continue;const auto& source=asset.primitives[primitive];const auto model=conversion*bind[node];const auto normal=glm::transpose(glm::inverse(glm::mat3(model)));const auto colour=source.material>=0?glm::vec3(asset.materials[source.material].baseColour):glm::vec3(.6f);const auto base=geometry.vertices.size();
            for(const auto& v:source.vertices)geometry.vertices.push_back({model*glm::vec4(v.position,1),glm::normalize(normal*v.normal),v.uv,colour*glm::vec3(v.colour)});
            for(auto i:source.indices)geometry.indices.push_back(base+i);
        }
    }
    std::array<Geometry,CrashSequence::sections> pieces;
    const std::array<glm::vec2,14> cuts={glm::vec2(2,13),{1,3},{0,-1.8f},{0,1.8f},{2,-2},{2,-8},{1,-.65f},{0,-3.4f},{0,3.4f},{0,-3.1f},{0,3.1f},{2,-9},{2,8},{2,-14}};
    for(std::size_t t=0;t+2<geometry.indices.size();t+=3){
        std::vector<std::vector<Vertex>> cells={{geometry.vertices[geometry.indices[t]],geometry.vertices[geometry.indices[t+1]],geometry.vertices[geometry.indices[t+2]]}};
        for(const auto& cut:cuts){std::vector<std::vector<Vertex>> divided;const int axis=int(cut.x);const float limit=cut.y*(transport?1.f:.25f);
            for(const auto& polygon:cells){std::vector<Vertex> low,high;float minimum=1e9f,maximum=-1e9f;
                for(const auto& v:polygon){minimum=std::min(minimum,v.position[axis]-limit);maximum=std::max(maximum,v.position[axis]-limit);}
                if(minimum>=-1e-6f||maximum<=1e-6f){divided.push_back(polygon);continue;}
                for(std::size_t i=0;i<polygon.size();++i){const auto& a=polygon[i];const auto& b=polygon[(i+1)%polygon.size()];const float da=a.position[axis]-limit,db=b.position[axis]-limit;
                    if(da<=1e-6f)low.push_back(a);
                    if(da>=-1e-6f)high.push_back(a);
                    if((da<0&&db>0)||(da>0&&db<0)){const float fraction=da/(da-db);Vertex v;v.position=glm::mix(a.position,b.position,fraction);const auto normal=glm::mix(a.normal,b.normal,fraction);v.normal=glm::length(normal)>.0001f?glm::normalize(normal):a.normal;v.uv=glm::mix(a.uv,b.uv,fraction);v.tint=glm::mix(a.tint,b.tint,fraction);low.push_back(v);high.push_back(v);}
                }
                if(low.size()>=3)divided.push_back(std::move(low));
                if(high.size()>=3)divided.push_back(std::move(high));
            }cells=std::move(divided);
        }
        for(const auto& polygon:cells){glm::vec3 centre(0);for(const auto& v:polygon)centre+=v.position;centre/=float(polygon.size());const int section=CrashSequence::section(centre,transport);auto& part=pieces[section];const auto base=part.vertices.size();
            for(auto v:polygon){v.position-=CrashSequence::centre(section,transport);part.vertices.push_back(v);}for(std::size_t i=1;i+1<polygon.size();++i)part.indices.insert(part.indices.end(),{unsigned(base),unsigned(base+i),unsigned(base+i+1)});
        }
    }
    for(int i=0;i<CrashSequence::sections;++i)if(!pieces[i].indices.empty())wreckMeshes_[i]=std::make_unique<Mesh>(pieces[i]);
}

void Renderer::wreck(){
    if(!frame_.crash||!frame_.crash->active())return;
    shader_.set("uDamage",glm::vec4(0));
    const auto& crash=*frame_.crash;
    const float charred=crash.water()?0:crash.severity()*std::min(crash.age()*.12f,.8f);
    const auto colour=glm::mix(glm::vec3(.8f),glm::vec3(.12f,.105f,.09f),charred);
    glDisable(GL_CULL_FACE); // Torn panels expose both sides.
    for(int i=0;i<CrashSequence::sections;++i){const auto& p=crash.parts()[i];const auto root=glm::translate(glm::mat4(1),p.position)*glm::mat4_cast(p.rotation)*glm::scale(glm::mat4(1),frame_.crash?frame_.crash->scale():glm::vec3(1));
        if(wreckMeshes_[i])submit(*wreckMeshes_[i],root,colour,12,0,0);
        else draw(Shape::Box,root*glm::scale(glm::mat4(1),glm::vec3(p.radius)),colour,12);
    }
    for(int i=CrashSequence::sections;i<CrashSequence::sections+CrashSequence::shards;++i){const auto& p=crash.parts()[i];
        if(!crash.fragmented())break;
        if(glm::length(p.position-frame_.eye)>500)continue;
        const auto root=glm::translate(glm::mat4(1),p.position)*glm::mat4_cast(p.rotation)*glm::scale(glm::mat4(1),frame_.crash?frame_.crash->scale():glm::vec3(1));
        submit(box_,root*glm::scale(glm::mat4(1),glm::vec3(p.radius*2,.018f,p.radius)),i%3?colour:glm::vec3(.11f),8,0,0);
    }
    glEnable(GL_CULL_FACE);
    if(crash.building())for(std::size_t i=0;i<crash.structure().size();++i){const auto& p=crash.structure()[i];const auto model=glm::translate(glm::mat4(1),p.position)*glm::mat4_cast(p.rotation)*glm::scale(glm::mat4(1),p.half);submit(box_,model,i%4?glm::vec3(.45f,.42f,.36f):glm::vec3(.075f,.17f,.21f),i%4?6:90,0,0);}

}
void Renderer::prewarm(int width,int height,RenderFrame frame,const Aircraft& aircraft,bool imported,const glm::mat4& placement,ShadowQuality quality){
    // Drivers may defer executable compilation until first draw. Exercise the
    // character, aircraft, shadow and interior paths before the window is shown,
    // so walking/boarding does not pay that cost during interaction.
    frame.aircraft=aircraft.renderedPose();frame.pilotVisible=true;
    frame.pilotFeet=frame.aircraft.position+glm::vec3(-8,frame.transport?-3.f:-1.1f,0);
    frame.pilotDirection={0,0,-1};frame.pilotStride=0;
    frame.weather.rain=std::max(frame.weather.rain,.1f);
    frame.eye=frame.aircraft.position+glm::vec3(-20,6,30);frame.view=glm::lookAt(frame.eye,frame.aircraft.position,glm::vec3(0,1,0));
    frame.viewProjection=glm::perspective(glm::radians(65.f),1.f,.15f,180000.f)*frame.view;
    shadowPass(frame,quality,1,false,aircraft,imported,placement,true,-1);
    begin(64,64,frame);terrain();water();airport();scenery();forests();grassDetails();pilot();people();boardingVehicle();
    if(imported)importedAircraft(aircraft,placement,true,-1,-1,false);
    else if(frame.transport||fleetIndex_==4)transportFallback(false);
    else for(const auto& part:aircraft.visualParts())if(part.visibility&1)drawPainted(part.shape,aircraft.scene().node(part.node).world,part.colour);
    const SmokePool warmSmoke(16);transparency(warmSmoke,1);
    // Exercise instanced foliage even when the departure point is entirely
    // paved. Its driver variant should not compile at the first runway verge.
    auto meadow=frame;const float meadowZ=expanded_?900.f:150.f;const auto ground=surfaceWorld_->sample(34,meadowZ);
    meadow.eye={34,static_cast<float>(ground.height)+1.6f,meadowZ};meadow.view=glm::lookAt(meadow.eye,meadow.eye+glm::vec3(0,-.1f,1),glm::vec3(0,1,0));
    meadow.viewProjection=glm::perspective(glm::radians(65.f),1.f,.15f,180000.f)*meadow.view;
    begin(64,64,meadow);terrain();grassDetails();
    // Prime every cockpit material at the actual viewport/aspect. A square
    // thumbnail can cull side instruments and leave their driver variants cold.
    const glm::vec3 eye=fleetCockpitEye(fleetIndex_);
    const auto direction=glm::angleAxis(glm::radians(-10.f),glm::vec3(1,0,0))*glm::vec3(0,0,-1);
    // Prime the newly visible world through the windscreen as well. Priming
    // only the instrument mesh leaves terrain/scenery driver variants cold
    // when the camera first moves out of the hangar's occluded exterior view.
    frame.eye=frame.aircraft.position+frame.aircraft.rotation*eye;
    frame.view=glm::lookAt(frame.eye,frame.eye+frame.aircraft.rotation*direction,frame.aircraft.rotation*glm::vec3(0,1,0));
    frame.viewProjection=glm::perspective(glm::radians(65.f),static_cast<float>(width)/height,1.f,180000.f)*frame.view;
    frame.pilotVisible=false;
    begin(width,height,frame);terrain();water();airport();scenery();forests();grassDetails();people();transparency(warmSmoke,1);
    const auto projection=glm::perspective(glm::radians(65.f),static_cast<float>(width)/height,.035f,100.f)*glm::lookAt(eye,eye+direction,glm::vec3(0,1,0));
    if(*aircraftFleet()[fleetIndex_].cockpit)transportCockpit(projection,eye,true,&aircraft);else trainerCockpit(projection,eye,aircraft);
    finish();glFinish(); // One startup barrier; the interactive loop stays asynchronous.
    begin(width,height,frame);finish();glFinish();
    log::info("Character, exterior, effects and cockpit render pipelines primed before interaction");
}
void Renderer::pilot(){
    if(!frame_.pilotVisible)return;
    if(pilotModel_->asset()){
        updatePilotPose(frame_);const auto stats=pilotModel_->drawPose(frame_,pilotPlacement(frame_),pilotPose_);draws_+=stats.draws;triangles_+=stats.triangles;shader_.use();return;
    }
    for(const auto& part:pilotParts(frame_))submit(mesh(part.shape),part.model,part.colour,18,0,0);
}
glm::vec3 Renderer::forestLocation(glm::vec2 near)const{return forestRenderer_->location(near);}
void Renderer::forests(){forestRenderer_->draw(frame_,draws_,triangles_,&occlusion_);shader_.use();}
void Renderer::grassDetails(){
    const auto stats=grassRenderer_->draw(frame_);draws_+=stats.draws;triangles_+=stats.triangles;grassVisible_=stats.instances;shader_.use();
}
int Renderer::personPose(const AirportPerson& p)const{
    float phase=std::fmod(p.phase,glm::two_pi<float>());if(phase<0)phase+=glm::two_pi<float>();
    return (p.child?20:0)+(p.walking?1+static_cast<int>(phase/glm::two_pi<float>()*16)%16:0);
}
glm::mat4 Renderer::personPlacement(const AirportPerson& p)const{
    const int gender=p.female?1:0;const float yaw=std::atan2(-p.direction.x,-p.direction.z)+glm::pi<float>();
    return pose(p.feet,glm::vec3(p.height*peopleScale_[gender]),{0,yaw,0})*glm::translate(glm::mat4(1),peopleOrigin_[gender]);
}
void Renderer::preparePeople(const RenderFrame& frame){
    population_->sample(frame.seconds,frame.eye,people_);
    const Frustum frustum(frame.viewProjection);
    people_.erase(std::remove_if(people_.begin(),people_.end(),[&](const auto& p){
        if(glm::length(p.feet-frame.eye)>(low_?135.f:260.f))return true;
        if(frame.culling&&!frustum.visible(p.feet-glm::vec3(.6f,0,.6f),p.feet+glm::vec3(.6f,p.height+.1f,.6f)))return true;
        const auto local=glm::vec3(glm::inverse(frame.aircraft.matrix())*glm::vec4(p.feet,1));
        return frame.aircraftVisible&&std::abs(local.x)<(frame.transport?21.f:6.f)&&std::abs(local.z)<(frame.transport?23.f:6.f);
    }),people_.end());
    const std::size_t budget=softwareProfile_?12:low_?20:56;if(people_.size()>budget)people_.resize(budget);
}
void Renderer::people(){
    preparePeople(frame_);
    for(const auto& p:people_){auto& model=peopleModels_[p.female?1:0];if(!model->asset())continue;
        const auto stats=model->drawCachedPose(frame_,personPlacement(p),personPose(p),p.shirt,p.trousers);draws_+=stats.draws;triangles_+=stats.triangles;
        shader_.use();const float yaw=std::atan2(-p.direction.x,-p.direction.z);
        const auto root=pose(p.feet,glm::vec3(p.height/1.8f),{0,yaw,0});
        if(p.baggage)submit(*suitcaseMesh_,root,glm::vec3(1),20,0,0);
        if(p.role==AirportRole::GroundCrew)submit(*staffVestMesh_,root,glm::vec3(1),18,0,0);
        if(p.role==AirportRole::AirportStaff)submit(box_,root*pose({.10f,1.33f,-.15f},{.023f,.034f,.003f}),{.02f,.20f,.34f},8,0,0);
    }
    shader_.use();
}
void Renderer::configureFleet(int index){
    fleetIndex_=index;const auto& type=aircraftFleet().at(index);
    if(cockpitFleet_!=index&&*type.cockpit){cockpit_->load(resourceRoot_/type.cockpit);cockpit_->trimCache();cockpitFleet_=index;}
}
void Renderer::transportCockpit(const glm::mat4& projection,glm::vec3 eye,bool primeAll,const Aircraft* aircraft){
    // The entire cockpit stays in body coordinates. Its view/projection never
    // subtracts kilometre-sized world positions or shares distant-world depth.
    glDepthMask(GL_TRUE);glClear(GL_DEPTH_BUFFER_BIT);glEnable(GL_DEPTH_TEST);glDisable(GL_BLEND);
    auto local=frame_;local.cockpitInstruments=true;local.localLights={};local.windowSeat=false;local.hasProjection=false;local.viewProjection=projection;local.eye=eye;local.aircraft={};local.shadow={};
    if(primeAll)local.culling=false;
    // Recover local view for transparent-node sorting as well as rasterisation.
    local.view=glm::inverse(glm::perspective(glm::radians(65.f),static_cast<float>(windowWidth_)/windowHeight_,.035f,100.f))*projection;
    local.environment.hazeDensity=0;
    local.environment.ambient=glm::max(local.environment.ambient,glm::vec3(.18f,.14f,.10f)*frame_.environment.night);
    if(frame_.environment.night>.001f){local.localLights.count=1;local.localLights.positions[0]={eye+glm::vec3(0,.4f,.25f),5};local.localLights.colours[0]={glm::vec3(.8f,.57f,.34f)*frame_.environment.night,1};}
    local.environment.sunDirection=glm::conjugate(frame_.aircraft.rotation)*frame_.environment.sunDirection;
    if((fleetIndex_==3||fleetIndex_==4)&&cockpit_->asset()&&aircraft){
        // Native cockpits share the exterior mesh, including its moving parts.
        const auto a=aircraft->visualState();const AircraftRigState state{a.propeller,a.aileron,a.elevator,a.rudder,a.gear,a.flaps,a.steering,a.wheel,aircraft->transport,false};
        auto deltas=aircraftRigDeltas(*cockpit_->asset(),state);for(const auto& binding:cockpitRigDeltas(*cockpit_->asset(),local.cockpit,true))deltas[binding.first]=binding.second;
        const auto stats=cockpit_->drawPose(local,glm::mat4(1),modelWorldMatrices(*cockpit_->asset(),0,-1,deltas));draws_+=stats.draws;triangles_+=stats.triangles;
    }else if(fleetIndex_!=0&&cockpit_->asset()){
        const auto stats=cockpit_->drawPose(local,glm::mat4(1),modelWorldMatrices(*cockpit_->asset(),0,-1,cockpitRigDeltas(*cockpit_->asset(),local.cockpit,true)));draws_+=stats.draws;triangles_+=stats.triangles;
    }else if(fleetIndex_!=0){
        shader_.use();local.shadow.uniforms(shader_);local.localLights.uniforms(shader_);shader_.set("uViewProjection",projection);shader_.set("uRasterOrigin",glm::vec3(0));shader_.set("uEye",eye);setFogUniforms(shader_,local.environment);
        shader_.set("uInstrument",0);shader_.set("uFlightData",frame_.flightData);shader_.set("uNavigationData",frame_.navigationData);
        submit(*fleetCabins_[fleetIndex_],glm::mat4(1),glm::vec3(1),16,0,0);
        for(int i=0;i<(fleetIndex_<3?6:2);++i){shader_.set("uInstrument",i%3+1);submit(box_,pose(fleetIndex_<3?glm::vec3(-1.25f+i*.50f,fleetIndex_==2?1.80f:.80f,-18.49f):glm::vec3(-.33f+i*.66f,.30f,-1.56f),{.21f,fleetIndex_<3?.24f:.18f,.012f}),glm::vec3(1),2,0,0);}
        shader_.set("uInstrument",0);
    }else if(cockpit_->asset()){
        const auto stats=cockpit_->drawPose(local,glm::mat4(1),modelWorldMatrices(*cockpit_->asset(),0,-1,cockpitRigDeltas(*cockpit_->asset(),local.cockpit,true)));draws_+=stats.draws;triangles_+=stats.triangles;
    }else{
        const auto before=frame_;frame_=local;
        shader_.use();shader_.set("uViewProjection",projection);shader_.set("uRasterOrigin",glm::vec3(0));shader_.set("uEye",eye);transportFallback(true);frame_=before;
    }
    glDepthMask(GL_TRUE);glEnable(GL_CULL_FACE);
}
void Renderer::trainerCockpit(const glm::mat4& projection,glm::vec3 eye,const Aircraft& aircraft){
    glDepthMask(GL_TRUE);glClear(GL_DEPTH_BUFFER_BIT);glEnable(GL_DEPTH_TEST);glDisable(GL_BLEND);
    shader_.use();ShadowSample{}.uniforms(shader_);LocalLightSample{}.uniforms(shader_);shader_.set("uViewProjection",projection);shader_.set("uRasterOrigin",glm::vec3(0));shader_.set("uEye",eye);
    auto environment=frame_.environment;environment.hazeDensity=0;setFogUniforms(shader_,environment);
    shader_.set("uSunDirection",glm::conjugate(frame_.aircraft.rotation)*environment.sunDirection);
    shader_.set("uLampStrength",0.f);paint_->bind(0);
    // Accumulate node-local matrices up to (but excluding) the world-space root.
    const auto& scene=aircraft.scene();
    for(const auto& part:aircraft.visualParts())if(part.visibility&2){
        glm::mat4 local(1);
        for(auto id=part.node;id!=aircraft.root()&&id!=noNode;id=scene.node(id).parent)local=scene.node(id).local.matrix()*local;
        drawPainted(part.shape,local,part.colour);
    }
}
void Renderer::transportFallback(bool cockpit){
    const auto root=frame_.aircraft.matrix();
    if(cockpit){
        draw(Shape::Box,root*pose({0,.55f,-18.1f},{1.5f,.35f,.2f}),{.07f,.08f,.09f});
        return;
    }
    shader_.set("uDoorOpen",frame_.stairsVisible?1:0);shader_.set("uCabinCut",frame_.windowSeat?glm::vec4(frame_.eye,1.9f):glm::vec4(0));
    submit(*fleetBodies_[fleetIndex_],root,glm::vec3(1),32,0,0);shader_.set("uCabinCut",glm::vec4(0));shader_.set("uDoorOpen",0);
    if(fleetIndex_==4){const auto prop=root*pose({0,0,-3.26f},{.06f,1.0f,.035f},{0,0,frame_.engineOn?float(frame_.seconds*75):0.f});submit(box_,prop,{.08f,.085f,.09f},24,0,0);}
    if(frame_.gearFraction>.03f)submit(*fleetGears_[fleetIndex_],root*glm::scale(glm::mat4(1),{1,frame_.gearFraction,1}),glm::vec3(1),24,0,0);
}
void Renderer::importedAircraft(const Aircraft& aircraft,const glm::mat4& placement,bool animate,int clip,int selected,bool showAxes){
    models_->setGroundEquipment(frame_.groundEquipment);
    const auto stats=models_->draw(frame_,aircraft,placement,animate,clip,selected,true);draws_+=stats.draws;triangles_+=stats.triangles;shader_.use();paint_->bind(0);if(showAxes)axes(stats.selectedFrame,.6f);
}
void Renderer::aircraftLamps(bool imported,const glm::mat4& placement) {
    if(!frame_.aircraftLights)return;
    const auto root=frame_.aircraft.matrix()*(imported&&fleetIndex_==3?placement:glm::mat4(1));
    const Frustum frustum(frame_.viewProjection);
    auto lens=[&](glm::vec3 local,glm::vec3 half,glm::vec3 colour,float emission) {
        const auto world=glm::vec3(root*glm::vec4(local,1));
        if(frame_.culling && !frustum.visible(world-glm::vec3(.15f),world+glm::vec3(.15f)))return;
        submit(box_,root*pose(local,half),colour,48,0,0,emission);
    };
    // Positions were measured on the bundled wing-tip and fixed-fin surfaces.
    float span=frame_.transport?17.65f:imported?4.402f:4.355f,y=frame_.transport?1.06f:imported?.523f:-.025f,z=frame_.transport?3.62f:imported?.35f:.22f;
    if(fleetIndex_==1){span=18.52f;y=3.62f;z=4.18f;}else if(fleetIndex_==2){span=17.48f;y=-.12f;z=8.8f;}else if(fleetIndex_==4){span=4.7f;y=-.14f;z=0;}
    lens({-span,y,z},{.006f,.012f,.055f},{.8f,.012f,.006f},2);
    lens({span,y,z},{.006f,.012f,.055f},{.008f,.65f,.035f},2);
    lens(frame_.transport?glm::vec3(0,2.1f,19.5f):imported?glm::vec3(-.005f,1.025f,4.326f):glm::vec3(0,1.57f,2.914f),
         {.009f,.015f,.006f},{.8f,.85f,.9f},1.5f);
    const float phase=static_cast<float>(std::fmod(frame_.seconds,1.4));
    if(phase<.15f)
        lens(frame_.transport?glm::vec3(0,2.57f,0):imported?glm::vec3(-.005f,1.054f,4.216f):glm::vec3(0,1.795f,2.34f),
             {.012f,.007f,.025f},{.8f,.008f,.004f},3);
    if(frame_.strobes && (phase<.055f || (phase>.13f && phase<.185f))){
        lens({-span,y,z+.075f},{.006f,.010f,.018f},{.85f,.88f,.9f},4);
        lens({span,y,z+.075f},{.006f,.010f,.018f},{.85f,.88f,.9f},4);
    }
}
void Renderer::checkpointGates(const CheckpointCourse& course) {
    const Frustum frustum(frame_.viewProjection);
    for(std::size_t i=0;i<course.gates().size();++i){
        const auto& gate=course.gates()[i];
        const auto extent=glm::abs(glm::vec3(gate.right))*static_cast<float>(gate.width*.5)+
                          glm::abs(glm::vec3(gate.up))*static_cast<float>(gate.height*.5)+glm::vec3(.6f);
        const auto centre=glm::vec3(gate.centre);
        if(frame_.culling&&!frustum.visible(centre-extent,centre+extent))continue;
        const bool active=i==course.next();
        const auto colour=i<course.next()?glm::vec3(.035f,.3f,.12f):
                          active?glm::vec3(.08f,.7f,.62f):glm::vec3(.16f,.2f,.23f);
        const auto root=gate.matrix();
        const float w=static_cast<float>(gate.width*.5),h=static_cast<float>(gate.height*.5);
        for(float side:{-1.f,1.f}){
            draw(Shape::Box,root*pose({side*w,0,0},{.28f,h,.28f}),colour,4,active?1.5f:.1f);
            draw(Shape::Box,root*pose({0,side*h,0},{w,.28f,.28f}),colour,4,active?1.5f:.1f);
        }
    }
}
void Renderer::transparency(const SmokePool& pool,float alpha) {
    pool.sprites(alpha,smokeSprites_);
    if(frame_.crash)frame_.crash->sprites(smokeSprites_,!low_&&!softwareProfile_);
    if(frame_.fleetIndex==4&&frame_.engineOn&&!frame_.crash){SmokeEmitter exhaust;exhaust.pose=frame_.aircraft;exhaust.fighter=true;exhaust.engineOn=true;exhaust.throttle=frame_.throttle;exhaust.customExhaust=true;exhaust.exhaust=fleetExhausts(4);appendFighterExhaust(exhaust,float(frame_.seconds),smokeSprites_,!low_&&!softwareProfile_);}
    const auto lightStart=smokeSprites_.size();appendNightLights(lightBeacons_,frame_.eye,frame_.environment.night,smokeSprites_);
    if(!frame_.runwayLights)smokeSprites_.erase(std::remove_if(smokeSprites_.begin()+lightStart,smokeSprites_.end(),[](const auto& p){return p.kind==10&&p.emissive>6;}),smokeSprites_.end());
    const auto weatherStart=smokeSprites_.size();
    appendRain(frame_.weather,frame_.weatherSeconds,frame_.eye,frame_.actualWind,frame_.weatherDrift,low_?20:36,smokeSprites_,
               {frame_.cameraVelocity,surfaceWorld_.get(),frame_.aircraftVisible?&frame_.aircraft:nullptr,frame_.transport,true});
    rainVisible_=static_cast<int>(smokeSprites_.size()-weatherStart);
    if(frame_.culling){
        const Frustum frustum(frame_.viewProjection);
        smokeSprites_.erase(std::remove_if(smokeSprites_.begin(),smokeSprites_.end(),[&](const auto& p){
            const auto extent=glm::vec3(p.radius)+glm::abs(p.streak)*.5f;
            return !frustum.visible(p.position-extent,p.position+extent);
        }),smokeSprites_.end());
        rainVisible_=static_cast<int>(std::count_if(smokeSprites_.begin(),smokeSprites_.end(),[](const auto& p){return p.kind==1;}));
    }
    if(frame_.normals){smokeSprites_.clear();rainVisible_=0;}
    auto depth=[&](const SmokeSprite& p){return -(frame_.view*glm::vec4(p.position,1)).z;};
    std::sort(smokeSprites_.begin(),smokeSprites_.end(),
              [&](const auto& a,const auto& b){return depth(a)>depth(b);});
    if(smokeSprites_.empty() && !models_->transparentCount())return;
    if(!smokeSprites_.empty()){
        resolve(GL_DEPTH_BUFFER_BIT);
        glBindFramebuffer(GL_READ_FRAMEBUFFER,target_);
        // Separate storage avoids sampling the depth attachment being rendered to.
        glActiveTexture(GL_TEXTURE7);
        glBindSampler(7,0);
        glBindTexture(GL_TEXTURE_2D,opaqueDepth_);
        glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,0,0,sceneWidth_,sceneHeight_);
        glBindFramebuffer(GL_FRAMEBUFFER,sceneTarget());
        smoke_.upload(frame_,smokeSprites_,opaqueDepth_);
    }
    glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendEquation(GL_FUNC_ADD);
    glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    const auto splash=waterEffects_->draw(frame_);triangles_+=splash.triangles;draws_+=splash.draws;
    std::size_t particle=0,model=0;
    while(particle<smokeSprites_.size() || model<models_->transparentCount()){
        if(model<models_->transparentCount() &&
           (particle==smokeSprites_.size() || models_->transparentDepth(model)>=depth(smokeSprites_[particle]))){
            triangles_+=models_->drawTransparent(model++);
            ++draws_;
        } else {
            const auto first=particle++;
            while(particle<smokeSprites_.size() &&
                  (model==models_->transparentCount() || depth(smokeSprites_[particle])>models_->transparentDepth(model)))++particle;
            smoke_.draw(first,particle-first);
            ++draws_;
            triangles_+=static_cast<int>((particle-first)*2);
        }
    }
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);
    glFrontFace(GL_CCW);
    glActiveTexture(GL_TEXTURE0);
    shader_.use();
}
void Renderer::finish(){
    glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
    resolve(GL_COLOR_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    // Tone map once per scene pixel. The edge filter then samples cheap LDR
    // colours, avoiding repeated filmic/gamma evaluation for every neighbour.
    glBindFramebuffer(GL_FRAMEBUFFER,displayTarget_);glViewport(0,0,sceneWidth_,sceneHeight_);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D,colourTarget_);
    tonemap_.use();tonemap_.set("uScene",0);tonemap_.set("uExposure",frame_.environment.exposure);
    glBindVertexArray(skyVao_);glDrawArrays(GL_TRIANGLES,0,3);++draws_;++triangles_;
    // Filter at the actual scene resolution before upscaling. Running FXAA at
    // window resolution multiplies CPU-renderer work by four at half scale.
    // The HDR source has already been consumed, so its target can be reused.
    const bool upscale=sceneWidth_!=windowWidth_||sceneHeight_!=windowHeight_;
    glBindFramebuffer(GL_FRAMEBUFFER,upscale?target_:0);
    glViewport(0,0,upscale?sceneWidth_:windowWidth_,upscale?sceneHeight_:windowHeight_);
    glBindTexture(GL_TEXTURE_2D,displayColour_);
    present_.use();
    present_.set("uScene",0);
    present_.set("uFXAA",fxaa_?1:0);present_.set("uWindowSeat",frame_.windowSeat?1:0);
    glBindVertexArray(skyVao_);
    glDrawArrays(GL_TRIANGLES,0,3);
    ++draws_;++triangles_;
    if(upscale){
        glBindFramebuffer(GL_READ_FRAMEBUFFER,target_);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,0);
        glBlitFramebuffer(0,0,sceneWidth_,sceneHeight_,0,0,windowWidth_,windowHeight_,GL_COLOR_BUFFER_BIT,GL_LINEAR);
        glBindFramebuffer(GL_FRAMEBUFFER,0);
        glViewport(0,0,windowWidth_,windowHeight_);
    }
    glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);
    glBindVertexArray(0);glUseProgram(0);
}
void Renderer::axes(const glm::mat4& frame,float length){
    shader_.set("uUnlit",1.f);glDisable(GL_DEPTH_TEST);glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);const float radius=length*.012f;
    draw(Shape::Box,frame*pose({length*.5f,0,0},{length*.5f,radius,radius}),{1,.025f,.025f});draw(Shape::Box,frame*pose({0,length*.5f,0},{radius,length*.5f,radius}),{.025f,1,.04f});draw(Shape::Box,frame*pose({0,0,length*.5f},{radius,radius,length*.5f}),{.04f,.18f,1});
    shader_.set("uUnlit",0.f);glEnable(GL_DEPTH_TEST);glPolygonMode(GL_FRONT_AND_BACK,frame_.wireframe?GL_LINE:GL_FILL);
}
void Renderer::screenshot(const std::filesystem::path& path,int w,int h){
    if(w<=0||h<=0)throw std::runtime_error("Cannot capture an empty framebuffer");
    if(!path.parent_path().empty())std::filesystem::create_directories(path.parent_path());
    std::vector<unsigned char> pixels(static_cast<std::size_t>(w)*h*3);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadBuffer(GL_BACK);glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());glPixelStorei(GL_PACK_ALIGNMENT,4);stbi_flip_vertically_on_write(1);
    if(!stbi_write_png(path.string().c_str(),w,h,3,pixels.data(),w*3))throw std::runtime_error("Cannot save screenshot: "+path.string());
    log::info("Screenshot: "+std::filesystem::absolute(path).string());
}
glm::mat4 pose(const glm::vec3& p,const glm::vec3& s,const glm::vec3& r){auto m=glm::translate(glm::mat4(1),p);m=glm::rotate(m,r.y,{0,1,0});m=glm::rotate(m,r.x,{1,0,0});m=glm::rotate(m,r.z,{0,0,1});return glm::scale(m,s);}
}

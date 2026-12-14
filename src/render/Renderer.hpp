#pragma once
#include "render/Shader.hpp"
#include "render/LocalLights.hpp"
#include "render/Frustum.hpp"
#include "world/Lighting.hpp"
#include "render/GpuTimer.hpp"
#include "render/Occlusion.hpp"
#include "render/ModelRenderer.hpp"
#include "assets/HumanRig.hpp"
#include "assets/CockpitRig.hpp"
#include "render/Quality.hpp"
#include "render/SunShadow.hpp"
#include "render/SmokeRenderer.hpp"
#include "effects/Crash.hpp"
#include "world/Weather.hpp"
#include "game/Fleet.hpp"
#include "game/Checkpoints.hpp"
#include "game/AirportPopulation.hpp"
#include <vector>
#include "render/Mesh.hpp"
#include "render/Shape.hpp"
#include "render/Texture.hpp"
#include "world/TimeOfDay.hpp"
#include "world/Terrain.hpp"
#include "scene/Transform.hpp"
#include <filesystem>
namespace av {
struct RenderFrame {
    glm::mat4 viewProjection{1},view{1};glm::vec3 eye{0};EnvironmentState environment;
    glm::mat4 projection{1};glm::dvec3 preciseEye{0};bool hasProjection=false;
    WeatherSettings weather;
    glm::vec3 actualWind{0},weatherDrift{0};
    glm::vec3 cameraVelocity{0};
    double weatherSeconds=0;
    bool culling=true,runwayLights=true,strobes=true,transport=false;float gearFraction=1,throttle=0;
    bool pilotVisible=false;glm::vec3 pilotFeet{0},pilotDirection{0,0,-1};float pilotStride=0,pilotMovement=0;
    bool pilotClimbing=false;glm::vec2 pilotSupport{0};float pilotDuck=0;
    bool groundEquipment=false,cockpitInstruments=false;
    bool aircraftVisible=true,windowSeat=false,engineOn=false;int fleetIndex=0,departureAirport=0;
    bool stairsVisible=false;glm::mat4 stairsRoot{1};float stairsHeight=3;
    const CrashSequence* crash=nullptr;
    ShadowSample shadow;LocalLightSample localLights;
    Transform aircraft;
    glm::vec4 flightData{0},navigationData{0};
    CockpitRigState cockpit;
    double seconds=0;
    bool wireframe=false,textures=true,lighting=true,normals=false,aircraftLights=true;
};
class Aircraft;
class GrassRenderer;class ForestRenderer;
class WaterEffects;
class Renderer {
public:
    Renderer(const std::filesystem::path& resources,const Terrain& terrain,const Quality& quality);
    ~Renderer();
    void profileBegin(bool enabled){gpuTimer_.begin(enabled);}
    void profileEnd(){gpuTimer_.end();}
    double gpuMilliseconds()const{return gpuTimer_.milliseconds();}
    void setRenderScale(float scale){scale_=scale;}
    void setAntialiasing(int samples);
    void setFXAA(bool enabled){fxaa_=enabled;}
    int samples()const{return samples_;}
    int sceneWidth()const{return sceneWidth_;}
    int sceneHeight()const{return sceneHeight_;}
    int visibleChunks()const{return visibleChunks_;}
    int terrainChunks()const{return static_cast<int>(chunks_.size());}
    int grassVisible()const{return grassVisible_;}
    void shadowPass(RenderFrame& frame, ShadowQuality quality, float bias, bool debug,
                    const Aircraft& aircraft, bool imported, const glm::mat4& placement,
                    bool animate, int clip);
    bool depthView() const { return depthView_; }
    void showDepthMap(int width, int height);
    void begin(int width,int height,const RenderFrame& frame);
    void draw(Shape shape,const glm::mat4& model,const glm::vec3& colour,float shininess=24.f,float emission=0.f);
    void drawPainted(Shape shape,const glm::mat4& model,const glm::vec3& colour);
    void drawAsphalt(Shape shape,const glm::mat4& model,const glm::vec3& colour=glm::vec3(1));
    bool loadAircraftModel(const std::filesystem::path& path){const bool loaded=models_->load(path);models_->trimCache();return loaded;}
    ModelRenderer& models(){return *models_;}
    void importedAircraft(const Aircraft& aircraft,const glm::mat4& placement,bool animate,int clip,int selected,bool axes);
    void terrain();void water();void airport();
    void grassDetails();void forests();glm::vec3 forestLocation(glm::vec2 near)const;
    void trainerCockpit(const glm::mat4& projection,glm::vec3 eye,const Aircraft& aircraft);
    void scenery();void transportCockpit(const glm::mat4& projection,glm::vec3 eye,bool primeAll=false,const Aircraft* aircraft=nullptr);void transportFallback(bool cockpit);
    void pilot();
    void people();
    void boardingVehicle();
    void configureFleet(int index);
    void parkedFleet();
    void parkedFleetDepth(Shader& depth,const RenderFrame& frame,const Frustum& frustum);
    void prepareWreck(bool transport);
    void wreck();
    void prewarm(int width,int height,RenderFrame frame,const Aircraft& aircraft,bool imported,const glm::mat4& placement,ShadowQuality shadows);
    void aircraftLamps(bool imported,const glm::mat4& placement);
    void checkpointGates(const CheckpointCourse& course);
    int rainVisible() const {return rainVisible_;}
    void transparency(const SmokePool& pool,float alpha);
    void finish();void axes(const glm::mat4& frame,float length=2.f);
    void screenshot(const std::filesystem::path& path,int width,int height);
    int drawCalls()const{return draws_;}int triangles()const{return triangles_;}
    float nightWeight()const{return frame_.environment.night;}
    std::size_t textureCount()const{return cache_.size()+1;}
private:
    void submit(const Mesh& mesh,const glm::mat4& model,glm::vec3 colour,float shininess,int material,float worldUV,float emission=0);
    const Mesh& mesh(Shape shape)const;
    GpuTimer gpuTimer_;
    Shader shader_,sky_,present_,tonemap_;
    SmokeRenderer smoke_;
    std::vector<SmokeSprite> smokeSprites_;
    bool low_=true;
    SunShadow shadows_;
    bool depthView_=false;
    int casterDraws_=0, casterTriangles_=0;
    std::unique_ptr<ModelRenderer> models_;
    std::unique_ptr<ModelRenderer> cockpit_,parkedBoeing_,parked757_,parked757LOD_,parkedWidebody_,parkedFighter_,parkedBeluga_;
    std::unique_ptr<ModelRenderer> pilotModel_;
    std::vector<glm::mat4> pilotBindPose_,pilotPose_;
    float pilotScale_=1;HumanRig pilotRig_;HumanMotion pilotMotion_;bool pilotPosed_=false;
    glm::vec3 pilotOrigin_{0};
    void updatePilotPose(const RenderFrame& frame);
    glm::mat4 pilotPlacement(const RenderFrame& frame)const;
    std::array<std::unique_ptr<ModelRenderer>,2> peopleModels_;
    std::unique_ptr<AirportPopulation> population_;
    std::unique_ptr<SurfaceWorld> surfaceWorld_;
    std::unique_ptr<GrassRenderer> grassRenderer_;
    std::unique_ptr<ForestRenderer> forestRenderer_;
    std::unique_ptr<WaterEffects> waterEffects_;
    std::vector<AirportPerson> people_;
    std::array<float,2> peopleScale_{{1,1}};std::array<glm::vec3,2> peopleOrigin_{};
    std::unique_ptr<Mesh> suitcaseMesh_,staffVestMesh_;
    void preparePeople(const RenderFrame& frame);
    glm::mat4 personPlacement(const AirportPerson& person)const;
    int personPose(const AirportPerson& person)const;
    struct SceneryChunk {Mesh nearMesh,farMesh;glm::vec3 minimum,maximum;bool vegetation=false;};
    std::vector<SceneryChunk> scenery_;
    std::shared_ptr<Texture> facade_;
    bool expanded_=false;int terrainCells_=0;GLuint heightField_=0;
    std::unique_ptr<Mesh> ocean_,airlinerHull_;
    Mesh box_,sphere_,cylinder_,wing_,leftWing_,fin_;
    std::unique_ptr<Mesh> parkedGearMesh_;
    std::unique_ptr<Mesh> stairTruckMesh_,stairFlightMesh_;
    float stairMeshHeight_=3;void prepareStairs(float height);
    std::array<std::unique_ptr<Mesh>,4> parkedStairFlights_,parkedStairTrucks_;
    std::array<float,4> parkedStairHeights_{};
    void parkedBoarding(const Transform& aircraft,int aircraftIndex,Shader* depth=nullptr);
    std::array<std::unique_ptr<Mesh>,CrashSequence::sections> wreckMeshes_;
    struct Chunk {Mesh mesh,farMesh;glm::vec3 minimum,maximum;int airportMask=0,districtMask=0;};
    std::vector<Chunk> chunks_;
    struct AirportBatch {Mesh mesh;glm::vec3 minimum,maximum;int group;};
    std::vector<AirportBatch> airport_;std::vector<Mesh> infrastructure_;
    std::array<std::unique_ptr<Mesh>,6> parkedLOD_;
    float coreExtent_=0;int coreCells_=0,outerCells_=0;
    TextureCache cache_;
    std::shared_ptr<Texture> paint_,grass_,meadowNormal_,sand_,rock_,asphalt_,oceanAnimation_;
    std::unique_ptr<Texture> roads_;
    GLuint target_=0,colourTarget_=0,depthTarget_=0,opaqueDepth_=0;
    GLuint msTarget_=0,msColour_=0,msDepth_=0;
    GLuint displayTarget_=0,displayColour_=0;
    GLuint skyTarget_=0,skyColour_=0;
    int samples_=0,allocatedSamples_=-1,requestedSamples_=-1,maxSamples_=-1;bool fxaa_=true;
    GLuint sceneTarget()const{return samples_>1?msTarget_:target_;}
    void resolve(GLbitfield mask);
    int allocatedWidth_=0,allocatedHeight_=0,sceneWidth_=0,sceneHeight_=0,windowWidth_=0,windowHeight_=0,visibleChunks_=0;
    float scale_=1;
    std::array<std::unique_ptr<Mesh>,6> fleetBodies_,fleetGears_,fleetCabins_;
    std::unique_ptr<ModelRenderer> fleetTrainer_,fleetTrainerLOD_;
    std::vector<WorldLight> lights_;
    std::vector<LightBeacon> lightBeacons_;GLuint localShadowTarget_=0,localShadowTexture_=0;
    int fleetIndex_=0,cockpitFleet_=-1;std::filesystem::path resourceRoot_;
    bool softwareProfile_=false;
    BoxOcclusion occlusion_;
    void resizeTarget(int width,int height);
    GLuint skyVao_=0;
    float extent_;
    RenderFrame frame_;
    int draws_=0,triangles_=0,rainVisible_=0,grassVisible_=0;
};
glm::mat4 pose(const glm::vec3& position,const glm::vec3& scale,const glm::vec3& euler=glm::vec3(0));
}

#pragma once
#include <GLFW/glfw3.h>
#include <string>
#include "assets/ModelAsset.hpp"
#include "game/CameraRig.hpp"
#include "flight/Aircraft.hpp"
#include "flight/FlightSimulation.hpp"
#include "core/Controls.hpp"
#include "world/Terrain.hpp"
#include "world/TimeOfDay.hpp"
#include "effects/Smoke.hpp"
#include "world/Weather.hpp"

namespace av {
struct PreviewSettings {
    bool expanded=false,transport=false,tripDeparted=false,tripComplete=false,destinationPractice=false;
    glm::vec3 worldPosition{0};double routeDistance=0,routeHeading=0;
    glm::vec2 worldDirection{0,-1};
    bool onFoot=false,showHud=true,showGates=true,interactRequested=false;
    std::string objective,interaction,playerMessage;
    std::size_t gateNext=0,gateCount=0;
    double gateDistance=0,gateHeading=0,gateAltitude=0;
    bool paused=false,wireframe=false,showPanel=true,vsync=true,axes=false;
    bool reloadRequested=false,captureRequested=false;
    bool textures=true,lighting=true,normals=false,aircraftLights=true,surfaceMarker=false;
    bool flightMode=true,engineOn=true,parkingBrake=true,demoCircuit=false;
    bool brakesHeld=false;
    bool importedModel=true,modelAvailable=false,modelAnimate=true,modelAxes=false;
    float modelScale=1,modelYaw=0;glm::vec3 modelOffset{0};int modelNode=0,modelClip=-1;
    std::shared_ptr<const ModelAsset> modelAsset;std::string modelStatus;
    std::size_t modelCpuLoads=0,modelCpuHits=0,modelUploads=0,modelTextures=0;
    GroundReport ground;AircraftSystems systems;std::string pilotPhase;
    float throttle=.4f,trim=0,spawnTrim=0;
    WeatherSettings weather;
    glm::vec3 actualWind{0};
    int weatherPreset=0,terrainCells=128,rainVisible=0;
    bool resetWeather=false,culling=true,runwayLights=true,strobes=true;
    int spawnRequest=0;
    int departureAirport=0,destinationAirport=1,aircraftIndex=0,aircraftRequest=-1;
    std::string fleetPrompt;
    double agl=0;bool surfaceValid=false;
    FlightTelemetry flight;
    std::string stoppedReason;
    int worldView=0;
    bool sceneryInspection=false;
    std::string quality="low";
    int msaa=4,actualMSAA=0;bool fxaa=true,automaticQuality=false,softwareRenderer=false;
    float renderScale=.75f;
    int shadowQuality=1;
    float shadowBias=1.f;
    bool shadowDebug=false;
    SmokeSettings smoke;
    bool clearSmoke=false;
    std::size_t smokeAlive=0,smokeCapacity=0;
    std::uint64_t smokeDropped=0;
};
struct Metrics {
    float fps=0,frameMs=0;
    double p95Ms=0,p99Ms=0,maxMs=0,gpuMs=-1;std::uint64_t hitches=0;
    unsigned long long ticks=0;
    double fixedHz=120,alpha=0,dropped=0;
    int steps=0,drawCalls=0,triangles=0;
    int sceneWidth=0,sceneHeight=0,visibleChunks=0,totalChunks=0;
};
class BootstrapPanel {
public:
    explicit BootstrapPanel(GLFWwindow* window);
    ~BootstrapPanel();
    BootstrapPanel(const BootstrapPanel&)=delete;
    BootstrapPanel& operator=(const BootstrapPanel&)=delete;
    void begin();
    void prepareMap(const Terrain& terrain);
    bool wantsKeyboard() const;
    bool wantsMouse() const;
    void draw(PreviewSettings& settings,CameraRig& camera,Aircraft& aircraft,const Controls& controls,const Metrics& metrics,const std::string& driver,const std::string& controlsStatus,TimeOfDay& time,const Terrain& terrain);
    void render();
private:
    unsigned int mapTexture_=0;
    unsigned int chartTexture_=0,nightTexture_=0;int mapMode_=0;
    const Terrain* mapTerrain_=nullptr;
    float mapZoom_=1;
    bool mapFollow_=false;
    glm::vec2 mapCentre_{0};
    int airportSelection_=0;
};
}

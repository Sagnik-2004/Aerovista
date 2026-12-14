#pragma once
#include "core/Config.hpp"
#include "core/Input.hpp"
#include "core/FixedStep.hpp"
#include "core/Controls.hpp"
#include "game/CameraRig.hpp"
#include "game/Player.hpp"
#include "game/Checkpoints.hpp"
#include "game/Journey.hpp"
#include "game/Fleet.hpp"
#include "effects/Crash.hpp"
#include "render/AdaptiveQuality.hpp"
#include "flight/Aircraft.hpp"
#include "flight/FlightSimulation.hpp"
#include "flight/CircuitPilot.hpp"
#include "flight/FlightRecorder.hpp"
#include "ui/BootstrapPanel.hpp"
#include <filesystem>
#include <memory>
#include <string>

namespace av {
class Window; class Renderer;
struct Options {
    std::filesystem::path resourceRoot,configFile,screenshot,logFile="logs/aerovista.log";
    std::filesystem::path controlsFile,profile;
    std::string quality, shadows,terrainDetail,timePreset,weather="calm";
    std::uint32_t seed=47;
    float rain=-1,clouds=-1,gusts=-1,turbulence=-1;
    std::string aircraft="b738";bool classicWorld=false;int departure=0,destination=1;
    bool shadowDebug=false,noFog=false,noCulling=false;
    std::string smoke="exhaust";
    float fogDensity=-1,fogFalloff=-1;
    float renderScale=0;
    int msaa=-1;bool noFXAA=false,noAdaptive=false;
    int benchmarkFrames=0;
    std::filesystem::path flightConfig,telemetry;
    std::string scenario="hangar";
    bool demoCircuit=false,demoBoarding=false;std::string demoCrash;
    bool procedural=false;std::filesystem::path aircraftModel;
    float modelScale=1,modelYaw=0;glm::vec3 modelOffset{0};
    bool preview=false,paused=false,windOverride=false;
    glm::dvec3 wind{0};
    std::string camera="chase";
    std::string time,worldView="airport";
    bool cycle=false,noTextures=false,unlit=false,normals=false;
    bool hidden=false,noUi=false,noVsync=false,axes=false,demoPose=false;
    int frames=0,width=0,height=0;
};
Options parseOptions(int argc,char** argv);
void printHelp();
class Application {
public:
    Application(Config config,const Options& options,const std::filesystem::path& resources);
    ~Application();
    int run();
private:
    void selectAircraft(int index,bool keepPilot=false);
    void refreshGameplay();
    SmokeEmitter smokeEmitter() const;
    void respawnFlight(const std::string& scenario);
    void refreshFlightView();
    FlightInputs flightInputs(const PoseCommands& commands={})const;
    Transform physicalPose()const;
    void recordFlight(bool force=false);
    bool surfaceAt(glm::dvec3 position,double& height)const;
    std::filesystem::path root_;int activeAircraft_=0;
    Config config_; Options options_;
    Input input_;
    Controls controls_;
    std::filesystem::path controlsPath_;
    FixedStep clock_;
    std::unique_ptr<Window> window_;
    std::unique_ptr<Renderer> renderer_;
    std::unique_ptr<BootstrapPanel> panel_;
    Aircraft aircraft_;
    Player player_;
    CheckpointCourse course_;
    Journey journey_;
    SmokePool smoke_;
    CrashSequence crash_;
    Terrain terrain_;
    FlightSimulation dynamics_;
    CircuitPilot pilot_;
    std::unique_ptr<FlightRecorder> recorder_;
    std::string scenario_="cruise";
    std::filesystem::path modelPath_;bool modelAttempted_=false;
    unsigned flightNumber_=0;
    double nextRecord_=0,lastRecord_=-1;
    TimeOfDay time_;
    double worldSeconds_=0,weatherSeconds_=0;
    glm::vec3 weatherDrift_{0};
    WeatherSample weatherSample_;
    PreviewSettings settings_;
    CameraRig camera_;
    AdaptiveQuality adaptive_;
    Metrics metrics_;
    std::string driver_;
    std::string controlsStatus_;
    int captureNumber_=0;
};
}

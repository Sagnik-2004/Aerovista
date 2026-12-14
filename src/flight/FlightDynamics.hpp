#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <filesystem>
#include <string>
#include <array>
namespace av {
// SI units. Body frame: +X right, +Y up, -Z forward. Orientation maps body to world.
struct FlightParameters {
    glm::dvec3 bodyScale{1};
    double mass=900, area=16.2, span=10.9, chord=1.49;
    glm::dvec3 inertia{1400,2300,1800}; // pitch-X, yaw-Y, roll-Z, kg m^2
    double gravity=9.80665, density0=1.225, densityHeight=8500;
    double cl0=.22, clAlpha=4.8, cd0=.025, efficiency=.8;
    double stallAngle=15, stallTransition=10, separatedLift=1.1, stallDrag=.9;
    double flapLift=.5, flapDrag=.07, gearDrag=.025, windmillDrag=.006;
    double pitchBias=.04, pitchStability=.9, elevatorPower=.32, pitchDamping=18, stallPitch=.08;
    double aileronPower=.07, rollDamping=.45, dihedral=.10;
    double rudderPower=.045, yawStability=.12, yawDamping=.6, adverseYaw=.015, sideForce=.7;
    double powerWatts=120000, propEfficiency=.78, staticThrust=2300, servoSeconds=.12;
    double jetThrust=0;
    bool fighter=false,fixedGear=false,customWheels=false;
    int engines=2;
    std::array<glm::dvec3,3> wheelsMetres{};
    bool transport()const{return jetThrust>0;}
    double spawnAltitude=600, spawnSpeed=47, spawnHeading=0;
    glm::dvec3 spawnXZ{0,0,650}, wind{0};
    static FlightParameters load(const std::filesystem::path& path);
    void validate() const;
};
struct FlightInputs {
    double pitch=0, roll=0, yaw=0, throttle=.4, trim=0;
    double flaps=0, gear=0; // actual actuator fractions, 0..1
    bool engineOn=true;
    glm::dvec3 disturbanceMoment{0};
};
struct FlightState {
    glm::dvec3 position{0}, velocity{0}, angularVelocity{0}; // angular velocity in body axes
    glm::dquat orientation{1,0,0,0};
    glm::dvec3 surfaces{0}; // filtered pitch, roll, yaw commands
    double seconds=0,engineSpool=0;
};
struct FlightForces {
    glm::dvec3 airVelocity{0}, lift{0}, drag{0}, thrust{0}, gravity{0}, side{0}, moment{0};
    double density=0, dynamicPressure=0, alpha=0, beta=0, cl=0, cd=0, stallBlend=0;
    glm::dvec3 total()const{return lift+drag+thrust+gravity+side;}
};
struct FlightTelemetry {
    double seconds=0,tas=0,eas=0,groundSpeed=0,altitudeMSL=0,verticalSpeed=0;
    double alphaDeg=0,betaDeg=0,headingDeg=0,pitchDeg=0,bankDeg=0,normalG=0;
    double liftN=0,dragN=0,thrustN=0,cl=0,cd=0,dynamicPressure=0,density=0,stallSpeed=0;
    double throttle=0,trim=0,flaps=0,gear=0;
    glm::dvec3 bodyRatesDeg{0},wind{0},velocity{0}; // displayed rates: pitch, roll, yaw
    bool stalled=false,stallWarning=false,engineOn=true;
};
class FlightDynamics {
public:
    explicit FlightDynamics(FlightParameters parameters={},double seaLevel=-8);
    void spawn(const std::string& scenario="cruise");
    void setState(const FlightState& state);
    void setWind(glm::dvec3 wind);
    void step(double dt,const FlightInputs& inputs);
    FlightForces forces(const FlightState& state,const FlightInputs& inputs) const;
    FlightTelemetry telemetry(const FlightInputs& inputs) const;
    const FlightState& state() const{return state_;}
    const FlightParameters& parameters()const{return parameters_;}
    const FlightInputs& spawnInputs()const{return spawnInputs_;}
    glm::dvec3 wind()const{return wind_;}
    double densityAt(double altitudeMSL)const;
    static glm::dquat integrateOrientation(glm::dquat orientation,glm::dvec3 bodyOmega,double dt);
private:
    FlightParameters parameters_;
    double seaLevel_;
    glm::dvec3 wind_;
    FlightState state_;
    FlightInputs spawnInputs_;
    double unitThrust(double speed,double density)const;
    glm::dvec3 angularAcceleration(const FlightState& state,const FlightForces& forces)const;
    void substep(double dt,const FlightInputs& inputs);
};
}

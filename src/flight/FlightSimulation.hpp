#pragma once
#include "flight/GroundContact.hpp"
namespace av {
// One shared aircraft/world simulation for the GUI, regression tests and demo pilot.
class FlightSimulation {
public:
    explicit FlightSimulation(FlightParameters p={},const Terrain* terrain=nullptr):flight_(p),ground_(terrain){spawn("runway");}
    void spawn(const std::string& scenario);
    void spawnAtAirport(const std::string& scenario,std::size_t airportIndex);
    void step(double dt,FlightInputs input,const GroundControls& controls);
    const FlightState& state()const{return flight_.state();}
    const FlightParameters& parameters()const{return flight_.parameters();}
    const FlightInputs& spawnInputs()const{return initial_;}
    FlightInputs initialInputs()const{return initial_;}
    const AircraftSystems& systems()const{return systems_;}
    const GroundReport& ground()const{return ground_.report();}
    const SurfaceWorld& world()const{return ground_.world();}
    void setState(const FlightState& state){flight_.setState(state);}
    void setWind(glm::dvec3 wind){flight_.setWind(wind);}
    glm::dvec3 wind()const{return flight_.wind();}
    FlightTelemetry telemetry(FlightInputs input)const;
private:
    FlightDynamics flight_;GroundContact ground_;AircraftSystems systems_;FlightInputs initial_;
};
}

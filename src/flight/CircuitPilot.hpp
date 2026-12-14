#pragma once
#include "flight/FlightSimulation.hpp"
namespace av {
struct PilotCommand {FlightInputs flight;GroundControls ground;};
// Optional feedback pilot for repeatable runway-loop verification; never edits state.
class CircuitPilot {
public:
    void reset(){leg_=0;taxi_=-2;done_=false;phase_="Takeoff";}
    PilotCommand update(const FlightSimulation& simulation);
    bool done()const{return done_;}
    const std::string& phase()const{return phase_;}
private:
    PilotCommand transport(const FlightSimulation& simulation);
    int leg_=0,taxi_=-2;bool done_=false;std::string phase_="Takeoff";
};
}

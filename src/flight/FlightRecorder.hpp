#pragma once
#include "flight/GroundContact.hpp"
#include <fstream>
namespace av {
class FlightRecorder {
public:
    explicit FlightRecorder(const std::filesystem::path& path);
    void write(unsigned flight,const FlightState& state,const FlightTelemetry& telemetry,double agl,bool surfaceValid,const GroundReport* ground=nullptr,const AircraftSystems* systems=nullptr);
private:std::ofstream file_;
};
}

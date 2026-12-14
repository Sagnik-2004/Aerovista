#include "flight/FlightDynamics.hpp"
#include "flight/FlightRecorder.hpp"
#include <chrono>
#include <iostream>
#include <iomanip>
#include <memory>
#include <algorithm>
#include <cmath>
#include <stdexcept>
int main(int argc,char** argv){
    try{
        std::string scenario="cruise";double seconds=30,dt=1./120.;av::FlightParameters p;
        std::filesystem::path csv;bool overrideWind=false;glm::dvec3 wind(0);
        auto value=[&](int& i){if(i+1>=argc)throw std::invalid_argument("Missing argument");return std::string(argv[++i]);};
        auto number=[](const std::string& s){std::size_t n=0;const double v=std::stod(s,&n);if(n!=s.size()||!std::isfinite(v))throw std::invalid_argument("Expected finite number");return v;};
        for(int i=1;i<argc;++i){const std::string a=argv[i];
            if(a=="--scenario")scenario=value(i);else if(a=="--seconds")seconds=number(value(i));else if(a=="--dt")dt=number(value(i));
            else if(a=="--config")p=av::FlightParameters::load(value(i));else if(a=="--csv")csv=value(i);
            else if(a=="--wind"){wind.x=number(value(i));wind.y=number(value(i));wind.z=number(value(i));overrideWind=true;}
            else if(a=="--help"){std::cout<<"Headless physics probe: --scenario cruise|glide|stall|banked --seconds 30 --dt .008333 --config config/flight.ini --wind X Y Z --csv FILE\n";return 0;}
            else throw std::invalid_argument("Unknown probe argument: "+a);
        }
        if(seconds<=0||seconds>600||dt<.0001||dt>.1)throw std::invalid_argument("Use seconds 0..600 and dt .0001.. .1");
        av::FlightDynamics model(p);if(overrideWind)model.setWind(wind);model.spawn(scenario);auto u=model.spawnInputs();
        std::unique_ptr<av::FlightRecorder> recorder;if(!csv.empty())recorder=std::make_unique<av::FlightRecorder>(csv);
        double next=.2,lastRecord=-1;
        auto record=[&](){if(recorder){recorder->write(1,model.state(),model.telemetry(u),0,false);lastRecord=model.state().seconds;}};
        record();const auto start=std::chrono::steady_clock::now();
        while(model.state().seconds<seconds-1e-10){
            model.step(std::min(dt,seconds-model.state().seconds),u);
            if(model.state().seconds+1e-9>=next){record();next+=.2;}
        }
        if(model.state().seconds>lastRecord+1e-9)record();
        const auto t=model.telemetry(u);const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        std::cout<<std::fixed<<std::setprecision(5)<<"scenario="<<scenario<<" seconds="<<t.seconds<<" TAS="<<t.tas<<" altitude_MSL="<<t.altitudeMSL<<" vertical_speed="<<t.verticalSpeed<<" alpha="<<t.alphaDeg<<" heading="<<t.headingDeg<<" bank="<<t.bankDeg<<" load_g="<<t.normalG<<" throttle="<<t.throttle<<" trim="<<t.trim<<" stalled="<<t.stalled<<" qnorm="<<glm::length(model.state().orientation)<<" cpu_ms="<<ms<<'\n';
        return 0;
    }catch(const std::exception& e){std::cerr<<"Physics probe: "<<e.what()<<'\n';return 1;}
}

#include "flight/CircuitPilot.hpp"
#include "flight/FlightRecorder.hpp"
#include <iostream>
#include <iomanip>
#include <memory>
#include <algorithm>
#include <stdexcept>
int main(int argc,char** argv){try{
 std::string quality="low";std::filesystem::path csv;av::FlightParameters parameters;
 for(int i=1;i<argc;++i){const std::string a=argv[i];auto value=[&](){if(i+1>=argc)throw std::invalid_argument("Missing argument");return std::string(argv[++i]);};
  if(a=="--quality")quality=value();else if(a=="--csv")csv=value();else if(a=="--config")parameters=av::FlightParameters::load(value());
  else if(a=="--help"){std::cout<<"Runway loop check (no display): --quality low|high --csv FILE --config config/flight.ini\n";return 0;}
  else throw std::invalid_argument("Unknown argument "+a);
 }
 if(quality!="low"&&quality!="high")throw std::invalid_argument("Use low or high");
 av::Terrain terrain(quality=="low"?128:256);av::FlightSimulation sim(parameters,&terrain);av::CircuitPilot pilot;
 std::unique_ptr<av::FlightRecorder> recorder;if(!csv.empty())recorder=std::make_unique<av::FlightRecorder>(csv);
 auto cmd=pilot.update(sim);double next=.2,last=-1,maxHeight=0;std::string phase;
 auto record=[&](){if(recorder){auto t=sim.telemetry(cmd.flight);auto surface=sim.world().sample(sim.state().position.x,sim.state().position.z);recorder->write(1,sim.state(),t,sim.state().position.y-surface.height,surface.valid,&sim.ground(),&sim.systems());last=sim.state().seconds;}};
 record();
 while(sim.state().seconds<500&&!pilot.done()&&!sim.ground().crashed){
  cmd=pilot.update(sim);if(pilot.phase()!=phase){phase=pilot.phase();std::cout<<std::fixed<<std::setprecision(2)<<sim.state().seconds<<"s: "<<phase<<'\n';}
  sim.step(1./120.,cmd.flight,cmd.ground);maxHeight=std::max(maxHeight,sim.state().position.y);
  if(sim.state().seconds+1e-9>=next){record();next+=.2;}
 }
 if(sim.state().seconds>last+1e-9)record();
 const auto& g=sim.ground();const auto t=sim.telemetry(cmd.flight);
 const bool success=pilot.done()&&!g.crashed&&g.onGround&&g.onRunway&&g.takeoffs==1&&g.landings==1&&t.groundSpeed<.15&&maxHeight>80;
 std::cout<<(success?"PASS":"FAIL")<<": runway-flight-runway quality="<<quality<<" seconds="<<sim.state().seconds<<" takeoffs="<<g.takeoffs<<" landings="<<g.landings<<" touchdown_mps="<<g.lastTouchdownSpeed<<" final_gs="<<t.groundSpeed<<" x="<<sim.state().position.x<<" z="<<sim.state().position.z<<" peak_y="<<maxHeight<<" reason="<<g.reason<<'\n';return success?0:1;
}catch(const std::exception& e){std::cerr<<"Runway check: "<<e.what()<<'\n';return 1;}}

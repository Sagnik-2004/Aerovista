#include "core/Application.hpp"
#include "core/Resources.hpp"
#include "core/Log.hpp"
#include <exception>
#include <iostream>
#include <string>

int main(int argc,char** argv) {
    try {
        for(int i=1;i<argc;++i) if(std::string(argv[i])=="--help") {av::printHelp();return 0;}
        const auto options=av::parseOptions(argc,argv);
        av::log::open(options.logFile);av::log::info("AeroVista 0.10.2 / World expansion starting");
        const auto resources=av::findResources(options.resourceRoot,argv[0]);av::log::info("Resources: "+resources.string());
        const auto config=av::Config::load(options.configFile.empty()?resources/"config/app.ini":options.configFile);
        av::Application app(config,options,resources);return app.run();
    } catch(const std::exception& e) {av::log::error(e.what());return 1;}
}

#pragma once
#include <array>
#include <glm/glm.hpp>

namespace av {
struct AirportBox {
    glm::dvec3 centre,half;
};
inline const std::array<AirportBox,7>& hangarStructure() {
    static const std::array<AirportBox,7> boxes={{
        {{48,3.5,10},{9.25,3.5,.25}},
        {{48,3.5,34},{9.25,3.5,.25}},
        {{57,3.5,22},{.25,3.5,12.25}},
        {{39,3,11.75},{.25,3,1.75}},
        {{39,3,32.25},{.25,3,1.75}},
        {{39,6.5,22},{.25,.5,12.25}},
        {{48,7.15,22},{9.5,.18,12.5}}
    }};
    return boxes;
}
inline bool onTaxiway(double x,double z) {
    return (x>=19.5&&x<=26.5&&z>=40&&z<=255) ||
           (x>=11&&x<=23&&z>=243.5&&z<=256.5);
}
inline bool onHangarFloor(double x,double z) {
    return x>=38.5&&x<=57.5&&z>=9.5&&z<=34.5;
}
}

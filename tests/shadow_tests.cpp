#include "render/ShadowProjection.hpp"
#include "render/Frustum.hpp"
#include "world/TimeOfDay.hpp"
#include <iostream>
#include <stdexcept>

namespace {
void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
glm::vec2 uv(const glm::mat4& matrix, glm::vec3 point) {
    return glm::vec2(matrix * glm::vec4(point, 1)) * .5f + .5f;
}
}
int main() {
    try {
        av::TimeOfDay clock;
        for (int resolution : {512,1024}) {
            for (double hour : {6.1, 9., 12., 14., 17.9}) {
                clock.setHour(hour);
                const auto sun = clock.evaluate().sunDirection;
                const auto right = glm::normalize(glm::cross(-sun, glm::vec3(0,0,1)));
                const glm::vec3 runway(0,1.1f,225), wing(4,2,226);
                auto fit = [&](glm::vec3 focus) {return av::fitSunShadow(focus,sun,resolution);};
                auto first = fit(runway);
                require(av::Frustum(first.matrix).visible(wing,wing), "Wing outside local map");
                // A caster and its ground footprint must occupy the same light ray.
                const auto footprint = wing - sun * (wing.y / sun.y);
                require(glm::length(uv(first.matrix,wing)-uv(first.matrix,footprint)) < 2e-6f,
                        "Shadow direction disagrees with the sun");
                const auto clip = first.matrix * glm::vec4(wing,1);
                require((first.matrix*glm::vec4(footprint,1)).z > clip.z, "Reversed depth");
                glm::vec2 last = uv(first.matrix,wing);
                int changes = 0;
                for (int step=1; step<=40; ++step) {
                    auto next = fit(runway + right * (first.texelMetres * step / 10.f));
                    auto current = uv(next.matrix,wing);
                    auto delta = (current-last)*float(resolution);
                    require(std::abs(delta.y)<.002f &&
                            std::abs(delta.x-std::round(delta.x))<.002f, "Fractional texel drift");
                    if (std::abs(delta.x)>.5f) ++changes;
                    last=current;
                }
                require(changes==4,"Unexpected number of shadow grid steps");
            }
        }
        std::cout << "PASS: wing coverage, sun projection and snapped runway movement at both resolutions\n";
        return 0;
    } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}

// All arguments and colours are in world metres and linear RGB.
uniform float uFogDensity, uFogFalloff, uFogBase;
uniform vec3 uFogColour;
float fogTransmittance(vec3 from, vec3 to) {
    if (uFogDensity <= 0.0) return 1.0;
    float heightSpan = uFogFalloff * abs(to.y-from.y);
    float lowDensity = exp(clamp(-uFogFalloff*(min(from.y,to.y)-uFogBase), -80.0, 8.0));
    float averageDensity = lowDensity * (heightSpan < .001 ? 1.0-heightSpan*.5
                                                        : (1.0-exp(-heightSpan))/heightSpan);
    float opticalDepth = uFogDensity * length(to-from) * averageDensity;
    return exp(-min(opticalDepth,80.0));
}
vec3 fogged(vec3 linear, vec3 eye, vec3 world) {
    return mix(uFogColour, linear, fogTransmittance(eye,world));
}

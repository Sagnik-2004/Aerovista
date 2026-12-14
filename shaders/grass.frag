#version 330 core
#include "fog.glsl"
#include "sun_shadow.glsl"
in vec3 vWorld,vNormal,vColour;
in vec2 vUV;
uniform vec3 uEye,uSunDirection,uSunColour,uAmbient;
uniform float uSunStrength,uWetness;
out vec4 fragColour;
void main(){
    vec3 n=normalize(vNormal);if(!gl_FrontFacing)n=-n;
    float light=max(dot(n,uSunDirection),0),transmission=pow(max(dot(-n,uSunDirection),0),2)*.34;
    vec3 albedo=vColour*mix(vec3(.42,.52,.32),vec3(1.14,1.10,.70),smoothstep(0,1,vUV.y));
    albedo*=.88+.12*exp(-abs(vUV.x-.5)*13);albedo*=1-uWetness*.2;
    float shadow=sunVisibility(vWorld,light);
    vec3 colour=albedo*(uAmbient*(.6+.4*vUV.y)+uSunColour*uSunStrength*(light*.75+transmission)*shadow);
    fragColour=vec4(fogged(colour,uEye,vWorld),1);
}

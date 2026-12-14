#version 330 core
#include "fog.glsl"
#include "local_lights.glsl"
in vec3 vWorld,vNormal;
uniform vec3 uEye,uSunDirection,uSunColour,uAmbient,uHorizon;
uniform float uSunStrength,uOpacity;
out vec4 fragColour;
void main(){
    vec3 n=normalize(vNormal)*(gl_FrontFacing?1:-1),view=normalize(uEye-vWorld);
    float edge=pow(1-abs(dot(n,view)),3),light=max(dot(n,uSunDirection),0);
    float spec=pow(max(dot(n,normalize(view+uSunDirection)),0),32)*uSunStrength;
    vec3 colour=vec3(.55,.76,.82)*(uAmbient+uSunColour*uSunStrength*(.25+.6*light)+localLighting(vWorld,n)*.7)+uHorizon*(.18+edge*.4)+uSunColour*spec*.35;
    float alpha=uOpacity*(.38+.42*edge);fragColour=vec4(fogged(colour,uEye,vWorld)*alpha,alpha);
}

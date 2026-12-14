#version 330 core
#include "fog.glsl"
#include "sun_shadow.glsl"
in vec3 vWorld,vNormal,vColour;
uniform vec3 uEye,uSunDirection,uSunColour,uAmbient;
uniform float uSunStrength;
out vec4 fragColour;
void main(){vec3 n=normalize(vNormal);float nl=max(dot(n,uSunDirection),0);
    vec3 light=uAmbient*(.65+.35*max(n.y,0))+uSunColour*uSunStrength*(nl+.12*max(dot(-n,uSunDirection),0))*sunVisibility(vWorld,nl);
    fragColour=vec4(fogged(vColour*light,uEye,vWorld),1);
}

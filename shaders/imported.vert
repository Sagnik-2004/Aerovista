#version 330 core
uniform vec3 uRasterOrigin;
layout(location=0) in vec3 aPosition;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec2 aUV;
layout(location=3) in vec4 aColour;
uniform mat4 uModel,uViewProjection;
uniform mat3 uNormalMatrix;
uniform vec3 uSunDirection,uSunColour,uAmbient;
uniform float uSunStrength;
out vec3 vWorld,vNormal,vLight;
out vec2 vUV;
out vec4 vColour;
void main(){vec4 p=uModel*vec4(aPosition,1);vWorld=p.xyz;vNormal=uNormalMatrix*aNormal;vUV=aUV;vColour=aColour;vLight=uAmbient+uSunColour*uSunStrength*max(dot(normalize(vNormal),uSunDirection),0);gl_Position=uViewProjection*vec4(p.xyz-uRasterOrigin,1);}

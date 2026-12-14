#version 330 core
uniform vec3 uRasterOrigin;
#include "heightfield.glsl"
#include "water.glsl"
uniform int uMaterial;
uniform float uTime,uTerrainExtent;
layout(location=0) in vec3 aPosition;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec2 aUV;
layout(location=3) in vec3 aTint;
uniform mat4 uModel,uViewProjection;
uniform mat3 uNormalMatrix;
uniform vec3 uEye,uSunDirection,uSunColour,uAmbient;
uniform float uSunStrength;
out vec3 vNormal,vWorld,vDayLight,vTint;
out vec2 vUV;
void main(){
    vec4 world=uModel*vec4(aPosition,1);
    if(uMaterial==3){float ground=terrainHeight(world.xz,uTerrainExtent);world.y+=waveSurface(world.xz,uTime,world.y-ground).x;}
    vWorld=world.xyz;
    vNormal=normalize(uNormalMatrix*aNormal);vUV=aUV;vTint=aTint;
    vDayLight=uAmbient+uSunColour*uSunStrength*max(dot(vNormal,uSunDirection),0.0);
    gl_Position=uViewProjection*vec4(world.xyz-uRasterOrigin,1);
}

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
out vec3 vTint;
uniform mat4 uModel;
uniform mat3 uNormalMatrix;
uniform mat4 uViewProjection;
out vec3 vNormal;
out vec3 vWorld;
out vec2 vUV;
void main(){
    vTint=aTint;
    vec4 world=uModel*vec4(aPosition,1.0);
    if(uMaterial==3){float ground=terrainHeight(world.xz,uTerrainExtent);world.y+=waveSurface(world.xz,uTime,world.y-ground).x;}
    vWorld=world.xyz;vNormal=uNormalMatrix*aNormal;vUV=aUV;
    gl_Position=uViewProjection*vec4(world.xyz-uRasterOrigin,1);
}

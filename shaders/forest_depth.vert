#version 330 core
layout(location=0) in vec3 aPosition;
layout(location=4) in vec4 aInstance;
layout(location=5) in vec4 aColourYaw;
uniform mat4 uLightVP;
out vec2 vUV;out float vAlpha;out vec3 vWorld;
void main(){float c=cos(aColourYaw.w),s=sin(aColourYaw.w);mat3 r=mat3(c,0,-s,0,1,0,s,0,c);vWorld=aInstance.xyz+r*aPosition*aInstance.w;vUV=vec2(0);vAlpha=1;gl_Position=uLightVP*vec4(vWorld,1);}

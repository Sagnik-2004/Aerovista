#version 330 core
layout(location=0) in vec3 aPosition;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec2 aUV;
layout(location=3) in vec3 aTint;
layout(location=4) in vec4 aInstance;
layout(location=5) in vec4 aColourYaw;
uniform mat4 uRelativeVP;
uniform vec3 uEye;
uniform float uTime,uWind;
out vec3 vWorld,vNormal,vColour;
void main(){
    float c=cos(aColourYaw.w),s=sin(aColourYaw.w);mat3 rotation=mat3(c,0,-s,0,1,0,s,0,c);
    vec3 p=rotation*aPosition*aInstance.w;
    p.x+=sin(uTime+aColourYaw.w+p.y*.2)*pow(max(aPosition.y,0),2)*min(uWind,.65);
    vWorld=aInstance.xyz+p+uEye;vNormal=rotation*aNormal;
    vColour=mix(aColourYaw.rgb,aTint,step(.5,aUV.x));
    gl_Position=uRelativeVP*vec4(aInstance.xyz+p,1);
}

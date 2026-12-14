#version 330 core
layout(location=0) in vec3 aPosition;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec2 aUV;
layout(location=3) in vec4 aPlacement;
layout(location=4) in vec4 aOrientation;
layout(location=5) in vec4 aVariation;
uniform mat4 uRelativeVP;
uniform vec3 uEye,uWind;
uniform float uTime,uRange,uDetailRange;
uniform int uDetail;
out vec3 vWorld,vNormal,vColour;
out vec2 vUV;
void main(){
    vec3 up=normalize(aOrientation.xyz),x=normalize(cross(up,vec3(0,0,1)));
    vec3 z=cross(x,up);float c=cos(aOrientation.w),s=sin(aOrientation.w);mat3 basis=mat3(x*c-z*s,up,x*s+z*c);
    float distance=length(aPlacement.xyz);
    float fade=uDetail!=0?1-smoothstep(uDetailRange*.55,uDetailRange,distance):1-smoothstep(uRange*.65,uRange,distance);
    vec3 blade=aPosition*aPlacement.w;blade.y*=fade;
    float pulse=sin(uTime+aVariation.w)+.35*sin(uTime*2+aVariation.w*1.7);
    vec3 wind=clamp(uWind*.018,vec3(-.15),vec3(.15));wind.y=0;
    vec3 relative=aPlacement.xyz+basis*blade+(wind+vec3(.009,0,.006)*pulse)*aUV.y*aUV.y*fade;
    vWorld=relative+uEye;vNormal=normalize(basis*aNormal);vColour=aVariation.rgb;vUV=aUV;
    gl_Position=uRelativeVP*vec4(relative,1);
}

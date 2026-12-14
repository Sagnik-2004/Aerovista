#version 330 core
in vec2 vUV;
out vec4 fragColour;
uniform sampler2D uScene;
uniform float uExposure;
void main(){
    vec3 x=max(texture(uScene,vUV).rgb,vec3(0))*uExposure;
    vec3 film=clamp((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14),0.0,1.0);
    fragColour=vec4(pow(film,vec3(1.0/2.2)),1);
}

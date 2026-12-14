#version 330 core
layout(location=0) in vec3 aPosition;
layout(location=2) in vec2 aUV;
layout(location=3) in vec4 aColour;
uniform mat4 uLightVP, uModel;
out vec2 vUV;
out float vAlpha;out vec3 vWorld;
void main() {
    vUV = aUV;
    vAlpha = aColour.a;
    vWorld=vec3(uModel*vec4(aPosition,1));
    gl_Position = uLightVP * vec4(vWorld,1);
}

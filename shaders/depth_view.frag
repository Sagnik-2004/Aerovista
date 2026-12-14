#version 330 core
in vec2 vUV;
out vec4 fragColour;
uniform sampler2D uDepth;
void main() {
    float d = texture(uDepth, vUV).r;
    // Amplify the middle 32 m to make wheel/wing clearance visible.
    float grey = clamp(.5 + (d - .5) * 16.0, .04, .94);
    fragColour = vec4(vec3(d >= 1.0 ? 1.0 : grey), 1);
}

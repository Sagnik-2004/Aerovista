#version 330 core
in vec2 vUV;
in float vAlpha;in vec3 vWorld;
uniform vec4 uDamage;
uniform int uMasked, uHasTexture;
uniform float uBaseAlpha, uCutoff;
uniform sampler2D uAlbedo;
void main() {
    if(uDamage.w>0&&distance(vWorld,uDamage.xyz)<uDamage.w)discard;
    if (uMasked != 0) {
        float alpha = uBaseAlpha * vAlpha;
        if (uHasTexture != 0) alpha *= texture(uAlbedo, vUV).a;
        if (alpha < uCutoff) discard;
    }
}

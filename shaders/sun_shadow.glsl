// Shared by the world and imported-material fragment programs.
uniform sampler2DShadow uShadowMap;
uniform mat4 uLightVP;
uniform int uShadowQuality;
uniform float uShadowBias;
float sunVisibility(vec3 world, float nDotL) {
    if (uShadowQuality == 0) return 1.0;
    vec3 p = (uLightVP * vec4(world, 1)).xyz * .5 + .5;
    vec3 border = min(p, 1.0 - p);
    if (min(min(border.x, border.y), border.z) <= 0.0) return 1.0;
    float fade = smoothstep(0.0, .06, min(border.x, border.y)) * smoothstep(0.0, .025, border.z);
    float reference = p.z - uShadowBias * (.10 + .65 * (1.0 - clamp(nDotL, 0.0, 1.0)));
    float visibility;
    if (uShadowQuality == 1) {
        visibility = texture(uShadowMap, vec3(p.xy, reference));
    } else {
        vec2 stepUV = 1.0 / vec2(textureSize(uShadowMap, 0));
        visibility = 0.0;
        for (int y=-1; y<=1; ++y)
            for (int x=-1; x<=1; ++x)
                visibility += texture(uShadowMap, vec3(p.xy + vec2(x,y)*stepUV, reference));
        visibility /= 9.0;
    }
    return mix(1.0, visibility, fade);
}

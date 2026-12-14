#version 330 core
uniform vec3 uRasterOrigin;
layout(location=0) in vec3 aCentre;
layout(location=1) in float aRadius;
layout(location=2) in float aOpacity;
layout(location=3) in float aAngle;
layout(location=4) in vec3 aStreak;
layout(location=5) in vec3 aTint;
layout(location=6) in float aEmissive;
layout(location=7) in float aKind;
layout(location=8) in float aAnimation;
layout(location=9) in float aSeed;
uniform mat4 uViewProjection, uView;
out vec2 vUV;
out vec3 vWorld;
out float vOpacity;
flat out int vRain;
out vec3 vTint;out float vEmissive;out float vAnimation;flat out float vSeed;
void main() {
    const vec2 corners[6] = vec2[](vec2(-1,-1),vec2(1,-1),vec2(1,1),
                                 vec2(-1,-1),vec2(1,1),vec2(-1,1));
    vec2 corner = corners[gl_VertexID];
    vUV = corner;
    float s=sin(aAngle), c=cos(aAngle);
    corner = mat2(c,-s,s,c)*corner;
    vec3 right=vec3(uView[0][0],uView[1][0],uView[2][0]);
    vec3 up=vec3(uView[0][1],uView[1][1],uView[2][1]);
    vRain=aKind>.5?int(aKind+.5):dot(aStreak,aStreak)>.0001?1:0;
    if(vRain==2||vRain==6||vRain==12){
        vec3 normal=normalize(aStreak),tangent=abs(normal.y)>.9?vec3(1,0,0):normalize(cross(vec3(0,1,0),normal));
        vWorld=aCentre+(tangent*corner.x+cross(normal,tangent)*corner.y)*aRadius;
    }else if(vRain==1||vRain==5||vRain==11) {
        vec3 side=cross(aStreak,vec3(uView[0][2],uView[1][2],uView[2][2]));
        side=length(side)>.001?normalize(side):right;
        // Preserve subpixel energy rather than alternating a thin drop on/off.
        float projectedWidth=vRain==11?aRadius:max(length((uView*vec4(aCentre,1)).xyz)*.00055,aRadius);
        vWorld=aCentre+side*vUV.x*projectedWidth+aStreak*vUV.y*.5;
    } else vWorld = aCentre + (right*corner.x+up*corner.y*(vRain==3?1.65:1.0))*aRadius;
    vOpacity = aOpacity;
    if(vRain==1){float width=max(length((uView*vec4(aCentre,1)).xyz)*.00055,aRadius);vOpacity*=aRadius/width;}
    vTint=aTint;vEmissive=aEmissive;vAnimation=aAnimation;vSeed=aSeed;
    gl_Position = uViewProjection*vec4(vWorld-uRasterOrigin,1);
}

#version 330 core
#include "fog.glsl"
#include "boarding_aperture.glsl"
#include "cockpit_displays.glsl"
#include "sun_shadow.glsl"
#include "local_lights.glsl"
uniform vec4 uDamage,uCabinCut;

#include "heightfield.glsl"
#include "water.glsl"
uniform vec4 uLake,uWaterBounds;
uniform float uLakeLevel,uWaterLevel;
#include "airport_surfaces.glsl"
#include "landcover.glsl"
in vec3 vNormal,vWorld,vDayLight,vTint;
in vec2 vUV;
out vec4 fragColour;
uniform vec3 uAmbient;
uniform vec3 uColour,uEye,uSunDirection,uSunColour,uHorizon,uZenith,uLampPosition,uLampDirection;
uniform float uShininess,uUnlit,uSunStrength,uEmission,uTextures,uLighting,uNormals,uWorldUV,uTerrainExtent,uSeaLevel,uTime,uLampStrength;
uniform int uMaterial;
uniform float uRoadExtent;
uniform float uCityNight;
uniform float uWetness;
uniform sampler2D uAlbedo,uGrass,uSand,uRock,uAsphalt,uRoadMask,uArchitecture;
uniform sampler2D uGrassNormal;
void main(){
    if(boardingAperture(vWorld))discard;
    if(uDamage.w>0&&uMaterial!=2&&uMaterial!=3&&distance(vWorld,uDamage.xyz)<uDamage.w)discard;
    if(uCabinCut.w>0&&distance(vWorld,uCabinCut.xyz)<uCabinCut.w)discard;
    if(vTint.z< -2.5){
        vec3 led=vec3(vTint.xy,-vTint.z-3);
        float approach=1-smoothstep(25.,160.,length(uEye-vWorld));
        fragColour=vec4(fogged(led*(uAmbient*.65+uCityNight*(1.4+3.6*approach)),uEye,vWorld),1);return;
    }
    if(vTint.z<-.5){fragColour=vec4(vec3(vTint.xy,-vTint.z-1)*(.04+uCityNight*5),1);return;}
    if(uInstrument!=0){fragColour=vec4(cockpitDisplay(vUV),1);return;}
    vec3 n=normalize(vNormal),albedo=uColour*vTint,reflection=vec3(0);
    if(uUnlit>.5){fragColour=vec4(albedo,1);return;}
    if(uMaterial==2){
        if(airportPaved(vWorld.xz))discard;
        if(vWorld.y<uSeaLevel+.12)discard;
        vec2 lake=(vWorld.xz-uLake.xy)/max(uLake.zw,vec2(1));
        if(max(abs(lake.x),abs(lake.y))<1&&vWorld.y<uLakeLevel+.12)discard;
        float beach=1-smoothstep(uSeaLevel+1,uSeaLevel+9,vWorld.y);
        float stone=max(smoothstep(.07,.35,1-n.y),smoothstep(450,1600,vWorld.y)*.80);
        vec2 uv=vWorld.xz*.10;
        vec3 grass=uTextures>.5?texture(uGrass,vWorld.xz*(1.0/1.4)).rgb*vec3(.70,.75,.62):vec3(.10,.15,.08);
        if(uTerrainExtent>8192)grass=landVariation(grass,vWorld,uEye);
        vec3 rock=uTextures>.5?texture(uRock,vWorld.xz*.04).rgb:vec3(.28,.27,.25);
        vec3 sand=uTextures>.5?texture(uSand,uv).rgb:vec3(.54,.44,.28);
        albedo=mix(mix(grass,rock,stone),sand,beach);
        if(uTextures>.5){float close=1-smoothstep(15,45,length(uEye-vWorld));
            if(close>0){vec3 detail=texture(uGrassNormal,vWorld.xz*(1.0/1.4)).xyz*2-1;
                n=normalize(n+vec3(detail.x,0,detail.y)*.22*close*(1-max(stone,beach)));}}
        if(uTerrainExtent>8192)albedo=terrainBiome(albedo,sand,vWorld,n);
        float road=texture(uRoadMask,vWorld.xz/uRoadExtent+vec2(.5)).r;
        if(uTerrainExtent>8192)road=max(road,districtRoad(vWorld.xz));
        road*=smoothstep(.78,.94,n.y);
        if(road>.01){vec3 asphalt=uTextures>.5?texture(uAsphalt,vWorld.xz*.16).rgb:vec3(.07);albedo=mix(albedo,districtRoadColour(asphalt*.82,vWorld.xz),road);}
    }else if(uMaterial==1&&uTextures>.5)albedo*=texture(uAlbedo,uWorldUV>.5?vWorld.xz*.16:vUV).rgb;
    if(uMaterial==3){
        if(any(greaterThan(abs(vWorld.xz-uWaterBounds.xy),uWaterBounds.zw)))discard;
        float ground=terrainHeight(vWorld.xz,uTerrainExtent),depth=uWaterLevel-ground;
        if(depth<-.12)discard;
        vec3 wave=waveSurface(vWorld.xz,uTime,depth);n=normalize(vec3(-wave.y,1,-wave.z));
        vec3 view=normalize(uEye-vWorld),ray=reflect(-view,n);float f=1-max(dot(n,view),0);f=f*f;f=f*f;
        float foam=oceanFoam(vWorld.xz,uTime,depth,length(wave.yz));
        reflection=mix(uHorizon,uZenith,clamp(ray.y,0,1))*(.035+.965*f)*(1-foam*.8);
        albedo=mix(vec3(.012,.065,.085)*(1-f),vec3(.55,.65,.64),foam*.7);
    }
    if(uMaterial==5){
        vec3 facade=texture(uArchitecture,vUV).rgb;
        albedo=uTextures>.5?architectureSurface(albedo,n,vUV,vWorld,uArchitecture):albedo*vec3(.4);
    }
    if(uMaterial==7||uMaterial==8){
        albedo=uColour*vTint*(uTextures>.5?texture(uAsphalt,vWorld.xz*.16).rgb:vec3(.07));
        vec4 paint=uMaterial==7?airportPaint(vWorld.xz):bridgePaint(vWorld.xz);
        albedo=mix(albedo,paint.rgb,paint.a);
    }
    if(uNormals>.5){fragColour=vec4(n*.5+.5,1);return;}
    float visibility = sunVisibility(vWorld, dot(n, uSunDirection));
    vec3 light=uLighting>.5?mix(uAmbient, vDayLight, visibility):vec3(1);
    if(uLighting>.5&&uMaterial==2)light=uAmbient+uSunColour*uSunStrength*max(dot(n,uSunDirection),0)*visibility;
    if(uLampStrength>.001&&uLighting>.5&&uMaterial!=3){
        vec3 delta=uLampPosition-vWorld;float d=length(delta);vec3 l=delta/max(d,.001);
        float cone=smoothstep(.84,.97,dot(-l,uLampDirection));
        light+=vec3(1,.88,.67)*cone*max(dot(n,l),0.0)*uLampStrength/(1.0+.025*d+.002*d*d);
    }
    float wet=0;
    if(uWetness>0&&(uMaterial==2||uMaterial==7||uMaterial==8)){
        wet=uWetness*smoothstep(.75,.98,n.y)*(uMaterial==2?.4:1.0);
        albedo*=1-wet*.35;
        vec3 view=normalize(uEye-vWorld);float fresnel=pow(1-max(dot(n,view),0.0),4);
        reflection+=mix(uHorizon,uZenith,.35)*wet*(.035+.3*fresnel);
    }
    if(uLighting>.5)light+=localLighting(vWorld,n);
    if(uMaterial==2||uMaterial==7||uMaterial==8)light+=distantLightPools(vWorld,n,uCityNight);
    vec3 colour=albedo*(light+uEmission)+reflection;
    if(uMaterial==1&&uShininess>24.0&&uLighting>.5&&uSunStrength>.001){
        vec3 h=normalize(uSunDirection+normalize(uEye-vWorld));float s=max(dot(n,h),0.0);
        s*=s;s*=s;s*=s;s*=s;s*=s;colour+=uSunColour*s*.12*uSunStrength*visibility;
    }
    if(uMaterial==5)colour+=cityEmission(n,vUV,vWorld,uArchitecture)*uCityNight;
    fragColour=vec4(fogged(colour,uEye,vWorld),1);
}

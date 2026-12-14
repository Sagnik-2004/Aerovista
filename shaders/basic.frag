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
in vec3 vTint;
in vec3 vNormal;
in vec3 vWorld;
in vec2 vUV;
out vec4 fragColour;
uniform vec3 uColour,uEye,uSunDirection,uSunColour,uAmbient,uHorizon,uZenith;
uniform vec3 uLampPosition,uLampDirection;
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
    vec3 n=normalize(vNormal),v=normalize(uEye-vWorld),albedo=uColour*vTint,waterReflection=vec3(0);
    if(uUnlit>0.5){fragColour=vec4(albedo,1);return;}
    if(uMaterial==1&&uTextures>0.5)albedo*=texture(uAlbedo,uWorldUV>0.5?vWorld.xz*.16:vUV).rgb;
    if(uMaterial==2){
        if(airportPaved(vWorld.xz))discard;
        if(vWorld.y<uSeaLevel+.12)discard;
        vec2 lake=(vWorld.xz-uLake.xy)/max(uLake.zw,vec2(1));
        if(max(abs(lake.x),abs(lake.y))<1&&vWorld.y<uLakeLevel+.12)discard;
        float sand=1.0-smoothstep(uSeaLevel+1.0,uSeaLevel+9.0,vWorld.y);
        float rock=max(smoothstep(.16,.50,1.0-n.y),smoothstep(450.0,1600.0,vWorld.y)*.80);
        vec3 grass=vec3(.16,.22,.09),beach=vec3(.54,.44,.28),stone=vec3(.28,.27,.25);
        if(uTextures>0.5){
            grass=texture(uGrass,vWorld.xz*(1.0/1.4)).rgb*vec3(.70,.75,.62);
            beach=texture(uSand,vWorld.xz*.15).rgb*vec3(1.1,1.06,.96);
            vec3 weights=pow(abs(n),vec3(5));weights/=max(weights.x+weights.y+weights.z,.0001);
            stone=texture(uRock,vWorld.yz*.08).rgb*weights.x+texture(uRock,vWorld.xz*.08).rgb*weights.y+texture(uRock,vWorld.xy*.08).rgb*weights.z;
            stone=mix(stone,vec3(.18,.17,.15),.28);
        }
        float variation=.91+.07*sin(vWorld.x*.007)*cos(vWorld.z*.009);
        if(uTerrainExtent>8192)grass=landVariation(grass,vWorld,uEye);
        albedo=mix(mix(grass,stone,rock),beach,sand)*variation;
        if(uTextures>.5){float close=1-smoothstep(20,85,length(uEye-vWorld));
            if(close>0){vec3 detail=texture(uGrassNormal,vWorld.xz*(1.0/1.4)).xyz*2-1;
                n=normalize(n+vec3(detail.x,0,detail.y)*.28*close*(1-max(rock,sand)));}}
        if(uTerrainExtent>8192)albedo=terrainBiome(albedo,beach,vWorld,n);
        float road=texture(uRoadMask,vWorld.xz/uRoadExtent+vec2(.5)).r;
        // The core road texture already contains these city grids. Analytic
        // district roads are only needed for remote islands outside that atlas.
        if(uTerrainExtent>8192)road=max(road,districtRoad(vWorld.xz));
        road*=smoothstep(.78,.94,n.y);
        vec3 asphalt=uTextures>.5?texture(uAsphalt,vWorld.xz*.16).rgb:vec3(.07);
        albedo=mix(albedo,districtRoadColour(asphalt*.82,vWorld.xz),road);
    }
    if(uMaterial==3){
        if(any(greaterThan(abs(vWorld.xz-uWaterBounds.xy),uWaterBounds.zw)))discard;
        float level=uWaterLevel;
        float ground=terrainHeight(vWorld.xz,uTerrainExtent),depth=level-ground;
        if(depth<-.12)discard;
        vec3 wave=waveSurface(vWorld.xz,uTime,depth);n=normalize(vec3(-wave.y,1,-wave.z));
        float footprint=max(length(dFdx(vWorld.xz)),length(dFdy(vWorld.xz)));
        float detail=1-smoothstep(2,18,footprint);
        n=normalize(n+vec3(sin(vWorld.x*.9+uTime*2)*.018,0,cos(vWorld.z*.8-uTime*1.6)*.018)*detail);
        vec3 reflection=reflect(-v,n);vec3 sky=mix(uHorizon,uZenith,pow(max(reflection.y,0),.55));
        float fresnel=.025+.975*pow(1-max(dot(n,v),0),5);
        vec3 water=mix(vec3(.025,.16,.17),vec3(.009,.045,.072),smoothstep(0,20,depth));
        float foam=oceanFoam(vWorld.xz,uTime,depth,length(wave.yz))*(.35+.65*smoothstep(.25,.7,landNoise(vWorld.xz*1.3+uTime*.2)));
        albedo=mix(water*(1-fresnel),vec3(.65,.72,.70),foam);waterReflection=sky*fresnel*(1-foam*.8);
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
    // Texture-derived surface gradients add close-range grain without extra maps.
    if(uTextures>.5&&(uMaterial==2||uMaterial==7||uMaterial==8)){
        float height=dot(albedo,vec3(.2126,.7152,.0722));
        vec3 dpdx=dFdx(vWorld),dpdy=dFdy(vWorld);
        vec3 r1=cross(dpdy,n),r2=cross(n,dpdx);
        float determinant=dot(dpdx,r1);
        float fade=1-smoothstep(50,220,length(uEye-vWorld));
        vec3 gradient=sign(determinant)*(dFdx(height)*r1+dFdy(height)*r2);
        n=normalize(abs(determinant)*n-.11*fade*gradient);
    }
    if(uNormals>0.5){fragColour=vec4(n*.5+.5,1);return;}
    float wet=0;
    if(uWetness>0&&(uMaterial==2||uMaterial==7||uMaterial==8)){
        wet=uWetness*smoothstep(.75,.98,n.y)*(uMaterial==2?.4:1.0);
        wet*=mix(.4,1.0,smoothstep(.35,.7,landNoise(vWorld.xz*.09)));
        albedo*=1-wet*.37;
        if(uMaterial==7||uMaterial==8){vec3 reflected=reflect(-v,n);
            float fresnel=.025+.40*pow(1-max(dot(n,v),0.0),5);
            waterReflection+=mix(uHorizon,uZenith,clamp(reflected.y,0.0,1.0))*wet*fresnel;}
    }
    vec3 light=uAmbient*mix(.48,1.0,n.y*.5+.5);
    float ndl=max(dot(n,uSunDirection),0.0);
    float visibility = sunVisibility(vWorld, ndl);
    light+=uSunColour*uSunStrength*ndl*visibility;
    vec3 h=normalize(uSunDirection+v);
    float roughness=uMaterial==3?.14:uMaterial==2?.93:uMaterial==7||uMaterial==8?.87:uMaterial==5?.48:clamp(sqrt(2/(uShininess+2)),.22,.95);
    roughness=mix(roughness,.25,wet);
    // Filter small, bright specular lobes as normals become subpixel.
    float variance=max(dot(dFdx(n),dFdx(n)),dot(dFdy(n),dFdy(n)));
    roughness=clamp(sqrt(roughness*roughness+min(variance,.25)),.14,1.0);
    float a=roughness*roughness,a2=a*a,nh=max(dot(n,h),0.0),nv=max(dot(n,v),.001);
    float denom=nh*nh*(a2-1)+1;
    float distribution=a2/(3.141593*denom*denom);
    float k=(roughness+1)*(roughness+1)/8;
    float geometry=(nv/(nv*(1-k)+k))*(ndl/(ndl*(1-k)+k));
    float fresnel=.04+.96*pow(1-max(dot(h,v),0.0),5);
    float spec=distribution*geometry*fresnel/max(4*nv*ndl,.001)*ndl*uSunStrength;
    if(uLampStrength>.001&&uLighting>.5){
    vec3 delta=uLampPosition-vWorld;float distance=length(delta);vec3 toLamp=delta/max(distance,.001);
    float cone=smoothstep(.84,.97,dot(-toLamp,normalize(uLampDirection)));
    float lamp=cone*max(dot(n,toLamp),0.0)*uLampStrength/(1.0+.025*distance+.002*distance*distance);
    light+=vec3(1.0,.88,.67)*lamp;
    }
    light+=localLighting(vWorld,n);
    if(uMaterial==2||uMaterial==7||uMaterial==8)light+=distantLightPools(vWorld,n,uCityNight);
    vec3 linear=albedo*(uLighting>.5?light:vec3(1))+uSunColour*spec*visibility*step(.5,uLighting)+albedo*uEmission+waterReflection;
    if(uMaterial==5)linear+=cityEmission(n,vUV,vWorld,uArchitecture)*uCityNight;
    fragColour=vec4(fogged(linear,uEye,vWorld),1);
}

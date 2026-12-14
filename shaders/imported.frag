#version 330 core
#include "fog.glsl"
#include "boarding_aperture.glsl"
#include "sun_shadow.glsl"
#include "local_lights.glsl"
uniform vec4 uCabinCut;
uniform mat4 uBodyInverse;
uniform float uNight,uWindowMinimum;
uniform vec3 uEnvironmentHorizon,uEnvironmentZenith;
uniform int uCabinGlass;
#include "cockpit_displays.glsl"
in vec3 vWorld,vNormal,vLight;
in vec2 vUV;
in vec4 vColour;
out vec4 fragColour;
uniform vec4 uBase;
uniform vec3 uEmissive,uEye,uSunDirection,uSunColour,uAmbient,uLampPosition,uLampDirection;
uniform float uSunStrength,uMetallic,uRoughness,uCutoff,uLampStrength,uNormalScale,uAOStrength;
uniform int uTextures,uLighting,uNormals,uLow,uHasTexture,uAlphaMode,uUnlit,uDoubleSided;
uniform int uHasNormal,uHasMR,uHasAO,uHasEmissive;
uniform sampler2D uAlbedo,uNormalMap,uMRMap,uAOMap,uEmissiveMap;
const float PI=3.14159265;
vec3 mappedNormal(vec3 n){
    vec3 p1=dFdx(vWorld),p2=dFdy(vWorld);vec2 t1=dFdx(vUV),t2=dFdy(vUV);
    vec3 a=cross(p2,n),b=cross(n,p1);
    vec3 t=a*t1.x+b*t2.x,bt=a*t1.y+b*t2.y;
    float scale=inversesqrt(max(max(dot(t,t),dot(bt,bt)),1e-12));
    vec3 local=texture(uNormalMap,vUV).xyz*2-1;local.xy*=uNormalScale;
    return normalize(mat3(t*scale,bt*scale,n)*local);
}
void main(){
    if(boardingAperture(vWorld))discard;
    if(uCabinCut.w>0&&distance(vWorld,uCabinCut.xyz)<uCabinCut.w)discard;
    if(uInstrument==4){
        vec2 p=vec2(vUV.x,1-vUV.y);vec2 q=p-vec2(.5,.48);
        float reticle=displayBox(q,vec2(0),vec2(.12,.006))+displayBox(q,vec2(0),vec2(.006,.045));
        reticle=max(reticle,displayNumber((p-vec2(.04,.76))/vec2(.07,.10),uFlightData.x,3));
        reticle=max(reticle,displayNumber((p-vec2(.60,.76))/vec2(.055,.10),uFlightData.y,5));
        reticle=max(reticle,displayNumber((p-vec2(.05,.15))/vec2(.055,.08),uSystemsData.z*100,3));
        reticle=max(reticle,displayNumber((p-vec2(.67,.15))/vec2(.055,.08),uSystemsData.y*100,3));
        if(uSystemsData.x>.98)for(int i=0;i<3;++i)reticle=max(reticle,displayBox(p,vec2(.43+i*.07,.15),vec2(.018,.008)));
        float a=clamp(reticle,0,1)*.85;fragColour=vec4(vec3(.08,1,.22)*a,a);return;
    }
    if(uInstrument!=0){fragColour=vec4(cockpitDisplay(vUV),1);return;}
    vec4 tex=uHasTexture!=0?texture(uAlbedo,vUV):vec4(1);float alpha=uBase.a*vColour.a*tex.a;
    if(uAlphaMode==1&&alpha<uCutoff)discard;if(uAlphaMode==0)alpha=1;
    vec3 base=uBase.rgb*vColour.rgb*(uTextures!=0?tex.rgb:vec3(1));
    vec3 n=normalize(vNormal);if(uDoubleSided!=0&&!gl_FrontFacing)n=-n;
    if(uTextures!=0&&uHasNormal!=0)n=mappedNormal(n);
    if(uNormals!=0){vec3 c=n*.5+.5;fragColour=vec4(uAlphaMode==2?c*alpha:c,alpha);return;}
    vec3 linear=base;
    if(uLighting!=0&&uUnlit==0){
        float rough=clamp(uRoughness,.22,1),metal=clamp(uMetallic,0,1),ao=1;
        if(uTextures!=0&&uHasMR!=0){vec3 mr=texture(uMRMap,vUV).rgb;rough=clamp(rough*mr.g,.22,1);metal*=mr.b;}
        float variance=max(dot(dFdx(n),dFdx(n)),dot(dFdy(n),dFdy(n)));
        rough=clamp(sqrt(rough*rough+min(variance,.25)),.22,1);
        if(uTextures!=0&&uHasAO!=0)ao=mix(1,texture(uAOMap,vUV).r,uAOStrength);
        vec3 v=normalize(uEye-vWorld),l=normalize(uSunDirection),h=normalize(l+v);
        float nv=max(dot(n,v),.001),nl=max(dot(n,l),0),nh=max(dot(n,h),0),vh=max(dot(v,h),0);
        vec3 f0=mix(vec3(.04),base,metal);vec3 f=f0+(1-f0)*pow(1-vh,5);
        float a=rough*rough,a2=a*a,d=nh*nh*(a2-1)+1;
        float distribution=a2/max(PI*d*d,.00001),k=(rough+1)*(rough+1)/8;
        float geometry=nv/(nv*(1-k)+k)*nl/max(nl*(1-k)+k,.0001);
        vec3 spec=distribution*geometry*f/max(4*nv*nl,.001);
        vec3 diffuse=(1-f)*(1-metal)*base/PI;
        float visibility=sunVisibility(vWorld,nl);
        linear=base*(uAmbient*ao+localLighting(vWorld,n))+(diffuse+spec)*uSunColour*uSunStrength*PI*nl*visibility;
        // A cheap sky-coloured ambient term; this is not a prefiltered environment map.
        vec3 reflected=reflect(-v,n);
        vec3 sky=mix(uEnvironmentHorizon,uEnvironmentZenith,smoothstep(-.05,.75,reflected.y));
        sky=mix(vec3(.065,.075,.055),sky,smoothstep(-.25,.12,reflected.y));
        float fresnel=pow(1-nv,5);vec3 environmentF=f0+(1-f0)*fresnel;
        // Broad sky/ground reflections, roughness filtered, without noisy glitter.
        linear+=sky*environmentF*(.30+.5*(1-rough))*(1-rough*.65)*ao;
        if(uLampStrength>.001){vec3 delta=uLampPosition-vWorld;float distance=length(delta);vec3 lamp=delta/max(distance,.001);linear+=base*vec3(1,.88,.67)*smoothstep(.84,.97,dot(-lamp,uLampDirection))*max(dot(n,lamp),0)*uLampStrength/(1+.025*distance+.002*distance*distance);}
    }
    vec3 emission=uEmissive;
    if(uTextures!=0&&uHasEmissive!=0)emission*=texture(uEmissiveMap,vUV).rgb;
    vec3 body=(uBodyInverse*vec4(vWorld,1)).xyz;
    if(uCabinGlass!=0&&body.y>uWindowMinimum&&body.y<8&&abs(body.x)<5){
        vec3 view=normalize(uEye-vWorld);float edge=pow(1-max(dot(n,view),0),5);
        linear=vec3(.006,.009,.012)+mix(uEnvironmentHorizon,uEnvironmentZenith,.35)*(.025+.10*edge)*(1-uNight*.7);
        emission=vec3(.36,.235,.095)*uNight;alpha=1;
    }
    linear=fogged(linear+emission,uEye,vWorld);
    fragColour=vec4(uAlphaMode==2?linear*alpha:linear,alpha);
}

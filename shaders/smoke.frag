#version 330 core
#include "fog.glsl"
in vec2 vUV;
in vec3 vWorld;
in float vOpacity;
flat in int vRain;
in vec3 vTint;in float vEmissive,vAnimation;flat in float vSeed;
out vec4 fragColour;
uniform mat4 uInverseProjection, uView;
uniform vec3 uEye,uSmokeLight,uRainLight;
uniform sampler2D uOpaqueDepth,uExplosionAtlas;
uniform int uSoft;
vec4 atlasFrame(float frame,float base){
    float f=floor(frame);
    vec2 tile=vec2(mod(base+f,8),floor((base+f)/8));
    // Image cache flips PNG rows for OpenGL. Gutters protect every frame's mips.
    // Sustained soot uses the turbulent upper cloud from either supplied
    // sequence, rather than repeating miniature whole explosions along a stem.
    vec2 sourceUV=vRain==9?vec2(.5,.38)+vec2(vUV.x,-vUV.y)*.26:vec2(vUV.x,-vUV.y)*.5+.5;
    vec2 uv=(tile+(vec2(4)+sourceUV*248)/256)/8;
    uv.y=1-uv.y;
    return texture(uExplosionAtlas,uv);
}
vec4 atlas(float frame){return atlasFrame(frame,vRain==8?32:0);}
void main() {
    float radius2=dot(vUV,vUV),density=0;vec3 colour=vec3(0);float alpha=0;
    if(vRain==7||vRain==8){
        float frame=clamp(vAnimation,0,30.999);vec4 tex=mix(atlas(floor(frame)),atlas(min(floor(frame)+1,31)),fract(frame));
        alpha=tex.a*vOpacity;
        // Preserve dark smoke while hot pixels emit HDR light; soot never glows white.
        float hot=smoothstep(.12,.65,max(tex.r,max(tex.g,tex.b)))*smoothstep(.02,.24,tex.r-tex.b);
        vec3 soot=tex.rgb*.25*(uSmokeLight+vec3(.10));
        colour=mix(soot,tex.rgb*(vec3(.15)+vEmissive),hot);
    }else if(vRain==12){
        if(radius2>1)discard;density=(1-smoothstep(.35,1,radius2))*(.65+.35*sin(vUV.x*13+sin(vUV.y*16)));
        alpha=density*vOpacity;colour=vTint*(uRainLight+vec3(.06));
    }else if(vRain==11){
        float t=clamp((vUV.y+1)*.5,0,1),width=mix(1,.24,t),r=abs(vUV.x)/width;
        if(r>1)discard;
        float tip=1-smoothstep(.80,1,t),shock=.88+.12*cos(t*31.4-vAnimation*2);
        density=exp(-r*r*4)*(1-smoothstep(.65,1,r))*tip*smoothstep(0,.025,t);
        alpha=density*vOpacity;colour=vTint*vEmissive*shock+vec3(.18,.23,.35)*exp(-r*r*30)*tip*vEmissive;
    }else if(vRain==10){
        if(radius2>1)discard;
        density=exp(-radius2*16)+.055*exp(-radius2*4)*(1-smoothstep(.65,1,radius2));
        alpha=density*vOpacity;colour=vTint*vEmissive;
    }else{
        if((vRain==0||vRain==3||vRain==4||vRain==9||vRain==13)&&radius2>=1)discard;
        density=exp(-radius2*3.5)*(1-smoothstep(.65,1,radius2));
        density*=.88+.12*sin(vUV.x*9+sin(vUV.y*7));
        if(vRain==1||vRain==5)density=exp(-vUV.x*vUV.x*3)*(1-smoothstep(.45,1,abs(vUV.y)));
        if(vRain==2||vRain==6){float r=length(vUV),width=max(fwidth(r),vRain==6?.012:.04),angle=atan(vUV.y,vUV.x);float ring=.72+(vRain==6?.012*sin(angle*11+vAnimation):0);density=(1-smoothstep(vRain==6?.012:.05,(vRain==6?.012:.05)+width,abs(r-ring)))*(1-smoothstep(.8,1,r));}
        if(vRain==6)density*=.12+.65*smoothstep(-.1,.8,sin(vUV.x*36+sin(vUV.y*29)*2));
        if(vRain==3){
            float frame=4+mod(vAnimation*4+vSeed,10);
            vec4 tex=mix(atlas(floor(frame)),atlas(floor(frame)+1),fract(frame));
            density=tex.a;
            float hot=smoothstep(.08,.5,max(tex.r,max(tex.g,tex.b)))*smoothstep(.015,.16,tex.r-tex.b);
            colour=tex.rgb*(uSmokeLight+vec3(.08)+hot*vEmissive*1.7);
        }else if(vRain==9){
            float frame=29+1.8*sin(vSeed+vAnimation*.16);
            float base=mod(floor(vSeed),2)*32;
            vec4 tex=mix(atlasFrame(floor(frame),base),atlasFrame(min(floor(frame)+1,31),base),fract(frame));
            // The supplied smoke already contains fine turbulent detail. Sampling
            // it avoids redundant fractal noise over large overlapping quads.
            density=(1-exp(-tex.a*2.4))*(1-smoothstep(.6,1.,radius2));
            vec3 soot=mix(vec3(.008,.010,.012),vec3(.055,.060,.064),clamp(tex.rgb*8,vec3(0),vec3(1)));
            colour=soot*(uSmokeLight*1.3+vec3(.10)+vec3(vEmissive)*vec3(.35,.09,.01));
        }else if(vRain==4){float r=sqrt(radius2);density=(1-smoothstep(.04,.12,abs(r-.72)))*.7;}
        alpha=vOpacity*density;
        if(vRain!=3&&vRain!=9)colour=vRain==1||vRain==2?uRainLight:vRain>=4?uRainLight*vTint*1.6:(uSmokeLight+vec3(vEmissive))*vTint;
    }
    if(uSoft!=0){
        vec2 uv=gl_FragCoord.xy/vec2(textureSize(uOpaqueDepth,0));float depth=texture(uOpaqueDepth,uv).r;
        vec4 view=uInverseProjection*vec4(uv*2-1,depth*2-1,1);float behind=-view.z/view.w,here=-(uView*vec4(vWorld,1)).z;
        alpha*=clamp((behind-here)/(vRain==10?.03:vRain==6?1.2:vRain==2?.015:vRain==7||vRain==8?1.3:.45),0,1);
    }
    alpha*=smoothstep(.08,.45,length(vWorld-uEye));if(alpha<.001)discard;
    fragColour=vec4(fogged(colour,uEye,vWorld)*alpha,alpha);
}

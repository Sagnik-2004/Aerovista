uniform int uLocalLightCount,uLocalShadowEnabled;
uniform vec4 uLocalPosition[8],uLocalColour[8];
uniform sampler2DShadow uLocalShadowMap;
uniform mat4 uLocalLightVP;
uniform vec4 uFirePosition;uniform float uFireStrength;
vec3 localLighting(vec3 world,vec3 n){
    vec3 result=vec3(0);
    for(int i=0;i<8;++i){if(i>=uLocalLightCount)break;vec3 delta=uLocalPosition[i].xyz-world;float d=length(delta),range=uLocalPosition[i].w;
        if(d>=range)continue;vec3 l=delta/max(d,.001);float cutoff=1-smoothstep(range*.65,range,d);
        float down=smoothstep(.05,.35,l.y),attenuation=cutoff*cutoff*down/(1+d*d*.006);
        float visibility=1;
        if(i==0&&uLocalShadowEnabled!=0){vec4 clip=uLocalLightVP*vec4(world,1);vec3 p=clip.xyz/clip.w*.5+.5;
            if(clip.w>0&&all(greaterThan(p,vec3(0)))&&all(lessThan(p,vec3(1)))){vec2 texel=1./vec2(textureSize(uLocalShadowMap,0));visibility=0;for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x)visibility+=texture(uLocalShadowMap,vec3(p.xy+vec2(x,y)*texel,p.z-.0012));visibility/=9;}}
        result+=uLocalColour[i].rgb*attenuation*max(dot(n,l),0)*visibility;
    }
    if(uFireStrength>.001){vec3 delta=uFirePosition.xyz-world;float d=length(delta);
        float fade=1-smoothstep(uFirePosition.w*.5,uFirePosition.w,d);
        result+=vec3(1,.23,.025)*uFireStrength*fade*max(dot(n,delta/max(d,.01)),.12)/(1+d*d*.008);
    }
    return result;
}

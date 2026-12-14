float landHash(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}
float landNoise(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3-2*f);return mix(mix(landHash(i),landHash(i+vec2(1,0)),f.x),mix(landHash(i+vec2(0,1)),landHash(i+vec2(1)),f.x),f.y);}
uniform vec4 uTowns[25]; // centre X/Z, district half span
uniform int uDistrictMask;
float districtRoad(vec2 p){
    if(uDistrictMask==0)return 0.0;
    for(int i=0;i<25;++i){
        if((uDistrictMask&(1<<i))==0)continue;
        vec2 q=p-uTowns[i].xy;
        if(max(abs(q.x),abs(q.y))>uTowns[i].z+18)continue;
        vec2 streets=abs(mod(q+uTowns[i].w*.5,uTowns[i].w)-uTowns[i].w*.5);
        float distance=min(streets.x,streets.y),pixel=max(fwidth(distance),.1);
        float width=uTowns[i].w>145?3.5:uTowns[i].z>800?6:4.5;
        return 1-smoothstep(width-pixel,width+pixel,distance);
    }
    return 0.0;
}
vec3 districtRoadColour(vec3 asphalt,vec2 p){
    if(uDistrictMask==0)return asphalt;
    for(int i=0;i<25;++i){if((uDistrictMask&(1<<i))==0)continue;vec2 q=p-uTowns[i].xy;if(max(abs(q.x),abs(q.y))>uTowns[i].z+18)continue;
        if(uTowns[i].w>145)return asphalt*vec3(2.1,1.6,1.05);
        vec2 lane=abs(mod(q+70,140)-70);float distance=min(lane.x,lane.y),along=lane.x<lane.y?q.y:q.x;
        float centre=paintStripe(distance,.09)*paintStripe(mod(along+12,24)-12,7);
        return mix(asphalt,vec3(.48,.36,.12),centre);
    }return asphalt;
}
vec3 distantLightPools(vec3 p,vec3 normal,float night){
    if(night<.01||normal.y<.5)return vec3(0);float pool=0;
    for(int i=0;i<25;++i){if((uDistrictMask&(1<<i))==0)continue;vec2 q=p.xz-uTowns[i].xy;if(max(abs(q.x),abs(q.y))>uTowns[i].z+30)continue;
        float period=uTowns[i].w>145?320:140;vec2 d=mod(q-7+period*.5,period)-period*.5;pool+=exp(-dot(d,d)/(uTowns[i].w>145?110.:190.))*.8;}
    for(int i=0;i<6;++i){vec2 q=p.xz-uAirports[i].xy;if(q.x<25||q.x>420||q.y< -480||q.y>650)continue;
        const float rows[5]=float[5](-400,-180,80,340,580);for(int row=0;row<5;++row){float dx=min(abs(q.x-(row==3?260.:145.)),abs(q.x-310));float dz=q.y-rows[row];pool+=exp(-(dx*dx+dz*dz)/900.)*.6;}}
    return vec3(1,.74,.42)*pool*night*normal.y;
}
vec3 landVariation(vec3 grass,vec3 world,vec3 eye){
    // Metre-scaled macro variation avoids the old mirrored aerial-image pattern.
    float meadow=landNoise(world.xz*.00065);
    float field=landHash(floor((world.xz+vec2(90,170)) / vec2(260,380)));
    float cultivated=(1-smoothstep(90,310,world.y))*.28;
    vec3 tint=mix(vec3(.66,.77,.51),vec3(1.06,1.04,.76),meadow);
    tint=mix(tint,mix(vec3(.70,.77,.48),vec3(1.12,1.01,.67),field),cultivated);
    return grass*tint;
}
float desertBiome(vec3 p){return smoothstep(41000,49000,p.x)*(1-smoothstep(34000,39000,p.z))*smoothstep(7000,12000,p.z);}
float snowBiome(vec3 p,vec3 n){
    float line=mix(2100.0,620.0,(1-smoothstep(-45000,-32000,p.x))*(1-smoothstep(-27000,-18000,p.z)));
    float slope=smoothstep(.32,.80,n.y);
    // Most fragments are lowland. Do not evaluate mountain detail noise when
    // its blend weight is provably zero (or already saturated).
    if(p.y+160<=line-250||slope==0)return 0.0;
    if(p.y>=line+400)return slope;
    return smoothstep(line-250,line+400,p.y+landNoise(p.xz*.003)*160)*slope;
}
vec3 terrainBiome(vec3 albedo,vec3 sand,vec3 p,vec3 n){
    float desert=desertBiome(p);
    if(desert>0){
        float dune=.90+.10*sin(p.x*.004+landNoise(p.xz*.0006)*4);
        albedo=mix(albedo,sand*mix(vec3(.48,.39,.28),vec3(.70,.60,.46),landNoise(p.xz*.0009))*dune,desert*.94);
    }
    float snow=snowBiome(p,n);
    if(snow>0){float drift=.82+.18*landNoise(p.xz*.003)+.05*landNoise(p.xz*.013);albedo=mix(albedo,vec3(.65,.72,.79)*drift,snow);}
    return albedo;
}
bool architectureHangar(vec3 p){
    if(uExpanded==0)return p.x>38&&p.x<58&&p.z>9&&p.z<35;
    for(int i=0;i<6;++i){vec2 q=p.xz-uAirports[i].xy;if(q.x>115&&q.x<248&&q.y> -9&&q.y<605)return true;}return false;
}
vec3 architectureSurface(vec3 base,vec3 n,vec2 uv,vec3 world,sampler2D facade){
    bool hangar=architectureHangar(world);
    if(hangar){float phase=(abs(n.x)>.5?world.z:world.x)*12;float fade=1-smoothstep(.5,2.5,fwidth(phase));float rib=.88+.12*sin(phase)*fade;return base*vec3(.6,.63,.64)*rib;}
    if(abs(n.y)>.5){
        float seam=abs(fract(world.z*1.4)-.5);
        float fade=1-smoothstep(.3,1.5,fwidth(world.z*1.4));
        return base*(.72-.13*step(.44,seam)*fade);
    }
    return base*texture(facade,uv).rgb;
}

vec3 cityEmission(vec3 n,vec2 uv,vec3 world,sampler2D facade){
    if(architectureHangar(world)||abs(n.y)>.5)return vec3(0);
    vec2 q=fract(uv*4);float window=step(.22,q.x)*step(q.x,.79)*step(.22,q.y)*step(q.y,.79);
    float lit=step(.38,landHash(floor(uv*4)+floor(world.xz*.001)));
    float footprint=max(fwidth(uv.x*4),fwidth(uv.y*4));window=mix(window,.32,smoothstep(.25,1.2,footprint));lit=mix(lit,.62,smoothstep(.25,1.2,footprint));
    return vec3(.6,.38,.12)*window*lit;
}

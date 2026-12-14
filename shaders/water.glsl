uniform vec2 uWaveWind;
uniform float uWaveStrength,uWaterCalm;
uniform vec4 uWaterImpact; // X/Z, seconds after impact, impulse strength
uniform vec4 uWaterBlast; // separate detonation position after the wreck slides
uniform sampler2D uOceanAnimation;
uniform vec2 uWaveEye;
vec4 oceanFrame(vec2 uv,float frame){
    vec2 tile=vec2(mod(frame,4),floor(frame/4));
    vec2 atlas=(tile*100+vec2(2)+fract(uv)*95+vec2(.5))/vec2(400,500);atlas.y=1-atlas.y;
    return textureLod(uOceanAnimation,atlas,0);
}
vec4 suppliedOcean(vec2 uv,float time){
    float frame=mod(time*5,20),a=floor(frame);return mix(oceanFrame(uv,a),oceanFrame(uv,mod(a+1,20)),fract(frame));
}
vec3 waveSurface(vec2 p,float time,float depth){
    vec2 wind=length(uWaveWind)>.1?normalize(uWaveWind):normalize(vec2(.8,.35));
    if(p.y> -17800&&p.y<24000){float riverX=4300+1000*sin(p.y*.00018)+450*sin(p.y*.00053);float channel=1-smoothstep(180,400,abs(p.x-riverX));
        if(channel>0)wind=normalize(mix(wind,normalize(vec2(.18*cos(p.y*.00018)+.2385*cos(p.y*.00053),1)),channel));}
    vec2 crossWind=vec2(-wind.y,wind.x);
    // Metre-scaled gravity-wave dispersion, stable world phase and smaller
    // cross seas. Depth attenuation prevents waves climbing up a beach.
    float a=dot(p,wind)*.11-time*1.04,b=dot(p,normalize(wind+crossWind*.65))*.24-time*1.53;
    float c=dot(p,crossWind)*.57-time*2.37;
    float amplitude=(.38+uWaveStrength*.85)*uWaterCalm;
    float fade=smoothstep(.15,8,depth);
    float h=(sin(a)*.65+sin(b)*.25+sin(c)*.10)*amplitude*fade;
    vec2 gradient=(cos(a)*.0715*wind+cos(b)*.06*normalize(wind+crossWind*.65)+cos(c)*.057*crossWind)*amplitude*fade;
    float close=1-smoothstep(90.,240.,distance(p,uWaveEye));
    if(close>0){vec4 native=suppliedOcean(vec2(dot(p,wind),dot(p,crossWind))/32+vec2(-time*.018,0),time);float detail=(.24+uWaveStrength*.36)*uWaterCalm*fade*close;
        h+=(native.r*2-1)*detail;gradient+=((native.g-.5)*4*wind+(native.b-.5)*4*crossWind)*detail;}
    if(uWaterImpact.w>0&&uWaterImpact.z>=0){vec2 delta=p-uWaterImpact.xy;float r=length(delta),t=uWaterImpact.z;
        float front=exp(-pow((r-t*6)/max(2.,t*.6),2))*exp(-t*.065)*uWaterImpact.w;
        h+=sin(r*.7-t*4.2)*front;gradient+=normalize(delta+vec2(.001))*cos(r*.7-t*4.2)*front*.7;
    }
    if(uWaterBlast.w>0&&uWaterBlast.z>=0){vec2 delta=p-uWaterBlast.xy;float r=length(delta),t=uWaterBlast.z;
        float ring=exp(-pow((r-t*9)/max(2.,t*.5),2))*exp(-t*.065)*uWaterBlast.w*1.4;
        h+=sin(r*.6-t*5.4)*ring;gradient+=normalize(delta+vec2(.001))*cos(r*.6-t*5.4)*ring*.6;
    }
    return vec3(h,gradient);
}
float oceanFoam(vec2 p,float time,float depth,float slope){
    float foam=smoothstep(.09,.28,slope)*(.02+uWaveStrength*.24);
    float close=1-smoothstep(90.,240.,distance(p,uWaveEye));
    if(close>0)foam+=suppliedOcean(p/32+vec2(-time*.018,0),time).a*close*(.08+uWaveStrength*.15);
    foam+= (1-smoothstep(.1,2.4,max(depth,0)))*(.4+.3*sin(p.x*.16+p.y*.12-time*1.7));
    if(uWaterImpact.w>0&&uWaterImpact.z>=0){float r=length(p-uWaterImpact.xy),t=uWaterImpact.z;
        float broken=.35+.35*sin(p.x*.9+sin(p.y*.8)*2)*sin(p.y*1.1+time);
        foam+=exp(-pow((r-t*6)/max(1.,t*.3),2))*exp(-t*.065)*broken;
    }
    if(uWaterBlast.w>0&&uWaterBlast.z>=0){float r=length(p-uWaterBlast.xy),t=uWaterBlast.z;
        float broken=.35+.35*sin(p.x*.9+sin(p.y*.8)*2)*sin(p.y*1.1+time);
        foam+=exp(-pow((r-t*9)/max(1.,t*.3),2))*exp(-t*.05)*broken;
    }
    return clamp(foam,0,1);
}

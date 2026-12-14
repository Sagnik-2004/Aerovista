// Original teaching instruments: live state, not FlightGear's avionics implementation.
uniform int uInstrument;
uniform vec4 uFlightData; // knots, feet MSL, pitch radians, bank radians
uniform vec4 uSystemsData; // gear down fraction, flap fraction, throttle lever, trim
uniform vec4 uControlData; // parking brake, engine switch, lights, actual spool
uniform int uEngineCount;
uniform vec4 uNavigationData; // heading degrees, engine spool, destination bearing, metres
float displayBox(vec2 p,vec2 c,vec2 s){vec2 d=abs(p-c)-s;float edge=max(fwidth(max(d.x,d.y)),.002);return 1-smoothstep(-edge,edge,max(d.x,d.y));}
float displaySegments(vec2 p,int mask){
    float a=0;
    if((mask&1)!=0)a=max(a,displayBox(p,vec2(.5,.9),vec2(.29,.08)));
    if((mask&2)!=0)a=max(a,displayBox(p,vec2(.84,.7),vec2(.08,.16)));
    if((mask&4)!=0)a=max(a,displayBox(p,vec2(.84,.3),vec2(.08,.16)));
    if((mask&8)!=0)a=max(a,displayBox(p,vec2(.5,.1),vec2(.29,.08)));
    if((mask&16)!=0)a=max(a,displayBox(p,vec2(.16,.3),vec2(.08,.16)));
    if((mask&32)!=0)a=max(a,displayBox(p,vec2(.16,.7),vec2(.08,.16)));
    if((mask&64)!=0)a=max(a,displayBox(p,vec2(.5,.5),vec2(.29,.08)));
    return a;
}
float displayDigit(vec2 p,int digit){
    const int masks[10]=int[10](63,6,91,79,102,109,125,7,127,111);
    return displaySegments(p,masks[clamp(digit,0,9)]);
}
float displayNumber(vec2 p,float number,int digits){
    float value=floor(max(number,0)+.5),result=0;
    for(int i=0;i<5;++i){if(i>=digits)break;int d=int(mod(floor(value/pow(10,float(digits-i-1))),10));result=max(result,displayDigit(vec2(p.x-float(i),p.y),d));}
    return result;
}
vec3 cockpitDisplay(vec2 uv){
    vec2 p=vec2(uv.x,1-uv.y);vec3 c=vec3(.006,.009,.012);
    if(uInstrument==1){
        if(p.x>.19&&p.x<.77&&p.y>.21&&p.y<.94){
            vec2 at=p-vec2(.48,.58);float b=uFlightData.w;
            at=mat2(cos(b),-sin(b),sin(b),cos(b))*at;at.y+=uFlightData.z*.55;
            c=at.y>0?vec3(.018,.18,.32):vec3(.23,.105,.025);
            float horizon=1-smoothstep(.002,.005,abs(at.y));c=mix(c,vec3(.75),horizon);
            for(int k=-3;k<=3;++k)if(k!=0){float mark=displayBox(at,vec2(0,float(k)*.09),vec2(k%2==0?.10:.055,.002));c=mix(c,vec3(.8),mark);}
            float wing=displayBox(p,vec2(.40,.58),vec2(.07,.006))+displayBox(p,vec2(.56,.58),vec2(.07,.006));c=mix(c,vec3(1,.7,0),clamp(wing,0,1));
        }
        c=mix(c,vec3(.1,1,.35),displayNumber((p-vec2(.015,.48))/vec2(.052,.085),uFlightData.x,3));
        c=mix(c,vec3(.1,1,.35),displayNumber((p-vec2(.77,.48))/vec2(.045,.085),uFlightData.y,5));
        c=mix(c,vec3(.75),displayNumber((p-vec2(.38,.045))/vec2(.065,.085),uNavigationData.x,3));
    }else if(uInstrument==2){
        vec2 q=p-vec2(.5,.42);float r=length(q);
        float rings=max(1-smoothstep(.002,.005,abs(r-.35)),(1-smoothstep(.002,.004,abs(r-.18)))*.4);
        c+=vec3(.12,.5,.25)*rings;
        float a=radians(uNavigationData.z-uNavigationData.x);vec2 d=vec2(sin(a),cos(a));
        float line=1-smoothstep(.003,.007,abs(q.x*d.y-q.y*d.x));c+=vec3(.7,.03,.6)*line*step(0,dot(q,d))*step(r,.35);
        c=mix(c,vec3(.8),displayBox(q,vec2(0),vec2(.035,.004))+displayBox(q,vec2(0),vec2(.004,.025)));
        c=mix(c,vec3(.1,1,.35),displayNumber((p-vec2(.36,.86))/vec2(.065,.085),uNavigationData.x,3));
        c=mix(c,vec3(.1,1,.35),displayNumber((p-vec2(.36,.06))/vec2(.065,.085),uNavigationData.w*.001,3));
    }else if(uInstrument==5){
        // Gear status changes during travel; three lamps turn green only locked down.
        vec3 gearColour=uSystemsData.x>.98?vec3(.08,.8,.25):uSystemsData.x<.02?vec3(.025):vec3(1,.32,.015);
        for(int i=0;i<3;++i)c=mix(c,gearColour,displayBox(p,vec2(.25+float(i)*.25,.83),vec2(.07,.04)));
        c=mix(c,vec3(.12,.45,.6),displayBox(p,vec2(.5,.64),vec2(.36,.012)));
        c=mix(c,vec3(.12,1,.4),displayBox(p,vec2(.14+.36*uSystemsData.y,.64),vec2(.36*uSystemsData.y,.012)));
        c=mix(c,vec3(.1,1,.35),displayNumber((p-vec2(.33,.46))/vec2(.08,.10),uSystemsData.y*100,3));
        // Brake, engine and lighting annunciators. B / E / L labels sit below.
        for(int i=0;i<3;++i){float on=i==0?uControlData.x:i==1?uControlData.y:uControlData.z;
            c=mix(c,mix(vec3(.035),i==0?vec3(1,.35,.025):vec3(.12,.75,.35),on),displayBox(p,vec2(.25+float(i)*.25,.28),vec2(.065,.035)));}
        c=mix(c,vec3(.6),displaySegments((p-vec2(.21,.10))/vec2(.08,.10),124));
        float e=displaySegments((p-vec2(.46,.10))/vec2(.08,.10),121);c=mix(c,vec3(.6),e);
        c=mix(c,vec3(.6),displayBox(p,vec2(.715,.15),vec2(.004,.05))+displayBox(p,vec2(.75,.105),vec2(.035,.005)));
        c=mix(c,vec3(.85),displayBox(p,vec2(.5+clamp(uSystemsData.w,-.5,.5)*.65,.37),vec2(.007,.024)));
    }else{
        for(int i=0;i<4;++i){if(i>=uEngineCount)break;
            vec2 centre=uEngineCount==4?vec2(.29+float(i%2)*.42,.76-float(i/2)*.35):vec2(uEngineCount==1?.5:.29+float(i)*.42,.66);
            vec2 q=p-centre;float radius=uEngineCount==4?.115:.15,r=length(q);
            c+=vec3(.12,.6,.25)*(1-smoothstep(.002,.005,abs(r-radius)));
            float a=uNavigationData.y*4.7;vec2 d=vec2(sin(a),cos(a));float needle=(1-smoothstep(.003,.006,abs(q.x*d.y-q.y*d.x)))*step(0,dot(q,d))*step(r,radius-.01);c+=vec3(.5)*needle;
        }
        c=mix(c,vec3(.1,1,.35),displayNumber((p-vec2(.33,.12))/vec2(.075,.1),uNavigationData.y*100,3));
    }
    return c;
}

uniform vec4 uAirports[6]; // centre X/Z, runway half width/length
uniform int uExpanded;
uniform int uAirportMask;
float paintStripe(float distance,float width){
    float pixel=max(fwidth(distance),.002);
    return (1-smoothstep(width-pixel,width+pixel,abs(distance)))*min(1,width/pixel);
}
bool airportAt(vec2 p,vec4 airport){
    p-=airport.xy;
    return (abs(p.x)<=airport.z&&abs(p.y)<=airport.w)||
           (p.x>=23&&p.x<=400&&p.y>=-420&&p.y<=620)||
           (p.x>=72&&p.x<=100&&abs(p.y)<=airport.w-90)||
           (p.x>=airport.z&&p.x<=100&&abs(p.y-(airport.w-120))<=22);
}
bool airportPaved(vec2 p){
    if(uExpanded!=0){if(uAirportMask==0)return false;for(int i=0;i<6;++i)if((uAirportMask&(1<<i))!=0&&airportAt(p,uAirports[i]))return true;return false;}
    return (abs(p.x)<=11&&abs(p.y)<=260)||(p.x>=12&&p.x<=50&&p.y>=-5&&p.y<=85)||
           (p.x>=19.5&&p.x<=26.5&&p.y>=40&&p.y<=255)||
           (p.x>=11&&p.x<=23&&p.y>=243.5&&p.y<=256.5)||
           (p.x>=38.5&&p.x<=57.5&&p.y>=9.5&&p.y<=34.5);
}
vec4 airportPaint(vec2 world){
    vec2 p=world;float width=11,end=260;
    if(uExpanded!=0){
        int nearest=0;float distance=1e20;
        for(int i=0;i<6;++i){vec2 delta=world-uAirports[i].xy;float d=dot(delta,delta);if(d<distance){distance=d;nearest=i;}}
        vec4 airport=uAirports[nearest];p-=airport.xy;width=airport.z;end=airport.w;
    }
    float white=paintStripe(abs(p.x)-(width-1),.09)*step(abs(p.y),end-5);
    float centre=paintStripe(p.x,uExpanded!=0?.23:.13);
    float dash=uExpanded!=0?mod(p.y+30,60)-30:mod(p.y-8+7.5,15)-7.5;
    white=max(white,centre*paintStripe(dash,uExpanded!=0?15:3.4)*step(abs(p.y),end-60));
    float threshold=uExpanded!=0?end-35:220;
    float stripe=round(p.x/(uExpanded!=0?3:1.7));
    white=max(white,paintStripe(p.x-stripe*(uExpanded!=0?3:1.7),uExpanded!=0?.8:.43)*paintStripe(abs(p.y)-threshold,uExpanded!=0?18:8)*step(.5,abs(stripe))*step(abs(stripe),uExpanded!=0?5:4));
    float taxiX=uExpanded!=0?86:23,entry=uExpanded!=0?end-120:250;
    float yellow=paintStripe(p.x-taxiX,.11)*step(abs(p.y),end-100);
    yellow=max(yellow,paintStripe(p.y-entry,.11)*step(width,p.x)*step(p.x,taxiX));
    if(uExpanded!=0)yellow=max(yellow,paintStripe(p.y-22,.11)*step(70,p.x)*step(p.x,130));
    if(uExpanded!=0){const float stands[5]=float[5](22,147,287,447,547);for(int i=0;i<5;++i)yellow=max(yellow,paintStripe(p.y-stands[i],.11)*step(100,p.x)*step(p.x,205));}
    // Runway paint is confined to its actual surface. Taxi lines stay on the apron.
    white*=step(abs(p.x),width)*step(abs(p.y),end);
    yellow*=step(width,p.x);
    return white>=yellow?vec4(.75,.77,.71,white):vec4(.74,.45,.05,yellow);
}
vec4 bridgePaint(vec2 world){
    float z=abs(world.y+2200)<abs(world.y-7500)?world.y+2200:world.y-7500;
    float white=paintStripe(abs(z)-8.2,.12);
    float yellow=paintStripe(abs(z)-.24,.10);
    return white>=yellow?vec4(.75,.77,.71,white):vec4(.74,.45,.05,yellow);
}

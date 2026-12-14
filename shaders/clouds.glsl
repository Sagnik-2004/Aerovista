uniform float uCloudCover;
uniform vec3 uCloudOffset;
uniform float uCloudSeed;
float cloudHash(vec2 p) {
    return fract(sin(dot(p,vec2(127.1,311.7))+uCloudSeed)*43758.5453);
}
float cloudNoise(vec2 p) {
    vec2 cell=floor(p),f=fract(p);
    f=f*f*(3.0-2.0*f);
    return mix(mix(cloudHash(cell),cloudHash(cell+vec2(1,0)),f.x),
               mix(cloudHash(cell+vec2(0,1)),cloudHash(cell+vec2(1,1)),f.x),f.y);
}
vec3 cloudedSky(vec3 colour,vec3 ray,vec3 eye,vec3 ambient,vec3 sunColour,float sunStrength) {
    if(uCloudCover<=0.0)return colour;
    float signedHeight=1100.0-eye.y;
    float distance=signedHeight/(abs(ray.y)>.001?ray.y:(ray.y<0?-.001:.001));
    float layerFade=smoothstep(0.0,120.0,abs(signedHeight));
    float horizon=smoothstep(.004,.075,abs(ray.y));
    // Retain a soft interior mist while crossing the deck instead of popping
    // the complete cloud layer off at one exact aircraft altitude.
    float interior=(1.0-layerFade)*smoothstep(.4,.85,uCloudCover)*.65;
    vec3 interiorLight=ambient*1.35+sunColour*sunStrength*.22;
    colour=mix(colour,interiorLight,interior);
    if(distance<=0.0 || distance>180000.0)return colour;
    vec2 p=(eye.xz+ray.xz*distance-uCloudOffset.xz)*.0018;
    float footprint=max(length(dFdx(p)),length(dFdy(p)));
    #ifdef LOW_CLOUDS
    float noise=.68*mix(cloudNoise(p),.5,smoothstep(.3,1.2,footprint));
    noise+=.32*mix(cloudNoise(p*2.1),.5,smoothstep(.3,1.2,footprint*2.1));
    #else
    float noise=.55*mix(cloudNoise(p),.5,smoothstep(.3,1.2,footprint));
    noise+=.27*mix(cloudNoise(p*2.1),.5,smoothstep(.3,1.2,footprint*2.1));
    noise+=.13*mix(cloudNoise(p*4.3),.5,smoothstep(.3,1.2,footprint*4.3));
    noise+=.05*mix(cloudNoise(p*8.7),.5,smoothstep(.3,1.2,footprint*8.7));
    #endif
    float threshold=mix(.86,.22,uCloudCover);
    float edge=max(fwidth(noise),.025);
    float opacity=smoothstep(threshold-edge,threshold+.20+edge,noise)*horizon*layerFade;
    vec3 cloudLight=ambient*1.45+sunColour*sunStrength*mix(.18,.50,noise);
    return mix(colour,cloudLight,opacity*.96);
}

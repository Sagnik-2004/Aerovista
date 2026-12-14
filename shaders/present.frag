#version 330 core
in vec2 vUV;
out vec4 fragColour;
uniform sampler2D uScene;
uniform int uFXAA,uWindowSeat;
vec3 displayColour(vec2 uv){
    return texture(uScene,uv).rgb;
}
vec3 sceneColour(){
    vec3 centre=displayColour(vUV);
    if(uFXAA==0)return centre;
    // Detect display-space edges, including Low. HDR highlights must be tone
    // mapped before contrast tests; otherwise the filter shimmers with exposure.
    vec2 pixel=1.0/vec2(textureSize(uScene,0));
    vec3 nw=displayColour(vUV+vec2(-1,-1)*pixel);
    vec3 ne=displayColour(vUV+vec2(1,-1)*pixel);
    vec3 sw=displayColour(vUV+vec2(-1,1)*pixel);
    vec3 se=displayColour(vUV+vec2(1,1)*pixel);
    vec3 luma=vec3(.299,.587,.114);
    float a=dot(nw,luma),b=dot(ne,luma),c=dot(sw,luma),d=dot(se,luma),m=dot(centre,luma);
    float lo=min(m,min(min(a,b),min(c,d))),hi=max(m,max(max(a,b),max(c,d)));
    if(hi-lo<max(.015,hi*.125))return centre;
    vec2 direction=vec2(-(a+b-c-d),a+c-b-d);
    float reduce=max((a+b+c+d)*.03125,.0078125);
    direction=clamp(direction/(min(abs(direction.x),abs(direction.y))+reduce),vec2(-8),vec2(8))*pixel;
    vec3 first=.5*(displayColour(vUV-direction/6)+displayColour(vUV+direction/6));
    vec3 second=first*.5+.25*(displayColour(vUV-direction*.5)+displayColour(vUV+direction*.5));
    float result=dot(second,luma);
    return result<lo||result>hi?first:second;
}
void main() {
    vec3 colour=sceneColour();
    if(uWindowSeat!=0){vec2 p=(vUV-vec2(.5))*vec2(1.65,2.05);float d=pow(abs(p.x),4)+pow(abs(p.y),4);float edge=smoothstep(.57,.63,d);vec3 trim=mix(vec3(.32,.34,.33),vec3(.12,.14,.14),smoothstep(.62,.73,d));colour=mix(colour,trim,edge);}
    fragColour = vec4(colour,1);
}

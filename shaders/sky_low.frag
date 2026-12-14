#version 330 core
#include "fog.glsl"
#define LOW_CLOUDS
#include "clouds.glsl"
in vec3 vRay;
out vec4 fragColour;
uniform vec3 uSunDirection,uSunColour,uHorizon,uZenith;
uniform float uSunStrength,uNight;
uniform vec3 uEye,uAmbient;
float hash(vec3 p){return fract(sin(dot(p,vec3(127.1,311.7,74.7)))*43758.5453);}
void main(){
    vec3 ray=normalize(vRay);
    float height=sqrt(max(ray.y,0.0));
    vec3 colour=mix(uHorizon,uZenith,height);
    float sun=max(dot(ray,uSunDirection),0.0);
    colour+=uSunColour*uSunStrength*(pow(sun,1800.0)*8.0+pow(sun,60.0)*.06);
    if(uNight>.001){
    vec3 cell=floor(ray*550.0);vec3 f=fract(ray*550.0)-.5;
    float stars=step(.9978,hash(cell))*exp(-dot(f,f)*50.0)*smoothstep(.05,.25,ray.y);
    float footprint=length(dFdx(ray*550.0))+length(dFdy(ray*550.0));
    stars*=1-smoothstep(.8,2.5,footprint); // suppress unresolved, shimmering star cells
    colour+=vec3(stars*uNight*.9);
    }
    colour=cloudedSky(colour,ray,uEye,uAmbient,uSunColour,uSunStrength);
    // Evaluate the same atmosphere over an 8 km sky path.
    vec3 skyPoint=uEye+vec3(ray.x,max(ray.y,0.0),ray.z)*8000.0;
    fragColour=vec4(fogged(colour,uEye,skyPoint),1);
}

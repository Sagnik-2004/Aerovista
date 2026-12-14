uniform int uDoorOpen;
uniform mat4 uDoorFrame;
bool boardingAperture(vec3 world){
    if(uDoorOpen==0)return false;vec3 p=vec3(uDoorFrame*vec4(world,1));
    return p.x< -1.55&&p.x> -2.5&&abs(p.z+14.57049)<.52&&p.y>.110152&&p.y<1.95;
}

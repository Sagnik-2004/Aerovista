#version 330 core
// Direction-only reconstruction avoids subtracting kilometre-sized positions
// after dividing a far-plane point by a tiny w.
uniform vec3 uRayScale;
uniform mat3 uCameraRotation;
out vec3 vRay;
void main(){
    vec2 ndc=vec2((gl_VertexID<<1)&2,gl_VertexID&2)*2.0-1.0;
    vRay=uCameraRotation*(vec3(ndc,1)*uRayScale);gl_Position=vec4(ndc,1,1);
}

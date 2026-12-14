#version 330 core
layout(location=0)in vec3 aPosition;
layout(location=1)in vec3 aNormal;
uniform mat4 uViewProjection,uModel;
uniform mat3 uNormalMatrix;
uniform vec3 uRasterOrigin;
out vec3 vWorld,vNormal;
void main(){vWorld=vec3(uModel*vec4(aPosition,1));vNormal=uNormalMatrix*aNormal;gl_Position=uViewProjection*vec4(vWorld-uRasterOrigin,1);}

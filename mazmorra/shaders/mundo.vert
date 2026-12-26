#version 330 core
#extension GL_ARB_separate_shader_objects : enable
#extension GL_ARB_shading_language_420pack : enable
layout(location=0) in vec3 aPos;
layout(location=1) in vec2 aUV;
layout(location=2) in vec4 aCol;
layout(std140,binding=1) uniform Vista {
  mat4 uVP;
  vec4 uFog;      // inicio, 1/(fin-inicio), luz ambiente, -
  vec4 uLuz[4];   // xyz, 1/radio^2
  vec4 uLuzC[4];
};
layout(std140,binding=2) uniform Objeto { mat4 uModel; vec4 uTint; };
layout(location=0) out vec4 vCol;
layout(location=1) out vec4 vUV;
void main(){
  vec4 w=uModel*vec4(aPos,1.0);
  vec4 p=uVP*w;
  vec3 l=aCol.rgb*uFog.z;
  for(int i=0;i<4;i++){ vec3 d=w.xyz-uLuz[i].xyz; float a=max(0.0,1.0-dot(d,d)*uLuz[i].w); l+=uLuzC[i].rgb*(a*a)*(0.35+0.65*aCol.rgb); }
  vCol=vec4(l,aCol.a)*uTint;
  vUV=vec4(aUV,clamp((p.w-uFog.x)*uFog.y,0.0,1.0),0.0);
  gl_Position=p;
}

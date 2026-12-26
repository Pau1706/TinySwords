#version 330 core
#extension GL_ARB_separate_shader_objects : enable
#extension GL_ARB_shading_language_420pack : enable
layout(location=0) in vec4 vCol;
layout(location=1) in vec4 vUV;
layout(binding=0) uniform sampler2D uTex;
layout(std140,binding=3) uniform Pix { vec4 uFogC; };   // rgb, umbral alfa
layout(location=0) out vec4 oC;
void main(){
  vec4 c=texture(uTex,vUV.xy)*vCol;
  if(c.a<uFogC.a) discard;
  oC=vec4(mix(c.rgb,uFogC.rgb,vUV.z),c.a);
}

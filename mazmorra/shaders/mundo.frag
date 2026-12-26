#version 330 core
#extension GL_ARB_separate_shader_objects : enable
layout(location=0) in vec4 vCol;
layout(location=1) in vec4 vUV;
uniform sampler2D uTex;
uniform vec4 uFogC;    // rgb, umbral alfa
layout(location=0) out vec4 oC;
void main(){
  vec4 c=texture(uTex,vUV.xy)*vCol;
  if(c.a<uFogC.a) discard;
  oC=vec4(mix(c.rgb,uFogC.rgb,vUV.z),c.a);
}

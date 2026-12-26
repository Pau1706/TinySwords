#include "gfx.h"
#include <math.h>
#include <string.h>
int main(){
  if(!gIni()) return 1;
  uint8_t px[64*64*4]; for(int y=0;y<64;y++)for(int x=0;x<64;x++){uint8_t*p=px+(y*64+x)*4;bool k=((x/8)^(y/8))&1;p[0]=k?230:60;p[1]=k?180:40+y*2;p[2]=x*3;p[3]=255;}
  int t=gTextura(64,64,px,false,true); float a=0;
  while(gSigue()){ a+=.02f; gAbre(); for(int s=0;s<2;s++){ gPantalla(s,.1f,.1f,s?.3f:.15f);
    float n=.1f,f=50,h=1/tanf(.5f),as=(float)gAncho[s]/gAlto[s]; float P[16]={h/as,0,0,0,0,h,0,0,0,0,(f+n)/(n-f),-1,0,0,2*f*n/(n-f),0}; gVP(P);
    float c=cosf(a),q=sinf(a),M[16]={c,0,-q,0,0,1,0,0,q,0,c,0,0,0,-4,1}; gModelo(M); gTinte(1,1,1,1); gNiebla(3,8,1,0,0,0); for(int i=0;i<4;i++) gLuz(i,0,0,-3,2,i==0,0,0); gModo(0,1,1,0,.1f); gTex(t);
    V v[36]; int k=0; for(int e=0;e<3;e++)for(int d=-1;d<=1;d+=2){ float o[4][2]={{-1,-1},{1,-1},{1,1},{-1,1}}; int id[6]={0,1,2,0,2,3}; for(int j:id){ float p[3]; p[e]=d; p[(e+1)%3]=o[j][0]; p[(e+2)%3]=o[j][1]; uint8_t l=120+e*60; v[k++]={p[0],p[1],p[2],o[j][0]+1,o[j][1]+1,{l,l,l,255}}; } }
    gSuelto(v,36); gAcaba(s);} gCierra(); }
  gFin(); return 0; }

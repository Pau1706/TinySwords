#ifdef __WIIU__
#include "gfx.h"
#include "mundo_gsh.h"
#include <whb/gfx.h>
#include <whb/proc.h>
#include <gx2/draw.h>
#include <gx2/mem.h>
#include <gx2/registers.h>
#include <gx2/shaders.h>
#include <gx2/sampler.h>
#include <gx2/surface.h>
#include <gx2/texture.h>
#include <gx2/state.h>
#include <gx2/utils.h>
#include <gx2/clear.h>
#include <gx2/event.h>
#include <malloc.h>
#include <coreinit/debug.h>
#include <string.h>
#include <vector>
#include "gfx_estado.inl"
int gAncho[2]={1280,854},gAlto[2]={720,480};
static WHBGfxShaderGroup sh; 
struct Tx{GX2Texture t;int s;}; static std::vector<Tx*> tx; static GX2Sampler smp[4];
static V*din[2]; static int nDin,cual,nAni; static const int MAXA=1<<20; static uint8_t*ani[2]; static const int MAXD=60000;
bool gIni(){
  WHBProcInit(); OSReport("MZ inicio\n"); if(!WHBGfxInit()){OSReport("MZ gfx mal\n");return false;} OSReport("MZ gfx ok\n");
  if(!WHBGfxLoadGFDShaderGroup(&sh,0,MUNDO_GSH)){OSReport("MZ shader mal\n");return false;}
  WHBGfxInitShaderAttribute(&sh,"aPos",0,0,GX2_ATTRIB_FORMAT_FLOAT_32_32_32);
  WHBGfxInitShaderAttribute(&sh,"aUV",0,12,GX2_ATTRIB_FORMAT_FLOAT_32_32);
  WHBGfxInitShaderAttribute(&sh,"aCol",0,20,GX2_ATTRIB_FORMAT_UNORM_8_8_8_8);
  if(!WHBGfxInitFetchShader(&sh)){OSReport("MZ fetch mal\n");return false;} OSReport("MZ fetch ok\n");
  for(int i=0;i<4;i++) GX2InitSampler(&smp[i],(i&2)?GX2_TEX_CLAMP_MODE_WRAP:GX2_TEX_CLAMP_MODE_CLAMP,(i&1)?GX2_TEX_XY_FILTER_MODE_LINEAR:GX2_TEX_XY_FILTER_MODE_POINT);
  for(int i=0;i<2;i++) ani[i]=(uint8_t*)memalign(GX2_UNIFORM_BLOCK_ALIGNMENT,MAXA);
  for(int i=0;i<2;i++) din[i]=(V*)memalign(GX2_VERTEX_BUFFER_ALIGNMENT,MAXD*sizeof(V));
  GX2ColorBuffer*cb=WHBGfxGetTVColourBuffer(); if(cb){gAncho[0]=cb->surface.width;gAlto[0]=cb->surface.height;}
  return true;
}
void gFin(){ WHBGfxShutdown(); WHBProcShutdown(); }
bool gSigue(){ return WHBProcIsRunning(); }
void gAbre(){ WHBGfxBeginRender(); cual^=1; nDin=nAni=0; sv=so=sp=true; }
void gCierra(){ WHBGfxFinishRender(); }
void gPantalla(int c,float r,float g,float b){
  if(c==TELE) WHBGfxBeginRenderTV(); else WHBGfxBeginRenderDRC();
  WHBGfxClearColor(r,g,b,1);
  GX2SetShaderMode(GX2_SHADER_MODE_UNIFORM_BLOCK);
  sv=so=sp=true; GX2SetFetchShader(&sh.fetchShader); GX2SetVertexShader(sh.vertexShader); GX2SetPixelShader(sh.pixelShader);
}
void gAcaba(int c){ if(c==TELE) WHBGfxFinishRenderTV(); else WHBGfxFinishRenderDRC(); }
int gTextura(int w,int h,const uint8_t*px,bool suave,bool rep){
  Tx*t=new Tx; memset(t,0,sizeof *t); t->s=(suave?1:0)|(rep?2:0);
  GX2Texture l; memset(&l,0,sizeof l);
  auto ini=[&](GX2Texture&q,GX2TileMode m){ q.surface.dim=GX2_SURFACE_DIM_TEXTURE_2D;q.surface.width=w;q.surface.height=h;q.surface.depth=1;q.surface.mipLevels=1;q.surface.format=GX2_SURFACE_FORMAT_UNORM_R8_G8_B8_A8;q.surface.aa=GX2_AA_MODE1X;q.surface.use=GX2_SURFACE_USE_TEXTURE;q.surface.tileMode=m;q.viewNumMips=1;q.viewNumSlices=1;q.compMap=0x00010203;
    GX2CalcSurfaceSizeAndAlignment(&q.surface); GX2InitTextureRegs(&q); q.surface.image=memalign(q.surface.alignment,q.surface.imageSize); };
  ini(l,GX2_TILE_MODE_LINEAR_ALIGNED); ini(t->t,GX2_TILE_MODE_DEFAULT);
  for(int y=0;y<h;y++) memcpy((uint8_t*)l.surface.image+y*l.surface.pitch*4,px+y*w*4,w*4);
  GX2Invalidate(GX2_INVALIDATE_MODE_CPU_TEXTURE,l.surface.image,l.surface.imageSize);
  GX2CopySurface(&l.surface,0,0,&t->t.surface,0,0); GX2DrawDone();
  GX2Invalidate(GX2_INVALIDATE_MODE_TEXTURE,t->t.surface.image,t->t.surface.imageSize);
  free(l.surface.image); tx.push_back(t); return tx.size()-1;
}
void gMalla(Malla&m,const V*v,int nv,const uint16_t*i,int ni){
  m.nv=nv;m.ni=ni; m.vb=memalign(GX2_VERTEX_BUFFER_ALIGNMENT,nv*sizeof(V)); memcpy(m.vb,v,nv*sizeof(V)); GX2Invalidate(GX2_INVALIDATE_MODE_CPU_ATTRIBUTE_BUFFER,m.vb,nv*sizeof(V));
  if(ni){ m.ib=memalign(GX2_INDEX_BUFFER_ALIGNMENT,ni*2); memcpy(m.ib,i,ni*2); GX2Invalidate(GX2_INVALIDATE_MODE_CPU_ATTRIBUTE_BUFFER,m.ib,ni*2); }
}
// Los bloques de datos van en un anillo por fotograma, en little-endian (asi los lee la grafica)
static void*bloque(const void*d,int n){
  if(nAni+256>MAXA) nAni=0; uint32_t*q=(uint32_t*)(ani[cual]+nAni); const uint32_t*p=(const uint32_t*)d;
  for(int i=0;i<n/4;i++) q[i]=__builtin_bswap32(p[i]);
  int t=(n+255)&~255; nAni+=t; GX2Invalidate((GX2InvalidateMode)(GX2_INVALIDATE_MODE_CPU|GX2_INVALIDATE_MODE_UNIFORM_BLOCK),q,t); return q; }
static void vuelca(){
  if(sv){GX2SetVertexUniformBlock(1,sizeof gv,bloque(&gv,sizeof gv));sv=false;}
  if(so){GX2SetVertexUniformBlock(2,sizeof go,bloque(&go,sizeof go));so=false;}
  if(sp){GX2SetPixelUniformBlock(3,16,bloque(gp,16));sp=false;} }
void gModo(int m,bool zp,bool ze,bool caras,float corte){
  GX2SetDepthOnlyControl(zp,ze,GX2_COMPARE_FUNC_LEQUAL);
  GX2SetCullOnlyControl(GX2_FRONT_FACE_CCW,FALSE,caras);
  GX2SetColorControl(GX2_LOGIC_OP_COPY,m?0xff:0,FALSE,TRUE);
  if(m) GX2SetBlendControl(GX2_RENDER_TARGET_0,GX2_BLEND_MODE_SRC_ALPHA,m==M_SUMA?GX2_BLEND_MODE_ONE:GX2_BLEND_MODE_INV_SRC_ALPHA,GX2_BLEND_COMBINE_MODE_ADD,TRUE,GX2_BLEND_MODE_ONE,GX2_BLEND_MODE_INV_SRC_ALPHA,GX2_BLEND_COMBINE_MODE_ADD);
  if(gp[3]!=corte){gp[3]=corte;sp=true;}
}
void gTex(int t){ Tx*q=tx[t]; uint32_t u=sh.pixelShader->samplerVarCount?sh.pixelShader->samplerVars[0].location:0; GX2SetPixelTexture(&q->t,u); GX2SetPixelSampler(&smp[q->s],u); }
void gPinta(const Malla&m,int ini,int n){
  vuelca();   GX2SetAttribBuffer(0,m.nv*sizeof(V),sizeof(V),m.vb); if(n<0) n=(m.ni?m.ni:m.nv)-ini; if(n<=0) return;
  if(m.ni) GX2DrawIndexedEx(GX2_PRIMITIVE_MODE_TRIANGLES,n,GX2_INDEX_TYPE_U16,(uint16_t*)m.ib+ini,0,1); else GX2DrawEx(GX2_PRIMITIVE_MODE_TRIANGLES,n,ini,1);
}
void gSuelto(const V*v,int n){
  if(nDin+n>MAXD) n=(MAXD-nDin)/3*3; if(n<=0) return;
  vuelca(); V*d=din[cual]+nDin; memcpy(d,v,n*sizeof(V)); GX2Invalidate(GX2_INVALIDATE_MODE_CPU_ATTRIBUTE_BUFFER,d,n*sizeof(V));
  GX2SetAttribBuffer(0,MAXD*sizeof(V),sizeof(V),din[cual]); GX2DrawEx(GX2_PRIMITIVE_MODE_TRIANGLES,n,nDin,1); nDin+=n;
}
// Personajes: se suben una vez por fotograma (nueva) y se pintan por grupos con los indices fijos de su malla.
static int uDin=-1;
int gSube(const V*v,int nv){ if(nDin+nv>MAXD) return -1; V*d=din[cual]+nDin; memcpy((void*)d,v,nv*sizeof(V)); GX2Invalidate(GX2_INVALIDATE_MODE_CPU_ATTRIBUTE_BUFFER,d,nv*sizeof(V)); int r=nDin; nDin+=(nv+2)/3*3; return r; }
void gDinamica(const V*v,int nv,const Malla&m,int ini,int n,bool nueva){
  if(nueva) uDin=gSube(v,nv); if(uDin<0) return; vuelca();
  GX2SetAttribBuffer(0,MAXD*sizeof(V),sizeof(V),din[cual]); GX2DrawIndexedEx(GX2_PRIMITIVE_MODE_TRIANGLES,n,GX2_INDEX_TYPE_U16,(uint16_t*)m.ib+ini,uDin,1); }
#endif

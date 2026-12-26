#ifndef __WIIU__
#define GL_GLEXT_PROTOTYPES
#include "gfx.h"
#include <SDL.h>
#include <SDL_opengl.h>
#include <SDL_opengl_glext.h>
#include <vector>
#include <string>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gfx_estado.inl"
int gAncho[2]={1280,854},gAlto[2]={720,480};
static SDL_Window*w; static GLuint pr,fb[2],ct[2],vao,vb; static GLuint ub[3]; static bool salir;
static GLuint comp(GLenum t,const char*f){ std::string s; FILE*p=fopen(f,"rb"); char b[4096];size_t n; while((n=fread(b,1,4096,p))>0)s.append(b,n); fclose(p); const char*c=s.c_str(); GLuint q=glCreateShader(t); glShaderSource(q,1,&c,0); glCompileShader(q); GLint ok; glGetShaderiv(q,GL_COMPILE_STATUS,&ok); if(!ok){char l[2000];glGetShaderInfoLog(q,2000,0,l);puts(l);exit(1);} return q; }
bool gIni(){
  SDL_Init(SDL_INIT_VIDEO); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
  w=SDL_CreateWindow("t",0,0,64,64,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN); if(!SDL_GL_CreateContext(w)){puts(SDL_GetError());return false;}
  const char*d=getenv("SHADERS"); std::string s=d?d:"shaders"; pr=glCreateProgram(); glAttachShader(pr,comp(GL_VERTEX_SHADER,(s+"/mundo.vert").c_str())); glAttachShader(pr,comp(GL_FRAGMENT_SHADER,(s+"/mundo.frag").c_str())); glLinkProgram(pr); glUseProgram(pr);
  glGenBuffers(3,ub); for(int i=0;i<3;i++) glBindBufferBase(GL_UNIFORM_BUFFER,i+1,ub[i]);
  glGenFramebuffers(2,fb); for(int i=0;i<2;i++){ GLuint z; glGenTextures(1,&ct[i]); glBindTexture(GL_TEXTURE_2D,ct[i]); glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,gAncho[i],gAlto[i],0,GL_RGBA,GL_UNSIGNED_BYTE,0); glGenRenderbuffers(1,&z); glBindRenderbuffer(GL_RENDERBUFFER,z); glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,gAncho[i],gAlto[i]); glBindFramebuffer(GL_FRAMEBUFFER,fb[i]); glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,ct[i],0); glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,z); }
  glGenVertexArrays(1,&vao); glBindVertexArray(vao); glGenBuffers(1,&vb); for(int i=0;i<3;i++) glEnableVertexAttribArray(i); return true;
}
void gFin(){} bool gSigue(){ return !salir; } void gSalir(){salir=true;}
void gAbre(){} void gCierra(){}
void gFoto(int c,const char*f){ std::vector<uint8_t> b(gAncho[c]*gAlto[c]*3); glBindFramebuffer(GL_FRAMEBUFFER,fb[c]); glPixelStorei(GL_PACK_ALIGNMENT,1); glReadPixels(0,0,gAncho[c],gAlto[c],GL_RGB,GL_UNSIGNED_BYTE,b.data()); FILE*p=fopen(f,"wb"); fprintf(p,"P6 %d %d 255\n",gAncho[c],gAlto[c]); for(int y=gAlto[c]-1;y>=0;y--) fwrite(&b[y*gAncho[c]*3],1,gAncho[c]*3,p); fclose(p); }
void gPantalla(int c,float r,float g,float b){ glBindFramebuffer(GL_FRAMEBUFFER,fb[c]); glViewport(0,0,gAncho[c],gAlto[c]); glDepthMask(1); glClearColor(r,g,b,1); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT); glFrontFace(GL_CCW); }
void gAcaba(int){}
int gTextura(int W,int H,const uint8_t*p,bool s,bool rep){ GLuint t; glGenTextures(1,&t); glBindTexture(GL_TEXTURE_2D,t); glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,W,H,0,GL_RGBA,GL_UNSIGNED_BYTE,p); GLint f=s?GL_LINEAR:GL_NEAREST,r=rep?GL_REPEAT:GL_CLAMP_TO_EDGE; glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,f);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,f);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,r);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,r); return t; }
void gMalla(Malla&m,const V*v,int nv,const uint16_t*i,int ni){ m.nv=nv;m.ni=ni; glGenBuffers(1,&m.a); glBindBuffer(GL_ARRAY_BUFFER,m.a); glBufferData(GL_ARRAY_BUFFER,nv*sizeof(V),v,GL_STATIC_DRAW); if(ni){glGenBuffers(1,&m.b); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,m.b); glBufferData(GL_ELEMENT_ARRAY_BUFFER,ni*2,i,GL_STATIC_DRAW);} }
void gModo(int m,bool zp,bool ze,bool ca,float co){ if(zp||ze){glEnable(GL_DEPTH_TEST);glDepthFunc(zp?GL_LEQUAL:GL_ALWAYS);}else glDisable(GL_DEPTH_TEST); glDepthMask(ze); if(ca){glEnable(GL_CULL_FACE);glCullFace(GL_BACK);}else glDisable(GL_CULL_FACE); if(m){glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,m==M_SUMA?GL_ONE:GL_ONE_MINUS_SRC_ALPHA);}else glDisable(GL_BLEND); gp[3]=co;sp=true;}
void gTex(int t){glBindTexture(GL_TEXTURE_2D,t);}
static void sube(int i,const void*d,int n){glBindBuffer(GL_UNIFORM_BUFFER,ub[i]);glBufferData(GL_UNIFORM_BUFFER,n,d,GL_STREAM_DRAW);}
static void at(){ if(sv)sube(0,&gv,sizeof gv); if(so)sube(1,&go,sizeof go); if(sp)sube(2,gp,16); sv=so=sp=false; glVertexAttribPointer(0,3,GL_FLOAT,0,24,(void*)0);glVertexAttribPointer(1,2,GL_FLOAT,0,24,(void*)12);glVertexAttribPointer(2,4,GL_UNSIGNED_BYTE,1,24,(void*)20); }
void gPinta(const Malla&m,int i,int n){ if(n<0)n=(m.ni?m.ni:m.nv)-i; if(n<=0)return; glBindBuffer(GL_ARRAY_BUFFER,m.a);at(); if(m.ni){glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,m.b);glDrawElements(GL_TRIANGLES,n,GL_UNSIGNED_SHORT,(void*)(size_t)(i*2));}else glDrawArrays(GL_TRIANGLES,i,n); }
void gSuelto(const V*v,int n){ if(n<=0)return; glBindBuffer(GL_ARRAY_BUFFER,vb);glBufferData(GL_ARRAY_BUFFER,n*sizeof(V),v,GL_STREAM_DRAW);at();glDrawArrays(GL_TRIANGLES,0,n); }
void gDinamica(const V*v,int nv,const Malla&m,int ini,int n,bool nueva){ static GLuint q; if(!q) glGenBuffers(1,&q); glBindBuffer(GL_ARRAY_BUFFER,q); if(nueva) glBufferData(GL_ARRAY_BUFFER,nv*sizeof(V),v,GL_STREAM_DRAW); at(); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,m.b); glDrawElements(GL_TRIANGLES,n,GL_UNSIGNED_SHORT,(void*)(size_t)(ini*2)); }
#endif

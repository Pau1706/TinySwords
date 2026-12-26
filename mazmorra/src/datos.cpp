#include "datos.h"
#include "plat.h"
#include <stdlib.h>
std::vector<Tex> tex; Letra letras[2][256]; std::vector<Modelo> mod; std::vector<Persona> pers; int MW,MH,ML; std::vector<Celda> cel; std::vector<Trozo> trozos; std::vector<Llama> llamas; std::vector<Circ> circ; std::vector<Barril> barr; std::vector<Ent> ents; std::vector<Region> regs; std::vector<Son> sons;
static std::vector<uint8_t> D; static const uint8_t*p;
#if defined(__BYTE_ORDER__)&&__BYTE_ORDER__==__ORDER_BIG_ENDIAN__
static const bool GIRA=false;
#else
static const bool GIRA=true;
#endif
static uint32_t u(){ uint32_t v; memcpy(&v,p,4); p+=4; return GIRA?__builtin_bswap32(v):v; }
static float fl(){ uint32_t v=u(); float f; memcpy(&f,&v,4); return f; }
static std::string nom(int n=32){ std::string s((const char*)p); p+=n; return s; }
static void verts(std::vector<V>&v,int n){ v.resize(n); memcpy((void*)v.data(),p,n*24); p+=n*24; if(GIRA) for(auto&q:v){ uint32_t*w=(uint32_t*)&q; for(int i=0;i<5;i++) w[i]=__builtin_bswap32(w[i]); } }
static void inds(std::vector<uint16_t>&v,int n){ v.resize(n); memcpy(v.data(),p,n*2); p+=n*2; if(n&1) p+=2; if(GIRA) for(auto&q:v) q=__builtin_bswap16(q); }
static void grupos(std::vector<Grupo>&g){ int n=u(); g.resize(n); for(auto&q:g){ q.tex=u(); q.ini=u(); q.n=u(); } }
static void modelo(Modelo&m){ grupos(m.g); std::vector<V> v; std::vector<uint16_t> i; verts(v,u()); inds(i,u()); gMalla(m.m,v.data(),v.size(),i.data(),i.size()); }
const Clip&Persona::clip(const char*q)const{ for(auto&x:c) if(!strcmp(x.n,q)) return x; return c[0]; }
int tx(const char*n){ for(size_t i=0;i<tex.size();i++) if(tex[i].n==n) return tex[i].id; pTraza("falta textura %s",n); return tex[0].id; }
int md(const char*n){ for(size_t i=0;i<mod.size();i++) if(mod[i].n==n) return i; pTraza("falta modelo %s",n); return 0; }
int pj(const char*n){ for(size_t i=0;i<pers.size();i++) if(pers[i].n==n) return i; return 0; }
int so(const char*n){ for(size_t i=0;i<sons.size();i++) if(sons[i].n==n) return i; return -1; }
bool carga(){
  if(!pDatos(D)) return false; p=D.data(); if(nom(16)!="MAZMORRA1") return false;
  int n=u(); tex.resize(n); for(auto&t:tex){ t.n=nom(); t.w=u(); t.h=u(); int f=u(); t.id=gTextura(t.w,t.h,p,f&1,f&2); p+=t.w*t.h*4; }
  // la U Latin-1 basta para el castellano
  for(int f=0;f<2;f++){ int k=u(); for(int i=0;i<k;i++){ unsigned c=u(); Letra l; l.x=fl();l.y=fl();l.w=fl();l.h=fl();l.a=fl(); if(c==0x2026) c=1; if(c<256) letras[f][c]=l; } }
  n=u(); mod.resize(n); for(auto&m:mod){ m.n=nom(); modelo(m); }
  n=u(); pers.resize(n); for(auto&q:pers){ q.n=nom(); q.nv=u(); q.nf=u(); q.k=fl(); grupos(q.g); q.c.resize(u()); for(auto&c:q.c){ std::string s=nom(16); strcpy(c.n,s.c_str()); c.ini=u(); c.n_=u(); c.dt=fl(); }
    q.base.resize(q.nv); for(auto&v:q.base){ v.x=v.y=v.z=0; v.u=fl(); v.v=fl(); memcpy(v.c,p,4); p+=4; } inds(q.ix,u()); int t=q.nv*q.nf*3; q.f=(const int16_t*)p; if(GIRA){ int16_t*w=(int16_t*)p; for(int i=0;i<t;i++) w[i]=__builtin_bswap16(w[i]); } p+=t*2; if((t*2)%4) p+=2; gMalla(q.m,q.base.data(),q.nv,q.ix.data(),q.ix.size()); }
  MW=u();MH=u();ML=u(); cel.resize(MW*MH*ML); memcpy((void*)cel.data(),p,cel.size()*8); p+=cel.size()*8;
  n=u(); trozos.resize(n); for(auto&t:trozos){ t.a.x=fl();t.a.y=fl();t.a.z=fl();t.b.x=fl();t.b.y=fl();t.b.z=fl(); modelo(t.m); }
  n=u(); llamas.resize(n); for(auto&l:llamas){ l.p.x=fl();l.p.y=fl();l.p.z=fl();l.t=fl();l.tipo=(int)fl(); }
  n=u(); circ.resize(n); for(auto&c:circ){ c.L=(int)fl();c.x=fl();c.z=fl();c.r=fl(); }
  n=u(); barr.resize(n); for(auto&b:barr){ b.b=fl()>.5f;b.L=(int)fl();b.x=fl();b.z=fl();b.an=fl();b.roto=false; }
  n=u(); ents.resize(n); for(auto&e:ents){ e.t=u();e.L=u();e.x=u();e.z=u();e.d=u();e.p=u(); }
  n=u(); regs.resize(n); for(auto&r:regs){ r.n=nom(); r.zona=u(); r.L=u(); r.nc=u(); r.nl=u(); std::vector<V> v; verts(v,r.nc+r.nl); r.c=V3(0,0,0); for(auto&q:v) r.c=r.c+V3(q.x,q.y,q.z); if(v.size()){ r.c=r.c*(1.f/v.size()); gMalla(r.m,v.data(),v.size(),0,0);} }
  if(p+4<=D.data()+D.size()){ n=u(); sons.resize(n); for(auto&s:sons){ s.n=nom(); s.len=u(); s.bucle=u(); s.d=(const int16_t*)p; if(GIRA){ int16_t*w=(int16_t*)p; for(int i=0;i<s.len;i++) w[i]=__builtin_bswap16(w[i]); } p+=s.len*2; if(s.len&1) p+=2; } }
  pTraza("datos: %d texturas, %d trozos, %d sonidos",(int)tex.size(),(int)trozos.size(),(int)sons.size()); return true; }

#include "juego.h"
struct Voz{ int s; float pos,vel,vi,vd; bool on; }; static Voz vz[20]; static volatile int mus=-1,musN=-1; static float mpos=0; static volatile float mvol=0; static float mul=.75f; static volatile float agT=0; void aplasta(float t){ if(t>agT) agT=t; }
void audioJuego(){ }
static void mezcla(int16_t*o,int n){ static float b[2048]; while(n>0){ int k=n>1024?1024:n; memset(b,0,k*8);
    for(auto&v:vz) if(v.on){ const Son&s=sons[v.s]; for(int i=0;i<k;i++){ int q=(int)v.pos; if(q>=s.len-1){v.on=false;break;} float f=v.pos-q; float x=s.d[q]+(s.d[q+1]-s.d[q])*f; b[i*2]+=x*v.vi; b[i*2+1]+=x*v.vd; v.pos+=v.vel; } }
    if(mus!=musN){ mvol-=k/48000.f*1.2f; if(mvol<=0){ mvol=0; mus=musN; mpos=0; } } else if(mvol<1) mvol=fminf(1,mvol+k/48000.f*.7f);
    static float ag=1; float ob=agT>0?.35f:1; agT-=k/48000.f; if(agT<0) agT=0; ag+=(ob-ag)*(ob<ag?.7f:.06f);
    if(mus>=0){ const Son&s=sons[mus]; for(int i=0;i<k;i++){ int q=(int)mpos; int r=q+1>=s.len?0:q+1; float f=mpos-q,x=(s.d[q]+(s.d[r]-s.d[q])*f)*mvol*mul*ag; b[i*2]+=x; b[i*2+1]+=x; mpos+=22050.f/48000.f; if(mpos>=s.len) mpos-=s.len; } }
    for(int i=0;i<k*2;i++){ float x=b[i]*.8f; if(x>24000) x=24000+(x-24000)*.25f; if(x<-24000) x=-24000+(x+24000)*.25f; o[i]=(int16_t)lim(x,-32700,32700); } o+=k*2; n-=k; } }
void suena(const char*n,float vol,float ton){ int s=so(n); if(s<0) return; pMezcla=mezcla; int j=-1; for(int i=0;i<20;i++) if(!vz[i].on){j=i;break;} if(j<0) j=(int)azar(0,19.9f); vz[j].on=false; vz[j].s=s; vz[j].pos=0; vz[j].vel=ton*22050.f/48000.f; vz[j].vi=vz[j].vd=vol; vz[j].on=true; }
void suenaEn(const char*n,v3 p,float vol,float ton){ v3 d=p-J.p; float l=lon(d); if(l>22) return; int s=so(n); if(s<0) return; float a=vol/(1+l*l*.03f); float x=l>.3f?dot(d*(1/l),derecha(J.yaw)):0; int j=-1; for(int i=0;i<20;i++) if(!vz[i].on){j=i;break;} if(j<0) return; vz[j].s=s; vz[j].pos=0; vz[j].vel=ton*22050.f/48000.f; vz[j].vi=a*(1-.55f*fmaxf(0,x)); vz[j].vd=a*(1+.55f*fminf(0,x)); vz[j].on=true; }
void musica(const char*n){ int s=strcmp(n,"silencio")?so(n):-1; if(s==musN) return; musN=s; pMezcla=mezcla; }

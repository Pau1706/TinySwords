#include "juego.h"
#include <stdlib.h>
#include <algorithm>
Estado est=TITULO; float tEst=0,reloj=0,dtG=0; Jugador J; std::vector<Ene> ene; std::vector<Bola> bolas; std::vector<Chispa> chis; Partida PG; std::vector<float> abr; std::vector<int> entEn; Entrada en; bool hayCal=false,hayPartida=false; int calPaso=0;
v3 hoja={0,.6f,-.8f},hojaF={1,0,0}; float girov=0; bool tajando=false; v3 trazo[12][2]; int nTrazo=0; int cercano=-1; const char*accion=0; int fijado=-1;
float mapYaw=.6f,mapPit=.95f,mapDist=48; v3 mapPan={0,0,0}; std::string cartel,letrero; float tZona=0,tLetrero=0; int itemNuevo=0; float tItem=0,fundido=1,tHerida=0; int regAct=-1; std::vector<std::string> dialogo; int iDial=0,menuP=0; std::vector<short> campo; v3 ojo; float camYaw=0,camPit=0,camRol=0;
float congela=0; v3 hojaV={0,.6f,-.8f},hojaFV={1,0,0}; static v3 rebote={0,0,0}; static float engancha=0,trabada=0; std::vector<Mancha> manchas; std::vector<Destello> dest; static float yawIR=0;
static uint32_t sem=12345; float azar(){ sem=sem*1664525u+1013904223u; return (sem>>8)/16777216.f; } float azar(float a,float b){return a+(b-a)*azar();}
int nivel(float y){ int L=(int)floorf((y+1.2f)/ALTO); return L<0?0:L>=ML?ML-1:L; }
int entCelda(int L,int x,int z){ return (L<0||x<0||z<0||L>=ML||x>=MW||z>=MH)?-1:entEn[(L*MH+z)*MW+x]; }
bool abierta(int L,int x,int z){ Celda*c=celda(L,x,z); if(!c||!c->t) return false; if(c->cierre==C_NO||c->cierre==C_ABISMO) return true; int e=entCelda(L,x,z); return e<0||PG.ab[e]; }
static const int DX[4]={0,1,0,-1},DZ[4]={-1,0,1,0};
static float rampa(int L,const Celda*c,int cx,int cz,float x,float z){ float a=((x-(cx*3+1.5f))*DX[c->d()]+(z-(cz*3+1.5f))*DZ[c->d()])/3; return L*ALTO+(c->k()+.5f+a)*1.5f; }
float suelo(float x,float z,float y,bool&ok){ int cx=(int)floorf(x/3),cz=(int)floorf(z/3); ok=true;
  for(int L=nivel(y);L>=0;L--){ Celda*c=celda(L,cx,cz); if(!c||!c->t){ Celda*u=celda(L+1,cx,cz); if(u&&u->cierre==C_ABISMO) return (L+1)*ALTO-40; ok=false;return y;} if(c->t==T_SUELO) return c->cierre==C_ABISMO||rota(L,cx,cz)?L*ALTO-40:L*ALTO; if(c->t==T_ESC) return rampa(L,c,cx,cz,x,z); if(c->t==T_ESCSUP){ Celda*d=celda(L-1,cx,cz); if(d) return rampa(L-1,d,cx,cz,x,z); } }
  ok=false; return y; }
// puede estar un cuerpo de radio r en (x,z) viniendo de altura y
static bool cabe(float x,float z,float y,float r,bool enemigo){
  static const float ox[8]={1,-1,0,0,.7f,.7f,-.7f,-.7f},oz[8]={0,0,1,-1,.7f,-.7f,.7f,-.7f};
  for(int i=0;i<8;i++){ bool ok; float h=suelo(x+ox[i]*r,z+oz[i]*r,y,ok); if(!ok||h>y+.75f) return false; if(enemigo&&h<y-.75f) return false; }
  int L=nivel(y); if(enemigo){ Celda*c=celda(L,(int)(x/3),(int)(z/3)); if(c&&c->cierre==C_ABISMO) return false; }
  for(auto&c:circ) if(c.L==L){ float dx=x-c.x,dz=z-c.z; if(dx*dx+dz*dz<(c.r+r*.8f)*(c.r+r*.8f)) return false; }
  // puertas y cierres de las casillas cercanas
  int cx=(int)floorf(x/3),cz=(int)floorf(z/3);
  for(int a=-1;a<=1;a++)for(int b=-1;b<=1;b++){ Celda*c=celda(L,cx+a,cz+b); if(!c||c->cierre==C_NO||c->cierre==C_ABISMO) continue; bool ej=(c->d()&1); float px=x-((cx+a)*3+1.5f),pz=z-((cz+b)*3+1.5f); float lo=ej?px:pz,la=ej?pz:px; bool ab=abierta(L,cx+a,cz+b);
    if(c->cierre==C_MURO||c->cierre==C_ZARZA){ if(!ab&&fabsf(lo)<.75f+r&&fabsf(la)<1.6f) return false; continue; }
    if(fabsf(lo)<.36f+r*.6f&&fabsf(la)<1.6f){ if(!ab||fabsf(la)>.75f-r*.55f) return false; } }
  return true; }
static void anda(v3&p,v3 d,float r,bool enemigo){ // desliza por las paredes
  int n=(int)(lon(d)/.12f)+1; d=d*(1.f/n);
  for(int i=0;i<n;i++){ if(cabe(p.x+d.x,p.z+d.z,p.y,r,enemigo)){p.x+=d.x;p.z+=d.z;continue;}
    bool a=cabe(p.x+d.x,p.z,p.y,r,enemigo),b=cabe(p.x,p.z+d.z,p.y,r,enemigo);
    if(a&&fabsf(d.x)>1e-5f) p.x+=d.x; else if(b&&fabsf(d.z)>1e-5f) p.z+=d.z; else {
      // ayuda en los marcos de puerta y pilares: resbala hacia el hueco
      int L=nivel(p.y),cx=(int)floorf(p.x/3),cz=(int)floorf(p.z/3); float l=lon(d); bool hecho=false;
      for(int q=0;q<5&&!hecho;q++){ int x=cx+(q==1)-(q==2),z=cz+(q==3)-(q==4); Celda*c=celda(L,x,z); if(!c||c->cierre==C_NO||!abierta(L,x,z)) continue; bool ej=c->d()&1; float t=ej?(z*3+1.5f-p.z):(x*3+1.5f-p.x); if(fabsf(t)<1.4f&&fabsf(t)>.05f&&fabsf(ej?d.x:d.z)>l*.5f){ float s=(t>0?l:-l); if(ej?cabe(p.x,p.z+s,p.y,r,enemigo):cabe(p.x+s,p.z,p.y,r,enemigo)){ if(ej)p.z+=s; else p.x+=s; hecho=true; } } }
      if(!hecho) for(int s=-1;s<=1&&!hecho;s+=2){ v3 e=V3(-d.z*s,0,d.x*s); if(cabe(p.x+e.x+d.x*.3f,p.z+e.z+d.z*.3f,p.y,r,enemigo)){ bool pil=false; for(auto&c:circ) if(c.L==L&&hypotf(c.x-p.x,c.z-p.z)<c.r+r+.3f) pil=true; if(pil){ p.x+=e.x+d.x*.3f;p.z+=e.z+d.z*.3f; hecho=true; } } }
      if(!hecho) return; } } }
static void saca(v3&p,float r){ int L=nivel(p.y); for(auto&c:circ) if(c.L==L){ float dx=p.x-c.x,dz=p.z-c.z,d=hypotf(dx,dz),m=c.r+r*.8f; if(d<m-.02f){ if(d<.01f){dx=1;dz=0;d=1;} float k=fminf(.08f,m-d)/d; bool ok; suelo(p.x+dx*k,p.z+dz*k,p.y,ok); if(ok){ p.x+=dx*k; p.z+=dz*k; } else { p.x+=dz/d*.08f; p.z-=dx/d*.08f; } } } }
static bool vision(v3 a,v3 b){ v3 d=b-a; float l=lon(d); int n=(int)(l/.5f)+1; for(int i=1;i<n;i++){ v3 q=a+d*((float)i/n); int L=(int)floorf(q.y/ALTO); int x=(int)floorf(q.x/3),z=(int)floorf(q.z/3); Celda*c=celda(L,x,z); if(!c||!c->t) { if(!(L==2&&x>25)) return false; else return false; } if(q.y-L*ALTO>3.f){ Celda*u=celda(L+1,x,z); if(!u||(u->t!=T_HUECO&&u->t!=T_ESCSUP)) return false; } if(!abierta(L,x,z)) return false; } return true; }
void chispas(v3 p,int n,float v,uint32_t col,float s,float g,float t,int m){ for(int i=0;i<n&&chis.size()<260;i++){ Chispa c; c.p=p; c.v=nor(V3(azar(-1,1),azar(-.6f,1),azar(-1,1)))*(v*azar(.3f,1)); c.t=c.t0=t*azar(.5f,1); c.g=g; c.s=s*azar(.6f,1.3f); c.c[0]=col>>24;c.c[1]=col>>16;c.c[2]=col>>8;c.c[3]=col; c.m=m; c.r=azar(0,6); c.vr=azar(-8,8); chis.push_back(c);} }
void di(const char*t){ dialogo.clear(); std::string s; for(const char*q=t;;q++){ if(*q=='|'||!*q){ dialogo.push_back(s); s.clear(); if(!*q) break; } else s+=*q; } iDial=0; est=TEXTO; tEst=0; }
void letr(const char*t,float s){ letrero=t; tLetrero=s; }
const char*nombreItem(int i){ static const char*n[]={"","Llave herrumbrosa","Guantelete del verdugo","Botas del cuervo","Ascua del rey","Frasco de luz","Corazón de ceniza","Hueso tallado"}; return n[i]; }
float explorado(){ int a=0; for(size_t i=0;i<regs.size();i++) a+=PG.ex[i]; return (float)a/regs.size(); }
static const char*LORE[]={"Hubo un rey que quiso que la llama no se apagara nunca.|La llama aceptó. Se alimentó de su corte, de su pueblo, y por último de él.|Tú aún no te has vaciado. Coge la espada. Baja. Sube. Acaba con esto."};
void guarda(){ PG.it=J.it; PG.vmax=J.vmax; PG.fmax=J.fmax; memcpy(PG.mag,"REYH002",8); pGuarda("partida.dat",&PG,sizeof PG); hayPartida=true; }
static void pon(Ene&e,const char*c,bool b,float v=1){ const Clip*n=&pers[e.pj].clip(c); if(e.c==n&&b&&e.buc){e.va=v;return;} e.c=n; e.ta=0; e.buc=b; e.va=v; }
static void estado(Ene&e,int s){ e.e=s; e.te=0; }
void reaparece(bool todos){ bolas.clear(); manchas.clear(); dest.clear(); congela=0; acOlvida();
  std::vector<Ene> v; for(size_t i=0;i<ents.size();i++){ Ent&q=ents[i]; if(q.t>E_REY) continue; bool jefe=(q.t==E_REY)||(q.p&2); if(jefe&&PG.ab[i]) continue;
    Ene e; memset((void*)&e,0,sizeof e); e.t=q.t; e.ent=i; e.p=V3(q.x*3+1.5f,q.L*ALTO,q.z*3+1.5f); e.jefe=jefe; e.yaw=azar(0,6.28f); e.golpe=-1; e.esc=1; e.visto=false;
    static const float VI[]={1,3,1,5,20}; e.vmax=VI[q.t]*((q.p&2)?2.0f:1); if(q.p&2) e.esc=q.t==E_ORCO?1.22f:1.1f; e.vida=e.vlag=e.vmax; e.bt=9;
    static const char*N[]={"zombi0","orco","bruja","elfo","rey"}; char n[16]; strcpy(n,N[q.t]); if(q.t==E_ZOMBI) n[5]='0'+i%3; e.pj=pj(n);
    if(q.t==E_ZOMBI&&(q.p&1)){ e.e=D_DUERME; pon(e,"levanta",false,0); } else { e.e=D_QUIETO; pon(e,"quieto",true); } e.estilo=q.t==E_ORCO&&!jefe?i%3:q.t==E_ELFO||q.t==E_REY?2:1; if(q.t==E_REY) e.yaw=-PI/2; v.push_back(e);
    if(q.t==E_ZOMBI&&(i&1)){ for(int k=0;k<4;k++){ float X=e.p.x+(k<2?(k?1.f:-1.f):0)*1.15f,Z=e.p.z+(k>1?(k&1?1.f:-1.f):0)*1.15f; if(cabe(X,Z,e.p.y,.45f,true)){ Ene z=e; z.p.x=X; z.p.z=Z; z.yaw=azar(0,6); z.pj=pj(i%4==1?"zombi1":"zombi2"); z.c=&pers[z.pj].clip(z.e==D_DUERME?"levanta":"quieto"); v.push_back(z); break; } } } }
  ene=v; fijado=-1; }
static void coloca(int L,int x,int z){ J.p=V3(x*3+1.5f,L*ALTO,z*3+1.5f); for(int d=0;d<4;d++) if(cabe(J.p.x+DX[d]*1.5f,J.p.z+DZ[d]*1.5f,J.p.y,.4f,false)){ J.p.x+=DX[d]*1.5f; J.p.z+=DZ[d]*1.5f; J.yaw=atan2f(DX[d],-DZ[d]); break; } J.vy=0; J.aire=false; J.ret=J.p; }
void nueva(){ memset(&PG,0,sizeof PG); memset((void*)&J,0,sizeof J); J.vmax=10; J.fmax=2; J.frasco=2; J.vida=10; J.agu=1; PG.aL=-1; PG.semilla=(uint32_t)(reloj*7919)^(uint32_t)(en.dir.x.x*1e6f)^sem; acSemilla(); for(auto&b:barr) b.roto=false; std::fill(abr.begin(),abr.end(),0.f); reaparece(true); J.p=V3(4*3+1.5f,ALTO,28*3+1.5f); J.yaw=0; J.ret=J.p; regAct=-1; J.reg=-1; }
static void carga1(){ nueva(); Partida q; if(pCarga("partida.dat",&q,sizeof q)==(int)sizeof q&&!memcmp(q.mag,"REYH002",8)){ PG=q; acSemilla(); J.it=PG.it; J.vmax=PG.vmax; J.fmax=PG.fmax; J.vida=J.vmax; J.frasco=J.fmax; for(size_t i=0;i<abr.size();i++) abr[i]=PG.ab[i]?1:0; if(PG.aL>=0) coloca(PG.aL,PG.ax,PG.az); reaparece(true); } }
// ---------- espada: orientacion del mando ----------
static Estado calVuelve=TITULO; static M3 A0=id3(),Cb=id3(); static int conv=0; static M3 muestra[3]; static v3 macc[3]; struct FCal{ char m[8]; M3 C; int conv; };
static M3 rel(const M3&A,const M3&B,int c){ return c?tra(A)*B:A*tra(B); } // giro del cuerpo desde A hasta B
static v3 ejeDe(const M3&q){ return nor(V3(q.z.y-q.y.z,q.x.z-q.z.x,q.y.x-q.x.y)); }
static void calcula(){ // elige el convenio en el que la gravedad queda quieta en las tres poses
  float err[2]; for(int c=0;c<2;c++){ v3 g[3],m=V3(0,0,0); for(int i=0;i<3;i++){ g[i]=c?por(muestra[i],macc[i]):por(tra(muestra[i]),macc[i]); m=m+g[i]*(1/3.f);} err[c]=0; for(int i=0;i<3;i++) err[c]+=lon(g[i]-m); }
  conv=err[1]<err[0]; v3 ex=ejeDe(rel(muestra[0],muestra[1],conv)),ey=ejeDe(rel(muestra[0],muestra[2],conv))*-1.f; ey=nor(ey-ex*dot(ex,ey)); Cb={ex,ey,cruz(ex,ey)}; A0=muestra[0]; hayCal=true; FCal f; memcpy(f.m,"CAL0002",8); f.C=Cb; f.conv=conv; pGuarda("espada.cal",&f,sizeof f); pTraza("calibra conv=%d err=%.2f %.2f",conv,err[0],err[1]); }
static void embiste(){ // paso corto hacia el enemigo al empezar el tajo
  v3 f=frente(J.yaw); float m=3.7f; int q=-1; for(size_t i=0;i<ene.size();i++){ Ene&e=ene[i]; if(!vivo(e)) continue; v3 v=e.p-J.p; if(fabsf(v.y)>1.5f) continue; v.y=0; float l=lon(v); if(l<m&&dot(nor(v),f)>.7f){m=l;q=i;} } if(q<0||m<1.75f) return; v3 v=ene[q].p-J.p; v.y=0; J.emb=nor(v)*fminf(6.5f,(m-1.5f)*5.5f); }
static void leeHoja(float dt){ v3 ant=hoja; v3 o=hoja,f=hojaF;
  if(en.hayHoja){ o=nor(en.hoja); f=V3(1,0,0); }
  else if(en.mplus&&hayCal){ M3 Q=Cb*rel(A0,en.dir,conv)*tra(Cb); o=nor(por(Q,V3(0,0,-1))); f=nor(por(Q,V3(1,0,0)));
    // el giro del MotionPlus se va yendo; cuando el puntero ve la barra cerca del centro, se corrige solo
    if(en.ir&&fabsf(en.irx)<.35f&&fabsf(o.y)<.45f&&girov<1.5f){ float a=atan2f(o.x,-o.z)+yawIR; yawIR-=lim(angd(a-en.irx*.30f),-.6f,.6f)*lim(dt*1.6f,0,1); } float c=cosf(yawIR),n=sinf(yawIR); auto G=[&](v3 v){ return V3(v.x*c-v.z*n,v.y,v.x*n+v.z*c); }; o=G(o); f=G(f); }
  else if(en.hayEx){ static v3 s={.25f,.55f,-.8f}; v3 q=J.esc>.1f?(hypotf(en.ex,en.ey)>.35f?nor(V3(en.ex,en.ey,-.3f)):nor(V3(.1f,1,-.3f))):nor(V3(.25f+en.ex*1.3f,.35f+en.ey*1.2f,-.75f)); s=nor(mez(s,q,lim(dt*16,0,1))); o=s; f=V3(1,0,0); }
  else if(en.mando){ // sin MotionPlus: inclinacion por gravedad y tajo al dar una sacudida
    static float tg=9; static int l=1; tg+=dt; float m=lon(en.acc); if(m>2.3f&&tg>.5f){tg=0;l=-l;} if(tg<.32f){ float a=mez(-1.3f*l,1.3f*l,tg/.32f); o=nor(V3(sinf(a),.45f-.8f*tg/.32f,-cosf(a))); } else { v3 g=nor(en.acc); v3 q=nor(V3(.2f+lim(g.x,-1,1)*.8f,.2f+lim(-g.z,-1,1)*.9f,-.8f)); o=nor(mez(hoja,q,lim(dt*8,0,1))); } f=V3(1,0,0); }
  else o=nor(V3(.22f,.62f,-.75f));
  hoja=o; hojaF=nor(f-o*dot(f,o)); v3 w=(hoja-ant)*(1/dt); girov=mez(girov,lon(w),.6f);
  static float acum=0; static int id=0; static float lateral=0;
  // rodar: con B, latigazo a un lado
  if((en.b&B_B)&&J.rt<=0&&!J.aire&&!J.bRodo){ float a=atan2f(hoja.x,fmaxf(.35f,-hoja.z)),b=atan2f(ant.x,fmaxf(.35f,-ant.z)); float va=(a-b)/dt; lateral=mez(lateral,va,.5f); float vy=(hoja.y-ant.y)/dt;
    int d=0; if(fabsf(lateral)>10.f&&fabsf(lateral)>fabsf(vy)*1.6f) d=lateral>0?1:-1; else if(en.p&B_IZQ) d=-1; else if(en.p&B_DER) d=1; if(en.porPad&&fabsf(en.mx)>.8f&&J.tb>.05f) d=en.mx>0?1:-1;
    if(d&&J.agu>.15f){ if(J.llevaC) J.caliz-=.5f; J.rt=.62f; J.rd=d; J.agu-=.28f; J.inv=fmaxf(J.inv,.46f); J.bRodo=true; suena("rueda",.8f); } } else if(!(en.b&B_B)) lateral=0;
  trabada=fmaxf(0,trabada-dt); bool puede=trabada<=0&&(J.it&1)&&!J.llevaC&&!(en.b&B_B)&&J.esc<.4f&&J.rt<=0&&J.beb<=0; static float reposo=0;
  if(!tajando){ if(girov>6.2f&&puede){ tajando=true; acum=0; id++; embiste(); suena(J.cargada?"tajoF":"tajo",.7f,azar(.9f,1.1f)); } } else { acum+=girov*dt; if(girov<3.f||!puede){ tajando=false; if(J.cargada&&acum>.7f){ J.cargada=false; J.carga=0; } } }
  J.vs=w; J.salto=acum; (void)reposo;
  // un cambio brusco de sentido es otro tajo
  static v3 dw={0,0,0}; if(tajando){ if(acum>.5f&&dot(nor(w),dw)<-.3f){ id++; acum=0; suena("tajo",.6f,azar(.95f,1.15f)); } dw=nor(w); }
  // carga: espada en alto (hace falta el guantelete)
  if((J.it>>I_GUANTE&1)&&puede&&!tajando){ if(hoja.y>.82f&&girov<2.5f){ if(J.carga<1){ if(J.carga<=0) suena("carga",.6f); J.carga+=dt/.75f; if(J.carga>=1){ J.cargada=true; suena("listo",.8f); pVibra(.25f);} } } else if(!J.cargada) J.carga=fmaxf(0,J.carga-dt*3); }
  // lo que se ve: la hoja se queda trabada en la carne y luego alcanza a la mano; al chocar, rebota
  float vel=congela>0?3.f:engancha>0?16.f:200.f; engancha=fmaxf(0,engancha-dt); if(congela>0) engancha=.16f; rebote=rebote*(1-lim(dt*9,0,1)); hojaV=nor(mez(hojaV,nor(hoja+rebote),lim(dt*vel,0,1))); { v3 q=mez(hojaFV,hojaF,lim(dt*vel,0,1)); hojaFV=nor(q-hojaV*dot(q,hojaV)); }
  for(int i=11;i>0;i--){trazo[i][0]=trazo[i-1][0];trazo[i][1]=trazo[i-1][1];} trazo[0][0]=hojaV*.35f; trazo[0][1]=hojaV; if(tajando){ if(nTrazo<12)nTrazo++; } else if(nTrazo>0) nTrazo--;
  J.rot=(float)id; }
// ---------- combate ----------
static void rompe(int i){ PG.ab[i]=1; }
static void brasas(v3 p,v3 d,int n,float v,bool polvo){ for(int i=0;i<n&&chis.size()<420;i++){ Chispa c; c.p=p; c.v=(nor(d)+V3(azar(-.5f,.5f),azar(-.3f,.6f),azar(-.5f,.5f)))*(v*azar(.3f,1.1f)); c.t=c.t0=azar(.18f,.55f); c.g=4.5f; c.s=azar(.0025f,.0075f); c.r=c.vr=0; c.m=-2; c.c[0]=255; c.c[1]=170+(int)azar(0,70); c.c[2]=70+(int)azar(0,120); c.c[3]=255; chis.push_back(c); }
  if(polvo) for(int i=0;i<4;i++) chispas(p,1,1.1f,0x4a443c90u,.12f,-.4f,.5f,-3); }
void hacedano(Ene&e,float d,v3 dir,v3 corte,int fu){
  v3 r=derecha(J.yaw),f=frente(J.yaw); float cl=lon(corte); v3 w=cl>.01f?corte*(1/cl):V3(.8f,-.3f,0); v3 cw=r*w.x+V3(0,w.y,0); v3 p=e.p+V3(0,1.22f*e.esc,0)-nor(dir)*.28f;
  bool rota=false; if(e.e!=D_GOLPE) e.combo=0; e.combo++;
  if(e.vida>e.vlag||e.tbar<=0) e.vlag=e.vida; e.vida-=d; e.tbar=3.2f; if(e.tsum<=0) e.dsum=0; e.dsum+=d; e.tsum=1.6f; e.visto=true; e.flash=.05f; bool cae=e.vida<=0;
  // parón, cuerpo doblado hacia donde va el corte, empujon
  congela=fmaxf(congela,cae?(e.jefe?.30f:.15f):fu==2?.20f:fu||rota?.13f:.075f); e.bd=nor(dir*(w.y<-.75f?-.7f:.10f)+cw*1.1f); e.bd.y=0; e.bt=.03f; e.bA=(fu||rota||cae?1.05f:.72f)*(e.jefe?.6f:1)*(e.t==E_REY?.7f:1); e.tw=-w.x*(e.jefe?.5f:.95f); { v3 la=V3(cw.x,0,cw.z); float peso=e.t==E_REY?.55f:e.jefe?.7f:1; e.emp=(la*(fu?10.5f:8.6f)+dir*(w.y<-.7f?1.6f:fu?3.f:1.3f))*peso; }
  J.patada=V3(w.x*.030f,w.y*.022f-.008f,-w.x*.045f)*(fu?1.7f:1.f); pVibra(cae||fu?.26f:.13f); aplasta(fu||cae?.5f:.28f);
  Destello z; z.p=p; z.a=atan2f(w.y,w.x); z.t=z.t0=fu?.15f:.10f; z.l=fu?2.6f:1.7f; z.c=e.t==E_REY||J.cargada?0xffc070ffu:0xfff0e4ffu; dest.push_back(z);
  brasas(p,cw*1.1f+dir*.35f,fu||cae?46:22,fu||cae?9.f:6.5f,true);
  static int nc=0; char n[12]; nc=(nc+1+(int)azar(0,2.5f))%5; strcpy(n,"corte0"); n[5]='0'+nc; if(fu==2) suenaEn("critico",e.p,1.15f,azar(.96f,1.04f)); else if(fu||cae) suenaEn(azar()<.5f?"corteF0":"corteF1",e.p,1.1f,azar(.94f,1.05f)); else suenaEn(n,e.p,1.0f,azar(.93f,1.07f)); if(e.t==E_REY) suenaEn("choque",e.p,.35f,.7f);
  bool zo=e.t==E_ZOMBI; const char*gr=zo?"zgime":"ogime"; float to=e.t==E_BRUJA?1.6f:azar(.9f,1.15f);
  if(cae){ e.muerto=true; suenaEn(zo?"zmuere":"omuere",e.p,.8f,e.t==E_BRUJA?1.5f:azar(.9f,1.05f)); suenaEn("ceniza",e.p,.9f,e.jefe?.7f:1); e.tbar=.5f; e.des=0;
    if(e.t!=E_REY){ estado(e,D_TUMBA); pon(e,"tumba",false,1.05f); e.emp=dir*7.f+cw*2.6f; e.emp.y=0; e.valt=2.6f+fmaxf(0,w.y)*2.2f; e.yaw=atan2f(-dir.x,-dir.z); } else { estado(e,D_MUERE); pon(e,"aturde",false,.35f); }
    if(e.jefe){ PG.ab[e.ent]=1; letr(e.t==E_REY?"EL REY DESCANSA":"PRESA ABATIDA",5); suena("victoria"); musica("silencio"); } else if(azar()<.16f&&J.frasco<J.fmax){ J.frasco++; letr("+1 frasco",1.5f); } return; }
  if(e.jefe&&(e.e==D_AVISO||e.e==D_ATACA||e.e==D_CARGA)&&!fu) return; // un jefe no suelta el golpe por un tajo suelto
  // encadenas tajos mientras se recoloca; al tercero o cuarto se rehace y vuelve a cubrirse
  static const float VE[4]={.50f,.46f,.42f,.36f}; int mx=e.t==E_REY?3:4; estado(e,D_GOLPE); e.abre=VE[e.combo>4?3:e.combo-1]; if(e.combo>=mx){ e.abre=.22f; e.duro=.9f; e.emp=e.emp*.6f+dir*(e.t==E_REY?5.f:9.f); } if(zo||e.t==E_BRUJA) pon(e,"golpe2",false,1.3f); else pon(e,"quieto",true); if(azar()<.5f) suenaEn(gr,e.p,.7f,to); }
float anguloHoja(){ return atan2f(hoja.y,hoja.x); }
void dano(float d,v3 de,Ene*q,bool blo,float ang){ if(J.inv>0||est!=JUEGO) return; v3 a=de-J.p; a.y=0; a=nor(a); float c=dot(a,frente(J.yaw));
  if(blo&&J.esc>.45f&&c>.1f){ float mag=hypotf(hoja.x,hoja.y),cr=ang>90?PI/2:fabsf(angd((anguloHoja()-ang)*2))/2; bool bien=ang>90||(mag>.38f&&cr>.50f);
    if(bien){ bool justo=J.tesc<.30f; suena("parada",justo?1:.85f,justo?1.08f:azar(.86f,.96f)); if(!justo) suena("choque",.5f,azar(.8f,.95f)); pVibra(justo?.35f:.22f); congela=justo?.12f:.07f; aplasta(.3f); v3 p=J.p+V3(0,1.35f,0)+frente(J.yaw)*.75f; brasas(p,V3(0,.4f,0),justo?40:22,6,false); Destello z; z.p=p; z.a=ang>90?.6f:ang; z.t=z.t0=.12f; z.l=1.3f; z.c=0xffe8b0ffu; dest.push_back(z); J.patada=V3(azar(-.02f,.02f),-.02f,azar(-.03f,.03f)); rebote=V3(cosf(ang>90?0:ang),sinf(ang>90?0:ang),0)*.35f; J.emb=a*-2.2f; J.inv=.22f;
      if(q){ q->serie=0; q->fase=0; q->combo=0; estado(*q,D_GOLPE); q->abre=justo?.62f:.48f; if(q->t==E_ZOMBI) pon(*q,"golpe2",false,1.2f); else pon(*q,"quieto",true); q->bd=ang<90?nor(derecha(J.yaw)*(cosf(ang)>0?-1.f:1.f)+a*.25f):nor(a); q->bt=0; q->bA=.55f; q->tw=ang<90?.5f*(cosf(ang)>0?-1:1):0; v3 la=ang<90?derecha(J.yaw)*(-cosf(ang)*6.f):V3(0,0,0); q->emp=a*(ang<90?1.3f:4.f)+la; q->cd=.15f; }
      return; }
    static float av=-9; if(reloj-av>6){ av=reloj; letr("Cruza tu hoja con la suya",1.8f); } suena("rompeg",.7f); }
  J.vida-=d; J.inv=.75f; J.emb=a*-3.5f; if(J.llevaC) J.caliz-=.35f; tHerida=1; J.tem=.3f; J.beb=0; pVibra(.4f); suena("herida",.9f,azar(.95f,1.05f));
  if(J.vida<=0){ J.vida=0; est=MUERTO; tEst=0; PG.muertes++; musica("silencio"); suena("muerte"); } }
bool vence(int){return false;}
void camposActualiza(){ static int ult=-1; int L=nivel(J.p.y),x=(int)(J.p.x/3),z=(int)(J.p.z/3); static float t=0; t-=dtG; int k=(L*MH+z)*MW+x; if(k==ult&&t>0) return; ult=k; t=.5f; campo.assign(cel.size(),-1); static std::vector<int> q; q.clear(); q.push_back(k); campo[k]=0;
  for(size_t i=0;i<q.size();i++){ int u=q[i],l=u/(MW*MH),cz=u/MW%MH,cx=u%MW; if(campo[u]>=14) continue; for(int d=0;d<4;d++){ int X=cx+DX[d],Z=cz+DZ[d],M=l; Celda*c=celda(M,X,Z),*o=celda(l,cx,cz); if(!c||!c->t) continue; if(c->cierre==C_ABISMO||!abierta(M,X,Z)) continue;
      if(c->t==T_ESCSUP||o->t==T_ESCSUP||c->t==T_HUECO||o->t==T_HUECO){ if(c->t==T_ESCSUP&&o->t==T_SUELO){ M=l-1; } else continue; } else if(o->t==T_ESC&&o->k()==2&&o->d()==d) continue;
      int v=(M*MH+Z)*MW+X; if(campo[v]<0){campo[v]=campo[u]+1;q.push_back(v);} }
    Celda*o=celda(l,cx,cz); if(o->t==T_ESC&&o->k()==2){ int X=cx+DX[o->d()],Z=cz+DZ[o->d()]; int v=((l+1)*MH+Z)*MW+X; if(celda(l+1,X,Z)&&celda(l+1,X,Z)->t&&campo[v]<0){campo[v]=campo[u]+1;q.push_back(v);} } } }
static v3 haciaJ(Ene&e){ // direccion hacia el jugador por el laberinto
  v3 d=J.p-e.p; d.y=0; int L=nivel(e.p.y),x=(int)(e.p.x/3),z=(int)(e.p.z/3); int k=(L*MH+z)*MW+x; Celda*c0=celda(L,x,z); if(c0&&c0->t==T_ESCSUP){ L--; k-=MW*MH; c0=celda(L,x,z);} if(campo[k]<=1&&lon(d)<5) return nor(d);
  if(lon(d)<7&&vision(e.p+V3(0,1,0),J.p+V3(0,1,0))) return nor(d);
  int m=campo[k]<0?999:campo[k]; v3 o=V3(0,0,0); for(int i=0;i<4;i++) for(int l=L-1;l<=L+1;l++){ Celda*c=celda(l,x+DX[i],z+DZ[i]); if(!c||!c->t) continue; int v=campo[(l*MH+z+DZ[i])*MW+x+DX[i]]; if(v>=0&&v<m){ m=v; o=V3((x+DX[i])*3+1.5f,0,(z+DZ[i])*3+1.5f)-V3(e.p.x,0,e.p.z); } } return lon(o)>.01f?nor(o):V3(0,0,0); }
static void golpea(Ene&e,float alc,float d,float ang=99){ v3 v=J.p-e.p; float dy=v.y; v.y=0; float l=lon(v); if(l<alc*e.esc+.35f&&fabsf(dy)<1.6f&&dot(nor(v),V3(sinf(e.yaw),0,cosf(e.yaw)))>.45f) dano(d,e.p,&e,true,ang); }
static void lanza(Ene&e,int n,int tipo){ v3 o=e.p+V3(0,1.45f*e.esc,0); for(int i=0;i<n;i++){ Bola b; v3 d=nor(J.p+V3(0,1.15f,0)-o); float a=(i-(n-1)*.5f)*.28f; d=V3(d.x*cosf(a)-d.z*sinf(a),d.y,d.x*sinf(a)+d.z*cosf(a)); b.p=o+d*.7f; b.v=d*(tipo?7.5f:6.f); b.t=5; b.mia=false; b.dueno=&e-&ene[0]; b.tipo=tipo; bolas.push_back(b);} suenaEn("bola",e.p,.9f); }
static const float ANG[5]={0,PI,-PI/2,-PI/4,-3*PI/4}; static const float GUA[4]={0,PI/2,PI/4,3*PI/4}; static void pon(Ene&,const char*,bool,float);
static void prepara(Ene&e){ static const char*A[5]={"a0","a1","a2","a3","a4"}; int d=(int)azar(0,4.99f); if(d==e.dir) d=(d+1+(int)azar(0,2.9f))%5; e.dir=d; e.ang=ANG[d]; estado(e,D_AVISO); pon(e,A[d],false,1); suenaEn("aviso",e.p,.7f,e.fase==6?.8f:1); }
static void cubre(Ene&e){ static const char*G[4]={"g0","g1","g2","g3"}; int g=(int)azar(0,3.99f); if(fabsf(GUA[g]-e.gang)<.01f) g=(g+1)&3; e.gang=GUA[g]; estado(e,D_GUARDA); pon(e,G[g],true,1); }
static bool turno(Ene&e){ for(auto&o:ene) if(&o!=&e&&vivo(o)&&(o.t==E_ZOMBI)==(e.t==E_ZOMBI)&&(o.e==D_AVISO||o.e==D_ATACA)&&lon(o.p-J.p)<7) return false; return true; }
static bool enJefe=false; static std::vector<Ene> invoca;
static void piensa(Ene&e,float dt){
  e.bt+=dt; e.tbar=fmaxf(0,e.tbar-dt); e.tsum=fmaxf(0,e.tsum-dt); e.tpost+=dt; if(e.tpost>4.5f) e.post=fmaxf(0,e.post-dt*1.5f); if(e.tbar<2.6f) e.vlag=mez(e.vlag,e.vida,lim(dt*5,0,1)); e.te+=dt; e.ta+=dt*e.va; e.flash=fmaxf(0,e.flash-dt); float dur=(e.c->n_-1)*e.c->dt; bool fin=e.ta>=dur; if(e.buc){ if(dur>0) while(e.ta>=dur) e.ta-=dur; } else if(fin) e.ta=dur-.0001f;
  if(e.e==D_MUERTO) return; v3 em=e.emp*dt; e.emp=e.emp*(1-lim(dt*(e.e==D_TUMBA?3.2f:7.5f),0,1)); if(e.alt>0||e.valt>0){ e.valt-=9.5f*dt; e.alt+=e.valt*dt; if(e.alt<=0){ e.alt=0; e.valt=0; if(e.muerto) suenaEn("caecuerpo",e.p,.7f,azar(.9f,1.1f)); } } if(lon(em)>.001f) anda(e.p,em,.4f,true); if(e.e!=D_DUERME) saca(e.p,.42f);
  v3 v=J.p-e.p; float dy=fabsf(v.y); v.y=0; float l=lon(v); if(l>26&&e.e<=D_VA&&!e.jefe) return;
  float ay=atan2f(v.x,v.z); auto mira=[&](float w){ float d=angd(ay-e.yaw); e.yaw=angd(e.yaw+lim(d,-w*dt,w*dt)); };
  static const float VEL[]={1.35f,1.9f,1.3f,2.7f,2.0f},ALC[]={1.5f,2.1f,9,2.2f,2.9f},DAN[]={2,3,2,3,3};
  bool vivo=est==JUEGO; e.cd-=dt; bool zo=e.t==E_ZOMBI;
  switch(e.e){
  case D_DUERME: if(vivo&&l<4.2f&&dy<2){ estado(e,D_LEVANTA); pon(e,"levanta",false); suenaEn("zgime",e.p,1,.7f); e.yaw=ay; } break;
  case D_LEVANTA: mira(2); if(fin){ estado(e,D_VA); e.visto=true; } break;
  case D_QUIETO: pon(e,"quieto",true); if(vivo&&dy<2.5f&&(l<(e.jefe?11:zo?8:10))&&((e.t==E_REY&&J.p.x>25.2f)||(e.t!=E_REY&&vision(e.p+V3(0,1.4f,0),J.p+V3(0,1.4f,0))))){ e.visto=true; estado(e,D_VA); e.cd=azar(.3f,1); suenaEn(zo?"zgime":"ogime",e.p,.9f,e.t==E_BRUJA?1.7f:azar(.85f,1.1f)); if(e.t==E_REY){ letr("REY HUECO",4); suena("rugido"); musica("jefe"); } else if(e.jefe){ letr(e.t==E_ORCO?"VERDUGO DE LAS CLOACAS":"EL ASTADO",4); suena("rugido",.8f,1.2f); musica("jefe"); } } break;
  case D_VA:{ if(!vivo) break; if(!e.jefe&&l>18){ estado(e,D_QUIETO); break; } int k=(nivel(e.p.y)*MH+(int)(e.p.z/3))*MW+(int)(e.p.x/3); if(e.t!=E_REY&&campo[k]<0&&l>4){ pon(e,"quieto",true); if(e.te>4) estado(e,D_QUIETO); break; }
    bool ve=dy<1.2f&&vision(e.p+V3(0,1.2f,0),J.p+V3(0,1.2f,0));
    if(e.t==E_BRUJA){ mira(4); if(ve&&l<10&&e.cd<=0){ estado(e,D_CARGA); pon(e,"carga",false,1.4f); suenaEn("cargab",e.p,.8f); break; } v3 d=l<4.5f?nor(v)*-1.f:(l>8||!ve)?haciaJ(e):V3(0,0,0); if(lon(d)>.1f){ pon(e,"anda",true,l<4.5f?-1:1); anda(e.p,d*(VEL[2]*dt),.4f,true);} else pon(e,"quieto",true); if(e.ta<0) e.ta+=dur; break; }
    float al=ALC[e.t]*e.esc; if(ve&&l<al){ mira(5); pon(e,"quieto",true);
      if(e.cd<=0){ bool t=turno(e); float pg=e.estilo==0?.12f:e.estilo==2?.70f:.50f; if(e.t==E_ORCO&&e.estilo==2) pg=.85f;
        if(zo){ if(t){ estado(e,D_AVISO); e.fase=0; pon(e,"ataca",false,.62f); } else e.cd=azar(.2f,.6f); }
        else if(!t||(e.serie<2&&azar()<pg)){ e.serie++; cubre(e); } else { e.serie=0; e.fase=e.t==E_ELFO?1+(azar()<.35f):e.t==E_REY?(e.vida<e.vmax*.4f?2:azar()<.55f?1:0):azar()<(e.estilo==0?.6f:.3f)?1:0; prepara(e); } } }
    else { v3 d=haciaJ(e); mira(6); if(lon(d)>.01f){ float a=atan2f(d.x,d.z); float g=angd(a-e.yaw); e.yaw=angd(e.yaw+lim(g,-6*dt,6*dt)); }
      if(e.t==E_REY&&e.cd<=0&&l>5&&ve){ float r=e.vida/e.vmax; if(r<.75f&&azar()<.5f){ estado(e,D_CARGA); pon(e,"lanza",false,.75f); suenaEn("cargab",e.p); break; } if(azar()<.6f){ e.fase=6; prepara(e); break; } e.cd=1; }
      bool corre=(e.t==E_ELFO||e.t==E_REY)&&l>5; pon(e,corre?"corre":"anda",true,zo?1.f:corre?1:1.1f); float vv=VEL[e.t]*(corre?1.6f:1)*e.esc; v3 s=V3(0,0,0); for(auto&o:ene) if(&o!=&e&&o.e<D_MUERE){ v3 q=e.p-o.p; float m=lon(q); if(m<1.1f&&m>.01f) s=s+q*((1.1f-m)/m); } anda(e.p,(d+s)*(vv*dt),.42f,true); }
    if(azar()<dt*.12f) suenaEn(zo?"zgime":"ogime",e.p,.5f,azar(.8f,1.2f)); } break;
  case D_AVISO:{ mira(e.fase==6?5:3.2f); if(zo){ if(e.te>.02f){ estado(e,D_ATACA); e.dio=false; e.va=.95f; } break; }
    if(e.ta>.295f) e.ta=.295f; float t=(e.t==E_ELFO?.62f:e.t==E_REY?.66f:.82f)*(e.serie==9?.62f:1)+(e.fase==6?.15f:0); if(e.te>t){ estado(e,D_ATACA); e.dio=false; e.ta=.30f; suenaEn("tajoG",e.p,.9f,azar(.95f,1.1f)); } } break;
  case D_ATACA:{ float al=ALC[e.t]+.55f,da=DAN[e.t]; if(zo){ if(!e.dio&&e.te>.62f){e.dio=true;suenaEn("tajo",e.p,.5f,.7f);golpea(e,1.7f,da);} if(e.te<.6f) mira(1.5f); if(fin){ estado(e,D_VA); e.cd=azar(.6f,1.3f); } break; }
    if(e.te<.16f&&l>1.9f) anda(e.p,V3(sinf(e.yaw),0,cosf(e.yaw))*((e.fase==6?17.f:4.2f)*dt),.42f,true);
    if(!e.dio&&e.te>.095f){ e.dio=true; golpea(e,al,da,e.ang); if(e.e!=D_ATACA) break; }
    if(e.te>.42f&&(e.fase==1||e.fase==2)){ e.fase--; prepara(e); e.serie=9; break; }
    if(fin){ estado(e,D_VA); e.serie=0; e.cd=azar(.5f,1.2f)*(e.jefe?.7f:1); } } break;
  case D_GUARDA:{ e.duro=fmaxf(0,e.duro-dt); mira(5); if(l>2.5f*e.esc) anda(e.p,nor(v)*(1.5f*dt),.42f,true); else if(l<1.5f) anda(e.p,nor(v)*(-1.4f*dt),.42f,true); else { float s=sinf(reloj*.9f+e.ent)>0?1:-1; anda(e.p,V3(-v.z,0,v.x)*(s*.45f*dt/fmaxf(l,.1f)),.42f,true); }
    float cada=e.t==E_ORCO?1.25f:.85f; bool rapido=(e.t!=E_ORCO||e.estilo==2)&&tajando&&J.salto<.2f&&e.te>.3f&&azar()<dt*2.2f; // los buenos mueven la guardia al verte venir
    if(rapido||e.te>cada||l>4.8f){ if(l<4.5f&&(e.duro>0||!turno(e)||(e.serie<3&&azar()<.45f))){ e.serie++; cubre(e); } else { estado(e,D_VA); e.cd=0; e.serie=2; } } } break;
  case D_TUMBA: if(e.muerto){ if(e.te>.40f) e.des+=dt/1.55f; if(e.des>0&&e.des<.9f) for(int k=0;k<3;k++) if(azar()<dt*45){ chispas(e.p+V3(azar(-.4f,.4f),e.alt+azar(.1f,1.4f),azar(-.4f,.4f)),1,.9f,0xffa050ffu,.022f,-1.4f,1.2f); chispas(e.p+V3(azar(-.4f,.4f),e.alt+azar(.1f,1.4f),azar(-.4f,.4f)),1,.5f,0x30282890u,.09f,-.8f,1.1f,-3); } if(e.des>=1) estado(e,D_MUERTO); break; } if(fin){ if(e.te>1.7f){ estado(e,D_LEVANTA); pon(e,"levanta",false,1.25f); } } if(e.te>.36f&&e.te-dt<=.36f){ suenaEn("caecuerpo",e.p,.9f,azar(.9f,1.1f)); chispas(e.p+V3(0,.15f,0),10,1.6f,0x504840a0u,.22f,.5f,.6f,-3); } break;
  case D_GOLPE: mira(2.5f); if(e.te>e.abre){ if(zo||e.t==E_BRUJA){ estado(e,D_VA); e.cd=fminf(fmaxf(e.cd,.1f),.5f); } else if(e.duro>0||azar()<(e.estilo==0?.25f:e.estilo==2?.75f:.55f)){ e.serie=1; cubre(e); } else { estado(e,D_VA); e.cd=.05f; e.serie=2; } } break;
  case D_ATURDE: if(e.te>.4f){ estado(e,D_VA); e.cd=.4f; } break;
  case D_CARGA: mira(5); if(e.te>(e.t==E_REY?.85f:1.25f)){ lanza(e,e.t==E_REY?(e.vida<e.vmax*.4f?5:3):1,e.t==E_REY); estado(e,D_LANZA); if(e.t==E_BRUJA) pon(e,"lanza",false); } break;
  case D_LANZA: if(e.te>.7f){ estado(e,D_VA); e.cd=azar(1.4f,2.6f); } break;
  case D_MUERE: if(e.te>1.3f) e.des+=dt/2.6f; if(e.des>0&&e.des<.95f) for(int k=0;k<6;k++) if(azar()<dt*50) chispas(e.p+V3(azar(-.5f,.5f),azar(.1f,2.3f),azar(-.5f,.5f)),1,1.1f,0xff8030ffu,.03f,-1.6f,1.6f); if(e.des>=1){ estado(e,D_MUERTO); } break; }
  if(e.t==E_REY&&e.e<D_MUERE&&e.vida<e.vmax*.5f&&e.tcampo==0){ e.tcampo=1; suena("rugido"); int n=0; for(auto&o:ene) (void)o,n++; for(int s=-1;s<=1;s+=2){ Ene z=e; z.t=E_ZOMBI; z.pj=pj(s<0?"zombi1":"zombi2"); z.p=V3(13*3+1.5f,3*ALTO,5*3+1.5f+s*9); z.vida=z.vmax=z.vlag=1; z.jefe=false; z.esc=1; z.e=D_LEVANTA; z.te=0; z.c=&pers[z.pj].clip("levanta"); z.ta=0; z.va=1; z.buc=false; z.golpe=-1; z.flash=0; z.tcampo=1; invoca.push_back(z);} }
}
static void ataca(){ if(!tajando||J.salto<.25f) return; float az=atan2f(hoja.x,fmaxf(.3f,-hoja.z)); int id=(int)J.rot; v3 w=J.vs; float dir=atan2f(w.y,w.x); float da=J.cargada?2.5f:(girov<8.5f?.6f:girov<15?1.f:1.3f);
  v3 f=frente(J.yaw),r=derecha(J.yaw);
  for(auto&e:ene){ if(!vivo(e)) continue; if(e.golpe==id) continue; v3 v=e.p-J.p; if(fabsf(v.y)>1.8f) continue; v.y=0; float l=lon(v); if(l>2.55f+(e.esc-1)+(e.t==E_REY?.5f:0)) continue; float a=atan2f(dot(v,r),dot(v,f)); if(fabsf(a)>1.25f||fabsf(angd(a-az))>.42f+.35f/fmaxf(l,.6f)) continue;
    e.golpe=id; v3 em=nor(v);
    if(e.e==D_GOLPE&&e.combo>=(e.t==E_REY?3:4)&&e.t!=E_ZOMBI&&e.t!=E_BRUJA&&!J.cargada){ suena("choque",.9f,azar(.9f,1.1f)); pVibra(.2f); brasas(e.p+V3(0,1.3f,0)-em*.5f,em*-1.f,14,5,false); e.combo=0; e.duro=.9f; cubre(e); rebote=w*(-.05f); if(lon(rebote)>.8f) rebote=nor(rebote)*.8f; tajando=false; trabada=.15f; continue; }
    if(e.e==D_GUARDA){ float d=fabsf(angd((dir-e.gang)*2))/2; if(d>.66f&&!J.cargada){ suena("choque",1,azar(.9f,1.1f)); suena("parada",.35f,.75f); pVibra(.25f); brasas(e.p+V3(0,1.3f,0)-em*.5f,em*-1.f,20,5,false); trabada=.20f; { v3 la=r*cosf(dir); e.emp=(la*1.6f+em*.8f); e.te=0; } if(turno(e)&&azar()<(e.jefe?.75f:.55f)){ e.fase=0; e.serie=9; prepara(e); } else if(azar()<.5f) cubre(e); tajando=false; rebote=w*(-.055f); if(lon(rebote)>.8f) rebote=nor(rebote)*.8f; congela=.05f; J.patada=V3(-dir*0,.03f,.05f*(w.x>0?1:-1)); Destello z; z.p=e.p+V3(0,1.3f,0)-em*.5f; z.a=dir+PI/2; z.t=z.t0=.12f; z.l=1.2f; z.c=0xffe0a0ffu; dest.push_back(z); continue; } }
    if(e.e==D_DUERME) da*=2; if((J.it>>I_FUEGO&1)&&J.cargada) da+=1.5f; bool dor=e.e==D_DUERME; hacedano(e,da,em,w,J.cargada||dor); (void)dor; }
  for(auto&b:bolas) if(!b.mia){ v3 v=b.p-(J.p+V3(0,1.3f,0)); if(lon(v)<1.9f&&dot(nor(v),f)>.4f){ b.mia=true; b.v=nor(b.v)*-11.f; if(b.dueno<(int)ene.size()) b.v=nor(ene[b.dueno].p+V3(0,1.2f,0)-b.p)*11.f; suena("parada",.7f,1.3f); chispas(b.p,10,3,0xb0a0ffffu,.05f,0,.4f); } }
  for(auto&b:barr) if(!b.roto&&b.L==nivel(J.p.y)){ v3 v=V3(b.x-J.p.x,0,b.z-J.p.z); if(lon(v)<2.3f&&dot(nor(v),f)>.45f){ b.roto=true; suenaEn("madera",V3(b.x,J.p.y,b.z)); chispas(V3(b.x,J.p.y+.5f,b.z),9,3.5f,0xffffffffu,1,9,1.1f,md("astilla")); if(azar()<.22f&&J.vida<J.vmax){ J.vida=fminf(J.vmax,J.vida+2); letr("Un poco de calor…",1.5f); suena("cura",.6f);} } }
  // cierres que se rompen con el tajo cargado
  if(J.cargada) for(size_t i=0;i<ents.size();i++) if((ents[i].t==E_MURO||ents[i].t==E_ZARZA)&&!PG.ab[i]&&ents[i].L==nivel(J.p.y)){ v3 c=V3(ents[i].x*3+1.5f,J.p.y,ents[i].z*3+1.5f),v=c-J.p; if(lon(v)<3.3f&&dot(nor(v),f)>.5f){ if(ents[i].t==E_MURO){ rompe(i); suena("piedra"); pVibra(.5f); J.tem=.5f; for(int k=0;k<5;k++) chispas(c+V3(azar(-1,1),.5f+k*.5f,azar(-1,1)),6,4,0xffffffffu,1,9,1.4f,md("trozo")); chispas(c+V3(0,1.2f,0),30,2,0x504c44b0u,.5f,-.4f,1.8f); } else if(J.it>>I_FUEGO&1){ rompe(i); suena("fuego"); for(int k=0;k<6;k++) chispas(c+V3(azar(-1,1),k*.5f,azar(-1,1)),9,1.5f,0xff8020ffu,.3f,-3,1.4f); } else { suena("choque",.6f,.7f); letr("El acero no basta. Hace falta fuego.",2.5f); } } }
  if(J.cargada&&(J.it>>I_FUEGO&1)&&J.salto>.5f){ Bola b; b.p=J.p+V3(0,1.2f,0)+f*.8f; b.v=f*13.f; b.t=1.1f; b.mia=true; b.dueno=-1; b.tipo=2; bool ya=false; for(auto&q:bolas) if(q.tipo==2&&q.t>.7f) ya=true; if(!ya){ bolas.push_back(b); suena("fuego",.9f);} } }
void abreCofre(int i,int it){ PG.ab[i]=1; if(!it) it=ents[i].p; suena("cofre"); itemNuevo=it; tItem=4.2f; suena("tesoro",.9f); if(it==I_POCION){ J.fmax++; J.frasco++; } else if(it==I_CORAZON){ J.vmax+=2; J.vida=J.vmax; } else J.it|=1u<<it;
  static const char*T[]={"","LLAVE HERRUMBROSA|Abre las puertas de hierro. La sangre seca del mango no es tuya.","GUANTELETE DEL VERDUGO|Levanta la espada recta hacia el techo hasta que brille.|Luego descarga un tajo: parte los muros agrietados.","BOTAS DEL CUERVO|Toca B mientras avanzas para saltar los abismos.","ASCUA DEL REY|El tajo cargado prende la hoja y lanza una llamarada.|Las zarzas arden. La Capilla del sur espera.","FRASCO DE LUZ|Un frasco más. Se rellenan al descansar.|Cruceta arriba para beber.","CORAZÓN DE CENIZA|Late todavía. Tu vida máxima aumenta.","HUESO TALLADO|Todavía está caliente.|Encaja en algo que no tiene cerradura."}; di(T[it]); guarda(); }
static void descansa(int i){ J.vida=J.vmax; J.frasco=J.fmax; J.agu=1; PG.aL=ents[i].L; PG.ax=ents[i].x; PG.az=ents[i].z; reaparece(false); guarda(); suena("altar"); letr("VELAS ENCENDIDAS",3); chispas(V3(ents[i].x*3+1.5f,ents[i].L*ALTO+1.2f,ents[i].z*3+1.5f),26,1.2f,0x80b0ffffu,.07f,-1.2f,1.6f); }
static void interactua(){ // busca lo que hay delante y lo usa con A
  cercano=-1; accion=0; float mj=2.35f; v3 f=frente(J.yaw); int L=nivel(J.p.y); 
  for(size_t i=0;i<ents.size();i++){ Ent&e=ents[i]; if(e.L!=L||e.t<E_REINA||e.t==E_PINCHOS||e.t==E_ABISMO||e.t==E_MURO||e.t==E_ZARZA) continue; if(PG.ab[i]&&e.t!=E_ALTAR&&e.t!=E_LORE&&e.t!=E_REINA&&e.t!=E_CALIZ&&e.t!=E_RELIEVE&&e.t!=E_FANTASMA) continue; v3 v=V3(e.x*3+1.5f-J.p.x,0,e.z*3+1.5f-J.p.z); float l=lon(v); if(l<mj&&(dot(nor(v),f)>.55f||l<.6f)){ mj=l; cercano=i; } }
  if(cercano<0) return; Ent&e=ents[cercano]; bool pul=en.p&B_A; if(acUsa(cercano,pul)) return;
  switch(e.t){
  case E_COFRE: accion="Abrir"; if(pul) abreCofre(cercano,0); break;
  case E_ALTAR: accion="Descansar"; if(pul) descansa(cercano); break;
  case E_ESPADA: accion="Coger la espada"; if(pul){ PG.ab[cercano]=1; J.it|=1; suena("tesoro"); di("ESPADA DEL ESCUDERO|La espada sigue a tu mano. Tajos anchos: el filo solo muerde si va rápido.|Llévala despacio a un lado y mirarás hacia allí.|Con B te cubres: cruza tu hoja con la suya y contraataca.|B y un latigazo fuerte a un lado: rodar.|Si se cubre él, corta a lo largo de su hoja, nunca contra ella.|Un tajo limpio abre la puerta a los siguientes: no pares."); guarda(); } break;
  case E_LORE: accion="Leer"; if(pul) di(LORE[0]); break;
  case E_REINA: accion="Escuchar"; if(pul) di("Llegas tarde, escudero. Todos llegamos tarde.|Lo que hay tras esa puerta lleva la cara de mi esposo. No es él.|Cuando caiga, no le pidas perdón. Dale las gracias."); break;
  case E_PUERTAB: accion=(J.it>>I_HUESO&1)?"Encajar el hueso":"Un hueco con forma de hueso"; if(pul){ if(J.it>>I_HUESO&1){ PG.ab[cercano]=1; suena("cofre",.7f,.8f); suena("puerta",1,.7f); guarda(); } else suena("cerrada"); } break;
  case E_PUERTA: accion="Abrir"; if(pul){ if(!(J.it&1)&&e.x==13){ letr("Sin un arma no saldrás de aquí.",2); suena("cerrada"); } else { PG.ab[cercano]=1; suena("puerta"); } } break;
  case E_JEFE: accion="Entrar"; if(pul){ PG.ab[cercano]=1; suena("puerta",1,.7f); } break;
  case E_HIERRO: accion=(J.it>>I_LLAVE&1)?"Abrir con la llave":"Cerrada: hace falta una llave"; if(pul){ if(J.it>>I_LLAVE&1){ PG.ab[cercano]=1; suena("puerta",1,.6f); suena("cofre",.6f);} else suena("cerrada"); } break;
  case E_TRANCA:{ int cx=(int)floorf(J.p.x/3),cz=(int)floorf(J.p.z/3); float lx=J.p.x-(e.x*3+1.5f),lz=J.p.z-(e.z*3+1.5f); (void)cx;(void)cz; bool lado=(DX[e.p]*lx+DZ[e.p]*lz)>0; accion=lado?"Quitar la tranca":"Atrancada por el otro lado"; if(pul){ if(lado){ PG.ab[cercano]=1; suena("puerta",1,.8f); letr("Atajo abierto",2.5f); guarda(); } else suena("cerrada"); } } break; } }
static void mueveJ(float dt){
  bool mapa=en.b&B_Z; float mx=en.mx,my=en.my; if(fabsf(mx)<.14f)mx=0; if(fabsf(my)<.14f)my=0;
  if(mapa){ if(en.b&B_C){ v3 r=V3(cosf(mapYaw),0,sinf(mapYaw)),f=V3(sinf(mapYaw),0,-cosf(mapYaw)); mapPan=mapPan+(r*mx+f*my)*(mapDist*.8f*dt); } else { mapYaw+=mx*2.4f*dt; mapPit=lim(mapPit-my*1.7f*dt,-.1f,1.5f); } if(en.b&B_ARR) mapDist=lim(mapDist*(1-dt*1.2f),14,140); if(en.b&B_ABA) mapDist=lim(mapDist*(1+dt*1.2f),14,140); mx=my=0; }
  else { mapPan=mapPan*(1-lim(dt*2,0,1)); if(!en.porPad){ mapYaw+=en.px*2*dt; mapPit=lim(mapPit-en.py*1.5f*dt,-.1f,1.5f); mapDist=lim(mapDist*(1-en.pz*dt),14,140);} }
  // fijar enemigo
  bool c=en.b&B_C&&!mapa; if(c){ if(fijado<0||en.p&B_C){ float m=11; int q=-1; for(size_t i=0;i<ene.size();i++){ Ene&e=ene[i]; if(e.e==D_MUERE||e.e==D_MUERTO||e.e==D_DUERME) continue; v3 v=e.p-J.p; if(fabsf(v.y)>2.5f) continue; v.y=0; float l=lon(v); float s=l*(1.6f-dot(nor(v),frente(J.yaw))); if(l<11&&s<m&&vision(J.p+V3(0,1.4f,0),e.p+V3(0,1.4f,0))){m=s;q=i;} } fijado=q; } } else fijado=-1;
  if(fijado>=(int)ene.size()||(fijado>=0&&(ene[fijado].e==D_MUERE||ene[fijado].e==D_MUERTO))) fijado=-1;
  float vg=2.5f,lat=0; if(fijado>=0){ v3 v=ene[fijado].p-J.p; float a=atan2f(v.x,-v.z); J.yaw=angd(J.yaw+angd(a-J.yaw)*lim(dt*9,0,1)); float dl=hypotf(v.x,v.z); J.pitch=mez(J.pitch,lim(-atan2f(1.62f-ene[fijado].esc*1.25f-v.y,dl),-.5f,.5f),lim(dt*6,0,1)); lat=mx; }
  else { lat=mx;
    // como el raton en el LoL: con la hoja en el borde, la vista gira; un tajo rapido no cuenta
    static float quieto=0; if(tajando||girov>3.6f) quieto=.22f; else quieto=fmaxf(0,quieto-dt); float bx=fabsf(hoja.x),alto=lim((fabsf(hoja.y)-.72f)/.18f,0,1); float g=lim((bx-.42f)/.36f,0,1)*(1-alto)*(hoja.x>0?1:-1); if(quieto>0||(en.b&(B_B|B_A))||J.esc>.05f||en.hayHoja) g=0; J.borde=mez(J.borde,g,lim(dt*(fabsf(g)>fabsf(J.borde)?5.5f:11.f),0,1)); if(fabsf(J.borde)<.01f) J.borde=0;
    float gira=J.borde*(.55f+.45f*fabsf(J.borde))*2.6f+en.giroBot*vg; J.yaw=angd(J.yaw+gira*dt); bool girando=fabsf(gira)>.25f;
    int q=-1; float m=3.6f; for(size_t i=0;i<ene.size();i++){ Ene&e=ene[i]; if(e.e==D_DUERME||e.e==D_TUMBA||!vivo(e)) continue; v3 v=e.p-J.p; if(fabsf(v.y)>1.5f) continue; v.y=0; float l=lon(v); if(l<m&&dot(nor(v),frente(J.yaw))>.55f){m=l;q=i;} }
    if(q>=0&&!girando){ v3 v=ene[q].p-J.p; J.yaw=angd(J.yaw+angd(atan2f(v.x,-v.z)-J.yaw)*lim(dt*3.2f,0,1)); }
    float ob=0; bool ok; v3 ff=frente(J.yaw); float h=suelo(J.p.x+ff.x*2.2f,J.p.z+ff.z*2.2f,J.p.y+.9f,ok); if(ok&&h>J.p.y-3) ob=lim((h-J.p.y)*.14f,-.22f,.22f); J.pitch=mez(J.pitch,ob,lim(dt*3,0,1)); }
  float v=4.7f*(J.esc>.3f?.55f:1)*(J.beb>0?.45f:1); v3 d=frente(J.yaw)*(my*(my<0?.75f:1))+derecha(J.yaw)*(lat*.85f); if(lon(d)>1) d=nor(d);
  // B: toque = saltar con las botas; latigazo = rodar (en leeHoja)
  if(en.p&B_B){ J.tb=0; J.bRodo=false; } if(en.b&B_B) J.tb+=dt; else { bool cerca=false; for(auto&q:ene) if(vivo(q)&&q.visto&&lon(q.p-J.p)<4.5f) cerca=true; if(J.tb>0&&J.tb<.24f&&(!cerca||en.my>.6f)&&!J.bRodo&&!J.aire&&(J.it>>I_BOTAS&1)&&J.rt<=0){ J.vy=5.4f; J.aire=true; suena("salto",.7f); } J.tb=0; }
  if(J.rt>0){ J.rt-=dt; float k=J.rt/.62f; anda(J.p,derecha(J.yaw)*(J.rd*9.2f*k*dt+J.rd*1.6f*dt),.38f,false); d=d*.2f; }
  if(J.aire){ d=frente(J.yaw)*(my>.2f?1.35f:.2f)+derecha(J.yaw)*(lat*.5f); }
  saca(J.p,.38f); v3 a0=J.p; anda(J.p,d*(v*dt)+J.emb*dt,.38f,false); J.emb=J.emb*(1-lim(dt*8,0,1));
  bool ok; float h=suelo(J.p.x,J.p.z,J.p.y+.3f,ok); if(ok){ if(J.aire){ J.vy-=13*dt; J.p.y+=J.vy*dt; if(J.p.y<=h&&J.vy<0){ J.p.y=h; J.aire=false; J.vy=0; suena("paso",1,.7f); J.tem=.1f; } } else if(h<J.p.y-.8f){ J.aire=true; J.vy=0; } else J.p.y=mez(J.p.y,h,lim(dt*18,0,1)); }
  Celda*ce=celda(nivel(J.p.y+1),(int)(J.p.x/3),(int)(J.p.z/3));
  if(J.aire&&ok&&h<-5+J.p.y-20){ if(J.p.y<nivel(J.ret.y+.1f)*ALTO-1.4f){ J.p=J.ret; J.aire=false; J.vy=0; J.inv=0; fundido=1; dano(2,J.p+frente(J.yaw),0,false); suena("caida"); } }
  else if(!J.aire&&ce&&ce->t==T_SUELO&&ce->cierre==C_NO) { bool b=true; for(int i=0;i<4;i++){ bool o; float q=suelo(J.p.x+DX[i]*.9f,J.p.z+DZ[i]*.9f,J.p.y,o); if(o&&q<J.p.y-2) b=false; } if(b&&!falsa(nivel(J.p.y+1),(int)(J.p.x/3),(int)(J.p.z/3))) J.ret=J.p; }
  float mv=hypotf(J.p.x-a0.x,J.p.z-a0.z); if(!J.aire&&J.rt<=0){ J.paso+=mv; if(J.paso>1.55f){ J.paso=0; int z=ce?ce->zona:0; suena(z==Z_B?"pasoT":z==Z_A?"pasoA":"paso",.33f,azar(.9f,1.1f)); } } }
static void juego(float dt0){
  float dt=congela>0?dt0*.30f:dt0, de=congela>0?dt0*.04f:dt0;
  PG.tiempo+=dt; J.inv=fmaxf(0,J.inv-dt); J.tem=fmaxf(0,J.tem-dt); if(J.agu<0)J.agu=0; if(J.rt<=0) J.agu=fminf(1,J.agu+dt*.34f); 
  if(!(en.b&B_Z)&&(en.p&B_ABA)) J.yaw=angd(J.yaw+PI);
  if(!(en.b&B_Z)&&(en.p&B_ARR)&&J.frasco>0&&J.vida<J.vmax&&J.beb<=0){ J.beb=.95f; suena("bebe",.8f); } if(J.beb>0){ J.beb-=dt; if(J.beb<=0){ J.frasco--; J.vida=fminf(J.vmax,J.vida+5); suena("cura"); } }
  if(en.p&B_MENOS){ A0=en.dir; yawIR=0; letr("Espada recentrada",1.2f); }
  if(en.mpNuevo&&PG.tiempo>3) letr("Apunta a la tele y pulsa el botón menos",4);
  interactua(); if(est!=JUEGO) return;
  static bool usoA=false; if(en.p&B_A) usoA=cercano>=0; if(!(en.b&B_A)) usoA=false; bool e=(((en.b&B_A)&&!usoA)||((en.b&B_B)&&J.tb>.06f&&!J.bRodo))&&(J.it&1)&&!J.llevaC&&J.rt<=0&&J.beb<=0; if(e){ if(J.esc<.2f) J.tesc=0; J.esc=fminf(1,J.esc+dt*9); J.tesc+=dt; } else J.esc=fmaxf(0,J.esc-dt*7);
  mueveJ(dt); if(est!=JUEGO) return; leeHoja(dt0); acPaso(dt0); if(est!=JUEGO) return; ataca(); camposActualiza();
  for(size_t i=0;i<ene.size();i++) piensa(ene[i],de); for(auto&z:invoca) ene.push_back(z); invoca.clear();
  for(auto&e:ene) if(vivo(e)&&e.e!=D_TUMBA){ v3 v=J.p-e.p; if(fabsf(v.y)<1.5f){ v.y=0; float l=lon(v),r=.75f*e.esc; if(l<r&&l>.01f&&e.e!=D_DUERME){ anda(J.p,v*((r-l)/l),.38f,false); } } }
  for(size_t i=0;i<bolas.size();){ Bola&b=bolas[i]; b.t-=dt; b.p=b.p+b.v*dt; bool f=b.t<=0; int L=(int)floorf(b.p.y/ALTO); Celda*c=celda(L,(int)floorf(b.p.x/3),(int)floorf(b.p.z/3)); if(!c||!c->t||!abierta(L,(int)(b.p.x/3),(int)(b.p.z/3))||b.p.y-L*ALTO>3.4f){ f=true; if(b.tipo==2&&c&&c->cierre==C_ZARZA){ int q=entCelda(L,(int)(b.p.x/3),(int)(b.p.z/3)); if(q>=0){ PG.ab[q]=1; suenaEn("fuego",b.p); chispas(b.p,40,2,0xff8020ffu,.3f,-3,1.4f);} } }
    if(!b.mia){ v3 v=b.p-(J.p+V3(0,1.1f,0)); if(lon(v)<.65f){ f=true; if(J.esc>.45f&&dot(nor(v*1.f-V3(0,v.y,0)),frente(J.yaw))>.2f){ f=false; b.mia=true; b.v=b.dueno<(int)ene.size()?nor(ene[b.dueno].p+V3(0,1.2f,0)-b.p)*12.f:b.v*-1.6f; b.t=4; suena("parada"); pVibra(.3f);} else dano(2,b.p,0); } }
    else for(auto&e:ene){ if(!vivo(e)) continue; v3 v=b.p-(e.p+V3(0,1.1f*e.esc,0)); v.y*=.6f; if(lon(v)<(b.tipo==2?1.0f:.75f)){ if(e.golpe==9000+(int)J.rot) continue; e.golpe=9000+(int)J.rot; hacedano(e,b.tipo==2?2:3,nor(V3(b.v.x,0,b.v.z)),V3(0,-1,0),1); if(b.tipo!=2) f=true; break; } }
    if(azar()<dt*40) chispas(b.p,1,.5f,b.tipo==2?0xff7020ffu:b.tipo?0xff4030ffu:0x9070ffffu,.12f,-.5f,.5f);
    if(f){ chispas(b.p,14,2.5f,b.tipo==2?0xff8030ffu:0xa080ffffu,.09f,0,.5f); suenaEn("puf",b.p,.6f); bolas[i]=bolas.back(); bolas.pop_back(); } else i++; }
  // pinchos
  for(auto&q:ents) if(q.t==E_PINCHOS&&q.L==nivel(J.p.y)){ float t=fmodf(reloj+q.p*.0032f,3.2f); if(t>2.1f&&t<2.4f&&fabsf(q.x*3+1.5f-J.p.x)<14&&fabsf(q.z*3+1.5f-J.p.z)<14){ static float u=0; if(reloj-u>.4f){ u=reloj; suenaEn("pincho",V3(q.x*3+1.5f,J.p.y,q.z*3+1.5f),.7f);} } if(t>2.15f&&t<3.0f&&fabsf(q.x*3+1.5f-J.p.x)<1.25f&&fabsf(q.z*3+1.5f-J.p.z)<1.25f&&!J.aire) dano(2,J.p+frente(J.yaw),0,false); }
  // region y zona
  Celda*c=celda(nivel(J.p.y),(int)(J.p.x/3),(int)(J.p.z/3)); if(c&&c->t==T_ESCSUP) c=celda(nivel(J.p.y)-1,(int)(J.p.x/3),(int)(J.p.z/3)); if(c&&c->t&&c->t!=T_HUECO&&c->reg!=J.reg){ J.reg=c->reg; if(!PG.ex[J.reg]){ PG.ex[J.reg]=1; suena("mapa",.35f); } }
  if(J.reg>=0){ int z=regs[J.reg].zona; if(z!=regAct){ static const char*N[]={"Mazmorra del Rey","Cloacas","Cripta de la llama","Bosque muerto","Castillo sin corte"}; if(!J.aire){ regAct=z; cartel=N[z]; tZona=5; } } }
  bool jf=false; for(auto&e:ene) if(e.jefe&&e.visto&&vivo(e)&&e.e!=D_QUIETO&&lon(e.p-J.p)<27&&fabsf(e.p.y-J.p.y)<3) jf=true; enJefe=jf; static const char*MU[]={"m_maz","m_clo","m_cri","m_bos","m_cas"}; if(!jf&&regAct>=0) musica(MU[regAct]);
  for(size_t i=0;i<ents.size();i++) if(ents[i].t==E_REY&&PG.ab[i]){ static float tf=0; tf+=dt; if(tf>6){ tf=0; est=FINAL; tEst=0; musica("m_fin"); } } }
void actualiza(float dt){
  congela=fmaxf(0,congela-dt); for(size_t i=0;i<dest.size();){ dest[i].t-=dt; if(dest[i].t<=0){dest[i]=dest.back();dest.pop_back();} else i++; } for(size_t i=0;i<manchas.size();){ manchas[i].t-=dt; if(manchas[i].t<=0){manchas[i]=manchas.back();manchas.pop_back();} else i++; } while(manchas.size()>70) manchas.erase(manchas.begin()); J.patada=J.patada*(1-lim(dt*(congela>0?2.f:13.f),0,1));
  dtG=dt; reloj+=dt; float dc=congela>0?dt*.12f:dt; tEst+=dt; tZona=fmaxf(0,tZona-dt); tLetrero=fmaxf(0,tLetrero-dt); tItem=fmaxf(0,tItem-dt); tHerida=fmaxf(0,tHerida-dt*1.4f); fundido=fmaxf(0,fundido-dt*1.3f);
  for(size_t i=0;i<abr.size();i++){ float o=PG.ab[i]?1:0; abr[i]=abr[i]<o?fminf(o,abr[i]+dt*1.5f):fmaxf(o,abr[i]-dt*3); }
  for(size_t i=0;i<chis.size();){ Chispa&c=chis[i]; c.t-=dc; c.v.y-=c.g*dc; c.p=c.p+c.v*dc; if(c.m!=-2) c.r+=c.vr*dc; else if(c.g>5){ bool cho=c.p.y<c.r+.02f; if(cho){ c.t=0; if(azar()<.4f){ Mancha m; m.p=V3(c.p.x,c.r+.012f+azar(0,.004f),c.p.z); m.n=V3(0,1,0); m.s=azar(.05f,.17f); m.t=azar(14,24); m.r=azar(0,6); manchas.push_back(m);} } else { Celda*q=celda((int)floorf(c.p.y/ALTO),(int)floorf(c.p.x/3),(int)floorf(c.p.z/3)); if(!q||!q->t) c.t=0; } } if(c.t<=0){chis[i]=chis.back();chis.pop_back();} else i++; }
  if(pPrueba) robot(dt);
  switch(est){
  case TITULO: musica("m_tit"); { static bool ini=false; if(!ini){ini=true;J.p=V3(60,ALTO,58);} } if(en.p&B_A&&tEst>.6f){ A0=en.dir; yawIR=0; suena("altar",.6f); if(en.mplus&&!hayCal){ est=CALIBRA; calPaso=0; tEst=0; } else { est=JUEGO; carga1(); fundido=1; tEst=0; if(!(J.it&1)) di(LORE[0]); } } if(en.p&B_1&&en.mplus){ est=CALIBRA; calPaso=0; tEst=0; } if((en.p&B_2)&&hayPartida){ hayPartida=false; nueva(); est=JUEGO; fundido=1; di(LORE[0]); } break;
  case CALIBRA: if((en.p&B_A)&&tEst>.4f){ muestra[calPaso]=en.dir; macc[calPaso]=en.acc; calPaso++; suena("listo",.6f); pVibra(.15f); tEst=0; if(calPaso==3){ calcula(); est=calVuelve; tEst=0; } } break;
  case JUEGO: juego(dt); if(en.p&B_MAS&&est==JUEGO){ est=PAUSA; tEst=0; } break;
  case PAUSA: if(en.p&(B_MAS|B_A)&&tEst>.2f) est=JUEGO; if(en.p&B_1&&en.mplus){ est=CALIBRA; calVuelve=PAUSA; calPaso=0; tEst=0; } break;
  case TEXTO: leeHoja(dt); tajando=false; if(en.p&B_A&&tEst>.35f){ iDial++; tEst=0; suena("mapa",.3f,.8f); if(iDial>=(int)dialogo.size()) est=JUEGO; } break;
  case MUERTO: for(auto&e:ene) piensa(e,dt); if(tEst>5){ int v=J.vmax,f=J.fmax; if(PG.aL>=0) coloca(PG.aL,PG.ax,PG.az); else { J.p=V3(4*3+1.5f,ALTO,28*3+1.5f); J.yaw=0; } J.ret=J.p; J.llevaC=false; J.vmax=v; J.fmax=f; J.vida=v; J.frasco=f; J.agu=1; J.inv=1; J.rt=0; J.esc=0; J.aire=false; J.cargada=false; J.carga=0; reaparece(false); est=JUEGO; fundido=1; guarda(); } break;
  case FINAL: if(tEst>8&&en.p&B_A){ PG.aL=-1; est=TITULO; tEst=0; } break; } }
void iniJuego(){ abr.assign(ents.size(),0); entEn.assign(cel.size(),-1); for(size_t i=0;i<ents.size();i++) if(ents[i].t>=E_PUERTA&&ents[i].t<=E_PUERTAB) entEn[(ents[i].L*MH+ents[i].z)*MW+ents[i].x]=i; campo.assign(cel.size(),-1); FCal f; if(pCarga("espada.cal",&f,sizeof f)==(int)sizeof f&&!memcmp(f.m,"CAL0002",8)){ Cb=f.C; conv=f.conv; hayCal=true; } Partida q; hayPartida=pCarga("partida.dat",&q,sizeof q)==(int)sizeof q&&!memcmp(q.mag,"REYH002",8); nueva(); }

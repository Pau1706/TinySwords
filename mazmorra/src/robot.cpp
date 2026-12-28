// Robot de pruebas: sigue un guion (ir, foto, auto...) para comprobar el juego sin mandos.
#include "juego.h"
#include <stdlib.h>
#include <stdio.h>
#ifndef __WIIU__
void gFoto(int c,const char*f); void gSalir();
#endif
int robotFoto=0,robotSalta=0; static std::vector<std::vector<std::string>> G; static size_t gi=0; static float esp=0; static bool leido=false; static std::vector<int> ruta; static float atas=0; static v3 pult; static float tT=0;
static const int DX[4]={0,1,0,-1},DZ[4]={-1,0,1,0};
static void lee(){ leido=true; std::string l; for(const char*p=pPrueba;;p++){ if(*p=='\n'||!*p){ std::vector<std::string> v; std::string w; for(char c:l+" "){ if(c==' '||c=='\r'){ if(w.size()) v.push_back(w); w.clear(); } else w+=c; } if(v.size()) G.push_back(v); l.clear(); if(!*p) break; } else l+=*p; } }
static int cj(){ int L=nivel(J.p.y+.1f); int x=(int)(J.p.x/3),z=(int)(J.p.z/3); Celda*c=celda(L,x,z); if(c&&c->t==T_ESCSUP) L--; return (L*MH+z)*MW+x; }
static bool puede(int L,int x,int z,int d){ Celda*c=celda(L,x,z); if(!c||!c->t) return false; int e=entCelda(L,x,z); if(falsa(L,x,z)) return false; if(e<0||PG.ab[e]) return true; switch(ents[e].t){ case E_HIERRO:return J.it>>I_LLAVE&1; case E_PUERTA:return ents[e].p!=1||J.llevaC; case E_PUERTAB:return J.it>>I_HUESO&1; case E_MURO:return J.it>>I_GUANTE&1; case E_ABISMO:return J.it>>I_BOTAS&1; case E_ZARZA:return J.it>>I_FUEGO&1; case E_TRANCA:return d==((ents[e].p+2)&3); } return true; }
static bool busca(int obj,int&dist){ static std::vector<int> pr; pr.assign(cel.size(),-2); std::vector<int> q; int s=cj(); q.push_back(s); pr[s]=-1;
  for(size_t i=0;i<q.size();i++){ int u=q[i]; if(u==obj) break; int L=u/(MW*MH),z=u/MW%MH,x=u%MW; Celda*o=&cel[u]; for(int d=0;d<4;d++){ if(o->t==T_ESC&&d!=o->d()&&d!=((o->d()+2)&3)) continue; int l=L,X=x+DX[d],Z=z+DZ[d]; if(o->t==T_ESC&&o->k()==2&&d==o->d()) l++; Celda*c=celda(l,X,Z); if(!c||!c->t) continue; if(c->t==T_ESCSUP){ if(c->k()!=2||d!=((c->d()+2)&3)) continue; l--; } else if(c->t==T_HUECO) l--; else if(c->t==T_ESC&&!(o->t==T_ESC)&&(c->k()!=0||c->d()!=d)) continue; if(!puede(l,X,Z,d)) continue; int v=(l*MH+Z)*MW+X; if(pr[v]==-2){pr[v]=u;q.push_back(v);} } }
  if(pr[obj]==-2) return false; ruta.clear(); for(int u=obj;u!=s&&u>=0;u=pr[u]) ruta.push_back(u); dist=ruta.size(); return true; }
static void gira(float a){ float d=angd(a-J.yaw); en.giroBot=lim(d*2.2f,-1,1); }
static bool pelea(float dt){ int q=-1; float m=6.5f; for(size_t i=0;i<ene.size();i++){ Ene&e=ene[i]; if(J.llevaC&&lon(e.p-J.p)>3.5f) continue; if(!vivo(e)||(e.e==D_DUERME&&lon(e.p-J.p)>2.5f)) continue; v3 v=e.p-J.p; if(fabsf(v.y)>1.4f) continue; float l=lon(v); if(e.e==D_QUIETO&&l>2.8f&&!e.jefe) continue; float lm=e.jefe&&e.visto?30:6.5f; if(l<m||(e.jefe&&e.visto&&l<lm)){ if(!e.visto&&e.e!=D_VA) { } int c=((nivel(e.p.y))*MH+(int)(e.p.z/3))*MW+(int)(e.p.x/3); if(campo[c]<0||campo[c]>(int)(l/3)+3) continue; m=l;q=i;} }
  if(q<0) return false; if(J.llevaC) en.p|=B_B; Ene&e=ene[q]; v3 v=e.p-J.p; gira(atan2f(v.x,-v.z)); float l=lon(V3(v.x,0,v.z)); static float t=0; t+=dt; en.b|=B_C;
  bool pel=false; if((e.e==D_AVISO&&e.te>.22f)||(e.e==D_ATACA&&!e.dio)) pel=true; for(auto&b:bolas) if(!b.mia&&lon(b.p-J.p)<4) pel=true;
  if(e.t==E_BRUJA&&l>2.2f) en.my=1; else en.my=l>2.0f?1:l<1.3f?-.6f:0;
  if(pel&&l<5){ en.b|=B_A; float a=e.t==E_ZOMBI?0:e.ang+PI/2; en.hoja=V3(cosf(a),sinf(a),-.25f); en.my=0; } else if(l<2.5f+(e.esc-1)){ float g=e.e==D_GUARDA?e.gang:.5f; float k=sinf(t*8.5f)*1.25f; en.hoja=V3(cosf(g)*k,sinf(g)*k+.12f,-1); }
  if(J.vida<J.vmax*.45f&&J.frasco>0&&J.beb<=0&&l>2.6f) en.p|=B_ARR; return true; }
static bool ve(int obj,float dt){ if(cj()==obj){ ruta.clear(); return true; } static float re=0; re-=dt; if(ruta.empty()||re<=0){ int d; if(!busca(obj,d)) { static int k=0; if(k++<5) pTraza("sin ruta a %d desde %d",obj,cj()); return true; } re=1.5f; }
  int c=cj(); for(size_t i=0;i<ruta.size();i++) if(ruta[i]==c){ ruta.resize(i); break; } if(ruta.empty()) return true; int u=ruta.back(); float X=(u%MW)*3+1.5f,Z=(u/MW%MH)*3+1.5f; if(ruta.size()>1){ int w=ruta[ruta.size()-2]; if((u%MW==c%MW&&w%MW==c%MW)||(u/MW%MH==c/MW%MH&&w/MW%MH==c/MW%MH)){} }
  float dx=X-J.p.x,dz=Z-J.p.z; float a=atan2f(dx,-dz); gira(a); if(fabsf(angd(a-J.yaw))<.6f) en.my=1; en.hoja=V3(.2f,.6f,-.8f); if(J.llevaC) en.hoja=V3(0,0,-1);
  int L=u/(MW*MH),e=entCelda(L,u%MW,u/MW%MH); if(e>=0&&!PG.ab[e]){ float l=hypotf(ents[e].x*3+1.5f-J.p.x,ents[e].z*3+1.5f-J.p.z); if(ents[e].t==E_MURO||ents[e].t==E_ZARZA){ if(l<3){ en.my=0; static float tc=0; tc+=dt; if(!J.cargada) en.hoja=V3(0,1,-.12f); else { en.hoja=V3(sinf(tc*9)*1.5f,.1f,-1);} } } else if(ents[e].t==E_ABISMO){ static float tj=0; tj-=dt; if(l<2.75f&&!J.aire&&fabsf(angd(a-J.yaw))<.2f){ if(tj<=0){ en.b|=B_B; tj=.25f; } else if(tj>.18f) en.b|=B_B; } } else if(l<2.6f&&ents[e].t==E_PUERTA&&ents[e].p==2){ en.my=0; if(juraN<3) en.hoja=acPose(juraN); } else if(l<2.3f&&azar()<.2f) en.p|=B_A; }
  if(cercano>=0&&ents[cercano].t>=E_PUERTA&&azar()<.1f) en.p|=B_A;
  if(lon(J.p-pult)>.5f){pult=J.p;atas=0;} else atas+=dt; if(atas>2.5f){ static float ul=-99; if(PG.tiempo-ul>30){ ul=PG.tiempo; pTraza("  atascado en %d (%.2f %.2f %.2f) yaw %.2f ruta %d->%d cercano %d accion %s",cj(),J.p.x,J.p.y,J.p.z,J.yaw,(int)ruta.size(),ruta.empty()?-1:ruta.back(),cercano,accion?accion:"-"); } en.mx=azar(-1,1); en.my=azar(-1,1); en.giroBot=azar(-1,1); if(atas>3.4f) atas=0; } return false; }
static int puertaC(){ for(size_t i=0;i<ents.size();i++) if(ents[i].t==E_PUERTA&&ents[i].p==1) return i; return 0; }
static int autoFase=0; static int objetivo=-1; static float tObj=0;
static bool autom(float dt){ if(est==TITULO){ if(tEst>1) en.p|=B_A; return false; } if(est==TEXTO){ if(tEst>.5f) en.p|=B_A; return false; } if(est==FINAL){ pTraza("FIN tiempo %.0f s muertes %d mapa %.0f%%",PG.tiempo,PG.muertes,explorado()*100); return true; } if(est!=JUEGO) return false;
  if(pelea(dt)){ static float u=0; static int k=0; u+=dt; if(u>40&&k++<20){ u=0; for(auto&e:ene) if(lon(e.p-J.p)<7&&e.e<D_MUERE) pTraza("  pelea t%d e%d vida %.1f dist %.1f pos %.1f %.1f %.1f yo %.1f %.1f %.1f",e.t,e.e,e.vida,lon(e.p-J.p),e.p.x,e.p.y,e.p.z,J.p.x,J.p.y,J.p.z); } return false; } if(J.vida<J.vmax*.6f&&J.frasco>0&&J.beb<=0) en.p|=B_ARR;
  tObj+=dt; static bool lc=false; if(lc!=J.llevaC){ lc=J.llevaC; objetivo=-1; ruta.clear(); } if(objetivo<0||(ents[objetivo].t!=E_REY&&PG.ab[objetivo])||tObj>240){ tObj=0; int m=1<<30; objetivo=-1; static const int OR[]={E_ESPADA,E_COFRE,E_TUMBA,E_CALIZ,E_REY}; for(int t:OR){ for(size_t i=0;i<ents.size();i++) if(ents[i].t==t&&!PG.ab[i]&&!(t==E_TUMBA&&(ents[i].p!=acTumba()||(J.it>>I_HUESO&1)))&&!(t==E_CALIZ&&(J.llevaC||PG.ab[puertaC()]))){ if(t==E_COFRE&&ents[i].p>=I_POCION&&(autoFase&1)) continue; int d; if(busca((ents[i].L*MH+ents[i].z)*MW+ents[i].x,d)){ if(t==E_COFRE&&ents[i].p<I_POCION) d-=40; if(d<m){m=d;objetivo=i;} } } if(objetivo>=0) break; } if(objetivo<0) return false; pTraza("[%4.0fs] voy a ent %d tipo %d item %d (dist %d) vida %.0f muertes %d",PG.tiempo,objetivo,ents[objetivo].t,ents[objetivo].p,m,J.vida,PG.muertes); }
  Ent&e=ents[objetivo]; float l=hypotf(e.x*3+1.5f-J.p.x,e.z*3+1.5f-J.p.z); if(l<2.2f&&e.L==nivel(J.p.y+.2f)){ gira(atan2f(e.x*3+1.5f-J.p.x,-(e.z*3+1.5f-J.p.z))); if(l>1.5f) en.my=.4f; if(cercano==objetivo&&azar()<.2f) en.p|=B_A; return false; } ve((e.L*MH+e.z)*MW+e.x,dt); return false; }
void robot(float dt){ if(!leido){ lee(); pTraza("robot: %d ordenes",(int)G.size()); } en.hayHoja=true; en.hoja=V3(.22f,.62f,-.75f); if(gi>=G.size()) return; tT+=dt; auto&c=G[gi]; auto N=[&](int i){ return (float)atof(c[i].c_str()); }; bool sig=false; const std::string&o=c[0];
  static float te=0; te+=dt;
  if(o=="empieza"){ if(est==TITULO){ if(te>.3f&&tEst>.8f) en.p|=B_A; } else sig=true; }
  else if(o=="espera") sig=te>N(1); else if(o=="cierra"){ if(est==TEXTO){ if(tEst>.4f) en.p|=B_A; } else sig=true; }
  else if(o=="pos"){ J.p=V3(N(2)*3+1.5f,N(1)*ALTO,N(3)*3+1.5f); J.yaw=N(4)*PI/180; J.pitch=0; sig=true; }
  else if(o=="da"){ J.it|=(uint32_t)N(1); sig=true; } else if(o=="vida"){ J.vida=N(1); sig=true; } else if(o=="abretodo"){ for(size_t i=0;i<ents.size();i++) if(ents[i].t>=E_PUERTA) PG.ab[i]=1; sig=true; } else if(o=="mapa"){ for(auto&x:PG.ex) x=1; sig=true; }
  else if(o=="cam"){ mapYaw=N(1); mapPit=N(2); mapDist=N(3); sig=true; } else if(o=="salta"){ robotSalta=(int)N(1); sig=true; } else if(o=="malo"){ ene.clear(); reaparece(true); for(auto&q:ene) if(q.t==(int)N(1)){ Ene z=q; ene.clear(); z.p=J.p+frente(J.yaw)*N(2); z.visto=true; z.e=D_VA; z.cd=9; if(c.size()>3) z.vida=N(3); ene.push_back(z); break; } sig=true; } else if(o=="hace"){ Ene&z=ene[0]; int k=(int)N(2); static const float A[5]={0,PI,-PI/2,-PI/4,-3*PI/4},G_[4]={0,PI/2,PI/4,3*PI/4}; std::string cl=c[1]+c[2]; z.c=&pers[z.pj].clip(cl.c_str()); z.ta=0; z.te=0; z.va=1; z.yaw=atan2f(J.p.x-z.p.x,J.p.z-z.p.z); if(c[1]=="g"){ z.e=D_GUARDA; z.gang=G_[k]; z.buc=true; } else { z.e=D_AVISO; z.ang=A[k]; z.buc=false; z.fase=0; } sig=true; } else if(o=="llama"){ J.cargada=true; J.carga=1; sig=true; } else if(o=="sinmalos"){ ene.clear(); sig=true; }
  else if(o=="hoja"){ en.hoja=V3(N(1),N(2),N(3)); sig=te>N(4); } else if(o=="cubre"){ en.b|=B_A; float a=N(1)*PI/180; en.hoja=V3(cosf(a),sinf(a),-.3f); sig=te>N(2); } else if(o=="tajo"){ float k=te*N(2); float a=N(1)*PI/180; k=lim(k,0,2)-1; en.hoja=V3(cosf(a)*k*1.6f,sinf(a)*k*1.6f,-.8f); sig=te>2/N(2); }
  else if(o=="botones"){ uint32_t b=(uint32_t)N(1); en.b|=b; if(te<=dt*1.5f) en.p|=b; if(c.size()>4){ en.mx=N(3); en.my=N(4); } sig=te>N(2); }
  else if(o=="ir") { if(est==TEXTO){ if(tEst>.4f) en.p|=B_A; } else if(est==JUEGO&&!pelea(dt)) sig=ve(((int)N(1)*MH+(int)N(3))*MW+(int)N(2),dt)||te>90; }
  else if(o=="auto") { sig=autom(dt); if(c.size()>1&&tT>N(1)){ sig=true; pTraza("auto: tiempo agotado en %d %d %d",nivel(J.p.y),(int)(J.p.x/3),(int)(J.p.z/3)); } }
#ifndef __WIIU__
  else if(o=="foto"){ char f[200]; snprintf(f,200,"/tmp/f_%s_tv.ppm",c[1].c_str()); if(te>dt*2){ gFoto(TELE,f); snprintf(f,200,"/tmp/f_%s_pad.ppm",c[1].c_str()); gFoto(PAD,f); sig=true; } }
  else if(o=="fin"){ gSalir(); }
#endif
  else { static float a=0; a=te; sig=a>.1f; }
  if(sig){ gi++; te=0; } }

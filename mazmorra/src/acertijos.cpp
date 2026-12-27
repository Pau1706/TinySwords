// Los cuatro acertijos: el caliz, el suelo de los muertos, el juramento y el latido.
#include "juego.h"
void abreCofre(int i,int it);
int juraN=0; static float juraT=0,malT=0; static int pose[3],tumba=0; static bool buena[5][5],hueco[5][5]; static float pisa[5][5]; static uint32_t rs;
static float ra(){ rs=rs*1664525u+1013904223u; return (rs>>8)/16777216.f; }
static const v3 POS[6]={{0,1,.0f},{-1,.05f,-.2f},{1,.05f,-.2f},{0,-1,-.2f},{.72f,.72f,-.1f},{-.72f,.72f,-.1f}};
v3 acPose(int i){ return nor(POS[pose[i]]); } int acTumba(){ return tumba; }
bool acHechaP(int p){ for(size_t i=0;i<ents.size();i++) if(ents[i].t==E_PUERTA&&ents[i].p==p) return PG.ab[i]; return false; }
bool rotaAlguna(int){ return false; }
static bool sala(int L,int x,int z){ return L==2&&x>=9&&x<=13&&z>=26&&z<=30; }
bool falsa(int L,int x,int z){ return sala(L,x,z)&&!buena[z-26][x-9]; } bool rota(int L,int x,int z){ return sala(L,x,z)&&hueco[z-26][x-9]; }
bool acSala(){ return est!=TITULO&&sala(nivel(J.p.y+.3f),(int)(J.p.x/3),(int)(J.p.z/3)); }
void acOlvida(){ memset(hueco,0,sizeof hueco); memset(pisa,0,sizeof pisa); juraN=0; }
void acSemilla(){ rs=PG.semilla*2654435761u+77; for(int i=0;i<9;i++) ra(); int o[6]={0,1,2,3,4,5}; for(int i=5;i>0;i--){ int j=(int)(ra()*(i+1)); int t=o[i];o[i]=o[j];o[j]=t; } for(int i=0;i<3;i++) pose[i]=o[i]; tumba=(int)(ra()*4.999f);
  // camino que serpentea de la entrada (13,29) a la salida (10,26) sin tocarse a si mismo
  static const int DX[4]={0,1,0,-1},DZ[4]={-1,0,1,0}; bool ok=false; for(int v=0;v<4000&&!ok;v++){ memset(buena,0,sizeof buena); int x=4,z=3,n=1; buena[z][x]=true; while(true){ if(x==1&&z==0){ ok=n>=9&&n<=14; break; } int c[4],k=0; for(int d=0;d<4;d++){ int X=x+DX[d],Z=z+DZ[d]; if(X<0||Z<0||X>4||Z>4||buena[Z][X]) continue; int t=0; for(int q=0;q<4;q++){ int a=X+DX[q],b=Z+DZ[q]; if(a>=0&&b>=0&&a<5&&b<5&&buena[b][a]) t++; } if(t==1) c[k++]=d; } if(!k) break; int d=c[(int)(ra()*k*.999f)]; x+=DX[d]; z+=DZ[d]; buena[z][x]=true; n++; } }
  acOlvida(); }
static v3 cen(const Ent&e){ return V3(e.x*3+1.5f,e.L*ALTO,e.z*3+1.5f); }
bool acUsa(int i,bool pul){ Ent&e=ents[i];
  switch(e.t){
  case E_CALIZ: if(acHechaP(1)){ accion=""; return true; } if(J.llevaC){ accion=J.caliz<.95f?"Rellenar el cáliz":""; if(pul&&J.caliz<.95f){ J.caliz=1; suena("bebe"); } return true; } accion="Coger el cáliz"; if(pul){ if(!(J.it&1)) return true; J.llevaC=true; J.caliz=1; suena("bebe",.8f,.8f); letr("Alguien, en algún sitio, tiene sed.",3); } return true;
  case E_PUERTA: if(e.p==1){ if(J.llevaC){ accion="Verter la sangre"; if(pul){ if(J.caliz>=.3f){ J.llevaC=false; PG.ab[i]=1; suena("bebe",1,.6f); suena("puerta",1,.6f); suena("altar",.6f); chispas(cen(e)+V3(.98f,1.1f,.75f),24,1.6f,0x8a1010ffu,.07f,9,.8f); letr("La puerta bebe.",3); guarda(); } else { letr("No es bastante.",2); suena("cerrada"); } } } else { accion="Mirar la pila"; if(pul){ di("Una pila de piedra, seca. Los bordes están gastados de lamerla.|La puerta no tiene cerradura. Tiene sed."); suena("cerrada",.6f); } } return true; }
    if(e.p==2){ accion=juraN?"":"Un caballero sin rostro"; if(pul&&!juraN) di("Tres votos juramos, y los tres con la espada.|Los demás los grabaron en estos muros. Yo olvidé el orden.|Ponte delante y júralos por mí."); return true; } return false;
  case E_RELIEVE:{ accion="Mirar"; if(pul){ static const char*N[]={"Primer voto","Segundo voto","Tercer voto"}; static const char*D[]={"la hoja recta hacia el cielo.","la hoja tendida hacia tu izquierda.","la hoja tendida hacia tu derecha.","la hoja hacia el suelo.","la hoja alzada en diagonal, a la derecha.","la hoja alzada en diagonal, a la izquierda."}; std::string s=std::string(N[e.p])+": "+D[pose[e.p]]; di(s.c_str()); } return true; }
  case E_FANTASMA: accion="Escuchar"; if(pul) di("Yo crucé esta sala mil veces. Descalza, para no despertarlo.|Tus ojos no sirven aquí. Mis pisadas siguen en el suelo, pero solo se ven en el otro cristal."); return true;
  case E_TUMBA: accion="Abrir la tumba"; if(pul){ PG.ab[i]=1; suena("piedra",.8f,.8f); v3 p=cen(e); chispas(p+V3(0,.2f,0),18,1.5f,0x504c44b0u,.4f,-.3f,1.4f); if(e.p==tumba) abreCofre(i,I_HUESO); else { letr("No era esta.",2); Ene z; memset((void*)&z,0,sizeof z); z.t=E_ZOMBI; z.ent=i; z.p=p+V3(0,0,.2f); z.pj=pj(i&1?"zombi1":"zombi0"); z.vida=z.vmax=z.vlag=4; z.bt=9; z.esc=1; z.golpe=-1; z.c=&pers[z.pj].clip("levanta"); z.va=1; z.e=D_LEVANTA; z.visto=true; ene.push_back(z); suena("zgime",1,.6f); } } return true; }
  return false; }
void acPaso(float dt){
  // caliz
  if(J.llevaC){ v3 u=cruz(hojaF,hoja); float t=acosf(lim(u.y,-1,1))*180/PI; float d=t>22?(t-22)/45*.55f:0; if(girov>5) d+=.3f; static float son=0; son-=dt; if(d>.02f){ J.caliz-=d*dt; if(son<=0){ son=.35f; suena("gotas",.6f,azar(.9f,1.2f)); pVibra(.05f); } if(azar()<dt*30) chispas(J.p+V3(0,1.1f,0)+frente(J.yaw)*.5f,1,.4f,0x8a1010ffu,.05f,9,.6f); }
    if(J.caliz<=0){ J.llevaC=false; letr("El cáliz está vacío. Ha vuelto a la gran sala.",3); suena("rompeg",.6f); } else if(en.p&B_B){ J.llevaC=false; letr("Sueltas el cáliz. Volverá a la gran sala.",2.5f); suena("choque",.4f,.6f); J.bRodo=true; } }
  // suelo de los muertos
  int L=nivel(J.p.y+.3f),x=(int)(J.p.x/3),z=(int)(J.p.z/3); if(sala(L,x,z)&&!J.aire&&!buena[z-26][x-9]&&!hueco[z-26][x-9]){ float&t=pisa[z-26][x-9]; if(t==0) suena("cerrada",.5f,1.5f); t+=dt; if(t>.16f){ hueco[z-26][x-9]=true; suena("piedra"); pVibra(.3f); chispas(V3(x*3+1.5f,J.p.y,z*3+1.5f),16,3,0xffffffffu,1.2f,9,1.1f,md("trozo")); } }
  // juramento
  for(size_t i=0;i<ents.size();i++) if(ents[i].t==E_PUERTA&&ents[i].p==2&&!PG.ab[i]&&ents[i].L==nivel(J.p.y)){ v3 v=cen(ents[i])-J.p; v.y=0; float l=lon(v); if(l>5){ juraN=0; break; } if(l>2.9f||dot(nor(v),frente(J.yaw))<.5f||J.llevaC) break;
      int q=-1; float m=.90f; for(int k=0;k<6;k++){ float c=dot(hoja,nor(POS[k])); if(c>m){m=c;q=k;} } static int u=-1; if(q!=u||girov>2.2f){ u=q; juraT=0; } else if(q>=0){ static int hecha=-1; if(juraN==0) hecha=-1; if(q==hecha) break; juraT+=dt; if(q==pose[juraN]&&juraT>.7f){ hecha=q; juraN++; juraT=0; suena("listo",.8f,.8f+.15f*juraN); pVibra(.15f); if(juraN==3){ PG.ab[i]=1; suena("puerta",1,.6f); suena("altar",.7f); letr("El caballero recuerda.",3); guarda(); } } else if(q!=pose[juraN]&&juraT>1.5f&&juraN>0){ juraN=0; juraT=0; hecha=-1; suena("choque",.7f,.6f); letr("Ese no era el siguiente voto.",2); } } break; }
  // latido
  if(L==2&&!(J.it>>I_HUESO&1)) for(auto&e:ents) if(e.t==E_TUMBA&&e.p==tumba){ v3 v=cen(e)-J.p; v.y=0; float l=lon(v); if(l<10){ float k=lim(1.1f-l/10,0,1)*(.45f+.55f*fmaxf(0,dot(nor(v),frente(J.yaw)))); static float t=0; float a=t; t+=dt/mez(1.15f,.6f,k); bool s=(a<.28f&&t>=.28f); if(t>=1){ t-=1; s=true; } if(s){ pVibra(.03f+.11f*k); suena("latido",.10f+.55f*k*k,s&&a<.5f?.9f:1.05f); } } } }

#pragma once
#include "datos.h"
#include "plat.h"
enum Estado{ TITULO, CALIBRA, JUEGO, PAUSA, TEXTO, MUERTO, FINAL };
enum EEst{ D_DUERME,D_LEVANTA,D_QUIETO,D_VA,D_AVISO,D_ATACA,D_GUARDA,D_GOLPE,D_ATURDE,D_MUERE,D_MUERTO,D_CARGA,D_LANZA,D_TUMBA };

struct Jugador{ v3 p; float yaw,pitch,vy; bool aire; float vida; int vmax; float agu; int frasco,fmax; uint32_t it; float inv; float rt; int rd; float esc,tesc; float carga; bool cargada; float tb; bool bRodo; float beb; float tem; float paso; float salto; v3 vs; v3 ret; float rot; int reg; bool llevaC; float caliz; v3 emb; float borde,tborde; v3 patada; };
struct Ene{ int t,ent,pj; v3 p; float yaw,vida,vmax; int e; float te; const Clip*c; float ta,va; bool buc; float cd,gang,flash,esc; v3 emp; int golpe; bool jefe,visto,dio; int fase,serie; float tcampo; float post,tpost; v3 bd; float bt,bA,tw; bool crit,muerto; float tbar,vlag,dsum,tsum; int dir; float ang,alt,valt,des,abre; int combo,estilo; float duro; };
static inline bool vivo(const Ene&e){ return e.e!=D_MUERE&&e.e!=D_MUERTO&&!e.muerto; }
struct Mancha{ v3 p,n; float s,t,r; }; struct Destello{ v3 p; float a,t,t0,l; uint32_t c; };
struct Bola{ v3 p,v; float t; bool mia; int dueno; int tipo; };
struct Chispa{ v3 p,v; float t,t0,g,s; uint8_t c[4]; int m; float r,vr; };
struct Partida{ char mag[8]; uint32_t it; int vmax,fmax,aL,ax,az; float tiempo; int muertes; uint8_t ab[512]; uint8_t ex[256]; uint32_t semilla; };
extern Estado est; extern float tEst,reloj,dtG; extern Jugador J; extern std::vector<Ene> ene; extern std::vector<Bola> bolas; extern std::vector<Chispa> chis; extern Partida PG;
extern std::vector<float> abr; extern std::vector<int> entEn; extern Entrada en; extern bool hayCal,hayPartida; extern int calPaso;
extern v3 hoja,hojaF; extern float girov; extern bool tajando; extern v3 trazo[12][2]; extern int nTrazo; extern int cercano; extern const char*accion; extern int fijado;
extern float mapYaw,mapPit,mapDist; extern v3 mapPan; extern float tZona; extern std::string cartel,letrero; extern float tLetrero; extern int itemNuevo; extern float tItem; extern float fundido; extern float tHerida; extern int regAct; extern std::vector<std::string> dialogo; extern int iDial; extern int menuP;
extern int nNivel(float y); 
bool abierta(int L,int x,int z); float suelo(float x,float z,float y,bool&ok); int nivel(float y); int entCelda(int L,int x,int z);
void iniJuego(); void nueva(); void actualiza(float dt); void reaparece(bool todos); void pinta(); void suena(const char*n,float vol=1,float ton=1); void suenaEn(const char*n,v3 p,float vol=1,float ton=1); void musica(const char*n); void audioJuego(); void robot(float dt); void di(const char*t); void letr(const char*t,float s=3); float azar(); float azar(float a,float b); void chispas(v3 p,int n,float v,uint32_t col,float s,float g,float t,int m=-1); void guarda(); const char*nombreItem(int i); float explorado(); bool vence(int t); void hacedano(Ene&e,float d,v3 dir,v3 corte=V3(0,0,0),int fuerza=0); extern float congela; extern v3 hojaV,hojaFV; extern std::vector<Mancha> manchas; extern std::vector<Destello> dest; void aplasta(float t); void camposActualiza(); extern std::vector<short> campo; void dano(float d,v3 de,Ene*quien,bool bloqueable=true,float ang=99); float anguloHoja();
static inline v3 frente(float y){return V3(sinf(y),0,-cosf(y));} static inline v3 derecha(float y){return V3(cosf(y),0,sinf(y));}
extern v3 ojo; extern float camYaw,camPit,camRol; extern int robotFoto,robotSalta;
// acertijos
void acIni(); void acSemilla(); void acPaso(float dt); void acPinta3D(); void acPintaManos(const M4&Pm,float S,v3 l); void acPintaMapa(); void acTexto(); bool acUsa(int i,bool pul); bool falsa(int L,int x,int z); bool rota(int L,int x,int z); v3 acPose(int i); int acTumba(); void acOlvida(); bool acSala(); extern int juraN;

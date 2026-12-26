#pragma once
#include "gfx.h"
#include "mates.h"
#include <vector>
#include <string>
struct Tex{ std::string n; int id,w,h; };
struct Grupo{ int tex,ini,n; };
struct Modelo{ std::string n; std::vector<Grupo> g; Malla m; };
struct Letra{ float x,y,w,h,a; };
struct Clip{ char n[16]; int ini,n_; float dt; };
struct Persona{ std::string n; int nv,nf; float k; std::vector<Grupo> g; std::vector<Clip> c; std::vector<V> base; std::vector<uint16_t> ix; const int16_t*f; Malla m; const Clip&clip(const char*q)const; };
enum{ Z_M,Z_A,Z_C,Z_B,Z_T };
enum{ T_NADA,T_SUELO,T_HUECO,T_ESC,T_ESCSUP };
enum{ C_NO,C_PUERTA,C_HIERRO,C_MURO,C_ZARZA,C_ABISMO,C_TRANCA,C_JEFE,C_PUERTAB };
struct Celda{ uint8_t t,zona,dk,cierre,reg,l[3]; int d()const{return dk&3;} int k()const{return dk>>2;} };
struct Trozo{ v3 a,b; Modelo m; };
struct Llama{ v3 p; float t; int tipo; };
struct Circ{ int L; float x,z,r; };
struct Barril{ bool b; int L; float x,z,an; bool roto; };
enum{ E_ZOMBI,E_ORCO,E_BRUJA,E_ELFO,E_REY,E_REINA,E_COFRE,E_ALTAR,E_ESPADA,E_LORE,E_PINCHOS,E_PUERTA,E_HIERRO,E_MURO,E_ZARZA,E_ABISMO,E_TRANCA,E_JEFE,E_PUERTAB,E_CALIZ,E_RELIEVE,E_TUMBA,E_FANTASMA };
enum{ I_NADA,I_LLAVE,I_GUANTE,I_BOTAS,I_FUEGO,I_POCION,I_CORAZON,I_HUESO };
struct Ent{ int t,L,x,z,d,p; };
struct Region{ std::string n; int zona,L; Malla m; int nc,nl; v3 c; };
extern std::vector<Tex> tex; extern Letra letras[2][256]; extern std::vector<Modelo> mod; extern std::vector<Persona> pers;
extern int MW,MH,ML; extern std::vector<Celda> cel; extern std::vector<Trozo> trozos; extern std::vector<Llama> llamas; extern std::vector<Circ> circ; extern std::vector<Barril> barr; extern std::vector<Ent> ents; extern std::vector<Region> regs;
struct Son{ std::string n; const int16_t*d; int len; bool bucle; }; extern std::vector<Son> sons;
bool carga(); int tx(const char*n); int md(const char*n); int pj(const char*n); int so(const char*n);
static const float TAM=3,ALTO=4.5f;
static inline Celda*celda(int L,int x,int z){ return (L<0||x<0||z<0||L>=ML||x>=MW||z>=MH)?0:&cel[(L*MH+z)*MW+x]; }

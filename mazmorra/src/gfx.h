// Capa grafica minima: triangulos con textura, color por vertice, niebla y 4 luces.
#pragma once
#include <stdint.h>
struct V{ float x,y,z,u,v; uint8_t c[4]; };
struct Malla{ void*vb=0; void*ib=0; int nv=0,ni=0; unsigned a=0,b=0,d=0; };
enum{ TELE=0, PAD=1 };
enum{ M_OPACO=0, M_ALFA=1, M_SUMA=2 };
bool gIni();
void gFin();
bool gSigue();                       // procesa el sistema; false = salir
void gAbre(); void gCierra();        // principio y fin de fotograma
void gPantalla(int cual,float r,float g,float b);
void gAcaba(int cual);
int  gTextura(int w,int h,const uint8_t*rgba,bool suave,bool repite);
void gMalla(Malla&m,const V*v,int nv,const uint16_t*i,int ni);
void gVP(const float*m); void gModelo(const float*m);
void gTinte(float r,float g,float b,float a);
void gNiebla(float ini,float fin,float amb,float r,float g,float b);
void gLuz(int i,float x,float y,float z,float radio,float r,float g,float b);
void gModo(int mezcla,bool zprueba,bool zescribe,bool caras,float corte);
void gTex(int t);
void gPinta(const Malla&m,int ini=0,int n=-1);
void gSuelto(const V*v,int n);       // triangulos sueltos, se copian al momento
void gDinamica(const V*v,int nv,const Malla&ix,int ini,int n,bool nueva); // vertices nuevos con los indices de otra malla
extern int gAncho[2],gAlto[2];

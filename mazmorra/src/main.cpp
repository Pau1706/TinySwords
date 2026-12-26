#include "juego.h"
#ifndef __WIIU__
#include <stdlib.h>
static bool toca(){ static int r=getenv("RAPIDO")?atoi(getenv("RAPIDO")):1,n=0; return ++n%r==0; }
#else
static bool toca(){ return true; }
#endif
int main(int,char**){
  if(!gIni()) return 1; pIni();
  if(!carga()){ pTraza("no se pueden leer los datos"); gFin(); return 1; }
  iniJuego(); double t=pReloj(); double tf=t; int nf=0,nsk=0; bool ini=false;
  while(gSigue()){ double q=pReloj(); float dt=(float)(q-t); t=q; if(dt>.05f) dt=.05f; if(dt<.001f) dt=.001f; if(!ini){ini=true;dt=.016f;} if(pPrueba) dt=1/60.f;
    pLee(en); actualiza(dt); if(toca()&&(robotSalta<2||++nsk%robotSalta==0)) pinta(); if(++nf>=600){ pTraza("fps %.1f",nf/(q-tf)); nf=0; tf=q; } }
  pFin(); gFin(); return 0; }

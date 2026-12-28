// Lo que cambia entre la consola y el ordenador: mandos, audio y ficheros.
#pragma once
#include "mates.h"
#include <vector>
#include <stdint.h>
enum{ B_A=1,B_B=2,B_C=4,B_Z=8,B_MAS=16,B_MENOS=32,B_1=64,B_2=128,B_ARR=256,B_ABA=512,B_IZQ=1024,B_DER=2048 };
struct Entrada{
  float mx=0,my=0;            // nunchuk
  uint32_t b=0,p=0;           // pulsados, recien pulsados
  bool mando=false,nunchuk=false,mplus=false,porPad=false;
  M3 dir=id3(); v3 acc={0,0,0};  // lectura cruda del MotionPlus
  float ex=0,ey=0; bool hayEx=false; // palanca derecha del GamePad: espada de repuesto
  v3 hoja={0,.5f,-.85f}; bool hayHoja=false; // el robot de pruebas pone la hoja a mano
  float giroBot=0; int ext=0,modo=0; bool mpNuevo=false; float irx=0,iry=0; bool ir=false; // puntero de la barra de sensores
  float px=0,py=0,pz=0;       // mapa con el propio GamePad
};
bool pIni(); void pFin();
void pLee(Entrada&e); void pVibra(float s); void pRecentra();
double pReloj();
bool pDatos(std::vector<uint8_t>&d);
bool pGuarda(const char*f,const void*d,int n); int pCarga(const char*f,void*d,int n);
extern void (*pMezcla)(int16_t*s,int n); // audio estereo a 48000
extern const char*pPrueba;               // guion del robot de pruebas
void pTraza(const char*f,...);

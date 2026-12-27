#ifndef __WIIU__
#include "plat.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string>
void pTraza(const char*f,...){ va_list a; va_start(a,f); vprintf(f,a); va_end(a); puts(""); fflush(stdout); }
void (*pMezcla)(int16_t*,int)=0; const char*pPrueba=0; static std::string g; static double t;
bool pIni(){ if(const char*p=getenv("GUION")){ FILE*f=fopen(p,"rb"); char b[4000]; int n=fread(b,1,3999,f); b[n]=0; fclose(f); g=b; pPrueba=g.c_str(); } return true; }
void pFin(){} double pReloj(){ return t+=1/60.; } void pVibra(float){} void pRecentra(){}
bool pDatos(std::vector<uint8_t>&d){ FILE*f=fopen(getenv("DATOS"),"rb"); fseek(f,0,SEEK_END); d.resize(ftell(f)); fseek(f,0,SEEK_SET); fread(d.data(),1,d.size(),f); fclose(f); return true; }
bool pGuarda(const char*n,const void*d,int s){ FILE*f=fopen((std::string("/tmp/")+n).c_str(),"wb"); fwrite(d,1,s,f); fclose(f); return true; }
int pCarga(const char*n,void*d,int s){ if(!getenv("PARTIDA")) return 0; FILE*f=fopen((std::string("/tmp/")+n).c_str(),"rb"); if(!f) return 0; int r=fread(d,1,s,f); fclose(f); return r; }
void pLee(Entrada&e){ e.b=e.p=0; e.giroBot=0; e.mx=e.my=0; e.mando=e.nunchuk=true; e.mplus=false; }
#endif

#ifdef __WIIU__
#include "plat.h"
#include "mpls.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string>
#include <sys/stat.h>
#include <coreinit/debug.h>
#include <coreinit/time.h>
#include <coreinit/energysaver.h>
#include <vpad/input.h>
#include <padscore/kpad.h>
#include <padscore/wpad.h>
#include <whb/sdcard.h>
void pTraza(const char*f,...){ char b[400]; va_list a; va_start(a,f); vsnprintf(b,400,f,a); va_end(a); OSReport("MZ %s\n",b); }
#include "audio.inl"
const char*pPrueba=0; static std::string guion,sd; static void*mpw; static int vib; static uint32_t antes;
static float zmA,zmB;
bool pIni(){
  VPADInit(); KPADInit(); WPADEnableURCC(TRUE);
  mpw=malloc(KPADGetMplsWorkSize()); KPADSetMplsWorkarea(mpw);
  IMDisableAPD(); IMDisableDim();
  if(WHBMountSdCard()){ const char*p=WHBGetSdCardMountPath(); if(p) sd=p; }
  if(sd.size()){ mkdir((sd+"/wiiu").c_str(),0777); mkdir((sd+"/wiiu/apps").c_str(),0777); mkdir((sd+"/wiiu/apps/reyhueco").c_str(),0777); sd+="/wiiu/apps/reyhueco/"; }
  FILE*f=fopen("/vol/content/prueba.txt","rb"); if(f){ char b[4000]; int n=fread(b,1,3999,f); b[n]=0; guion=b; pPrueba=guion.c_str(); fclose(f); }
  audioIni(); return true; }
void pFin(){ audioFin(); if(sd.size()) WHBUnmountSdCard(); KPADShutdown(); }
double pReloj(){ return (double)OSTicksToMicroseconds(OSGetSystemTime())/1e6; }
bool pDatos(std::vector<uint8_t>&d){ FILE*f=fopen("/vol/content/datos.bin","rb"); if(!f){pTraza("sin datos.bin");return false;} fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); d.resize(n); long r=fread(d.data(),1,n,f); fclose(f); return r==n; }
bool pGuarda(const char*n,const void*d,int s){ if(sd.empty()) return false; FILE*f=fopen((sd+n).c_str(),"wb"); if(!f) return false; bool k=fwrite(d,1,s,f)==(size_t)s; fclose(f); return k; }
int pCarga(const char*n,void*d,int s){ if(sd.empty()) return 0; FILE*f=fopen((sd+n).c_str(),"rb"); if(!f) return 0; int r=fread(d,1,s,f); fclose(f); return r; }
void pVibra(float s){ int v=(int)(s*60); if(v>vib) vib=v; }
void pRecentra(){}
void pLee(Entrada&e){
  uint32_t b=0; e.mx=e.my=0; e.hayEx=false; e.mando=e.nunchuk=e.mplus=e.porPad=false; e.ir=false; e.giroBot=0; e.px=e.py=e.pz=0;
  static int canal=0;
  KPADStatus k[8]; KPADError er=KPAD_ERROR_OK; int n=0;
  for(int c=0;c<4&&n<=0;c++){ int q=(canal+c)&3; WPADExtensionType t; if(WPADProbe((WPADChan)q,&t)!=0) continue; if(t==WPAD_EXT_PRO_CONTROLLER) continue; n=KPADReadEx((KPADChan)q,k,8,&er); if(n>0||er==KPAD_ERROR_NO_SAMPLES){ canal=q; if(n<=0){ static KPADStatus ul; k[0]=ul; e.mando=true; break; } } }
  static uint32_t ub; static float ux,uy; static M3 ud=id3(); static v3 ua={0,0,0}; static bool unk,ump; bool mpN=false;
  if(n>0){ const KPADStatus&s=k[0]; uint32_t h=s.hold; ub=0;
    int x=s.extensionType; static Mpls mp[4]; int st=KPADGetMplsStatus((KPADChan)canal); int orden=mp[canal].paso(st,x==WPAD_EXT_NUNCHUK?1:x==WPAD_EXT_MPLUS_NUNCHUK?6:0); unk=mp[canal].nun; e.ext=x; e.modo=st;
    if(h&WPAD_BUTTON_A)ub|=B_A; if(h&WPAD_BUTTON_B)ub|=B_B; if(h&WPAD_BUTTON_PLUS)ub|=B_MAS; if(h&WPAD_BUTTON_MINUS)ub|=B_MENOS; if(h&WPAD_BUTTON_1)ub|=B_1; if(h&WPAD_BUTTON_2)ub|=B_2;
    if(h&WPAD_BUTTON_UP)ub|=B_ARR; if(h&WPAD_BUTTON_DOWN)ub|=B_ABA; if(h&WPAD_BUTTON_LEFT)ub|=B_IZQ; if(h&WPAD_BUTTON_RIGHT)ub|=B_DER;
    if(x==WPAD_EXT_NUNCHUK||x==WPAD_EXT_MPLUS_NUNCHUK){ ux=uy=0; uint32_t q=s.nunchuk.hold|h; if(q&WPAD_BUTTON_Z)ub|=B_Z; if(q&WPAD_BUTTON_C)ub|=B_C; ux=s.nunchuk.stick.x; uy=s.nunchuk.stick.y; }
    if(!unk) ux=uy=0;
    static bool antesMp=false; if(st&&!antesMp) mpN=true; antesMp=st!=0; ump=st!=0;
    if(orden==MP_APAGA) KPADDisableMpls((KPADChan)canal); else if(orden) KPADEnableMpls((KPADChan)canal,orden==MP_NUN?WPAD_MPLS_MODE_MPLS_NUNCHUK:WPAD_MPLS_MODE_MPLS_ONLY);
    const KPADBase3D&d=s.mplus.dir; ud={{d.x.x,d.x.y,d.x.z},{d.y.x,d.y.y,d.y.z},{d.z.x,d.z.y,d.z.z}}; ua={s.acc.x,s.acc.y,s.acc.z}; e.mando=true; e.ir=s.posValid>0; e.irx=s.pos.x; e.iry=s.pos.y; }
  if(e.mando){ b|=ub; e.nunchuk=unk; e.mplus=ump; e.mpNuevo=mpN; e.mx=ux; e.my=uy; e.dir=ud; e.acc=ua; }
  if(vib>0){ vib--; WPADControlMotor((WPADChan)canal,vib>0?TRUE:FALSE); }
  VPADStatus v; VPADReadError ve; if(VPADRead(VPAD_CHAN_0,&v,1,&ve)>0&&ve==VPAD_READ_SUCCESS){ uint32_t h=v.hold; uint32_t c=0;
    if(h&VPAD_BUTTON_A)c|=B_A; if(h&(VPAD_BUTTON_B|VPAD_BUTTON_ZL))c|=B_B; if(h&VPAD_BUTTON_L)c|=B_A; if(h&VPAD_BUTTON_PLUS)c|=B_MAS; if(h&VPAD_BUTTON_MINUS)c|=B_MENOS; if(h&VPAD_BUTTON_ZR)c|=B_C; if(h&VPAD_BUTTON_R)c|=B_Z; if(h&VPAD_BUTTON_X)c|=B_1; if(h&VPAD_BUTTON_Y)c|=B_2;
    if(h&VPAD_BUTTON_UP)c|=B_ARR; if(h&VPAD_BUTTON_DOWN)c|=B_ABA; if(h&VPAD_BUTTON_LEFT)c|=B_IZQ; if(h&VPAD_BUTTON_RIGHT)c|=B_DER; b|=c;
    if(!e.mando||!e.nunchuk){ e.mx=v.leftStick.x; e.my=v.leftStick.y; e.ex=v.rightStick.x; e.ey=v.rightStick.y; e.hayEx=true; e.porPad=true; }
    else { e.px=v.leftStick.x; e.py=v.leftStick.y; e.pz=v.rightStick.y; } }
  e.p=b&~antes; e.b=b; antes=b; }
#endif

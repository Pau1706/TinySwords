// Audio comun con SDL2 (solo audio, sin ventana)
#define SDL_MAIN_HANDLED
#include <SDL.h>
void (*pMezcla)(int16_t*,int)=0;
static SDL_AudioDeviceID adev;
static void cbA(void*,Uint8*s,int n){ if(pMezcla) pMezcla((int16_t*)s,n/4); else memset(s,0,n); }
static void audioIni(){ SDL_SetMainReady(); if(SDL_InitSubSystem(SDL_INIT_AUDIO)){ pTraza("audio: %s",SDL_GetError()); return; } SDL_AudioSpec w,h; memset(&w,0,sizeof w); w.freq=48000;w.format=AUDIO_S16SYS;w.channels=2;w.samples=1024;w.callback=cbA; adev=SDL_OpenAudioDevice(0,0,&w,&h,0); if(adev) SDL_PauseAudioDevice(adev,0); else pTraza("audio: %s",SDL_GetError()); }
static void audioFin(){ if(adev) SDL_CloseAudioDevice(adev); SDL_QuitSubSystem(SDL_INIT_AUDIO); }

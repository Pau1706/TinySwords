#pragma once
#include <math.h>
#include <string.h>
struct v3{ float x,y,z; };
static inline v3 V3(float x,float y,float z){return {x,y,z};}
static inline v3 operator+(v3 a,v3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};} static inline v3 operator-(v3 a,v3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
static inline v3 operator*(v3 a,float k){return {a.x*k,a.y*k,a.z*k};} static inline float dot(v3 a,v3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static inline v3 cruz(v3 a,v3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};} static inline float lon(v3 a){return sqrtf(dot(a,a));}
static inline v3 nor(v3 a){float l=lon(a);return l>1e-6f?a*(1/l):V3(0,0,1);}
static inline float lim(float v,float a,float b){return v<a?a:v>b?b:v;} static inline float mez(float a,float b,float t){return a+(b-a)*t;}
static inline v3 mez(v3 a,v3 b,float t){return a+(b-a)*t;} static const float PI=3.14159265f;
static inline float angd(float a){ while(a>PI)a-=2*PI; while(a<-PI)a+=2*PI; return a; }
struct M4{ float m[16]; }; // columnas
static inline M4 iden(){M4 r;memset(&r,0,sizeof r);r.m[0]=r.m[5]=r.m[10]=r.m[15]=1;return r;}
static inline M4 operator*(const M4&a,const M4&b){M4 r;for(int c=0;c<4;c++)for(int f=0;f<4;f++){float s=0;for(int k=0;k<4;k++)s+=a.m[k*4+f]*b.m[c*4+k];r.m[c*4+f]=s;}return r;}
static inline M4 mueve(v3 p){M4 r=iden();r.m[12]=p.x;r.m[13]=p.y;r.m[14]=p.z;return r;}
static inline M4 escala(float x,float y,float z){M4 r=iden();r.m[0]=x;r.m[5]=y;r.m[10]=z;return r;}
static inline M4 rotY(float a){M4 r=iden();float c=cosf(a),s=sinf(a);r.m[0]=c;r.m[2]=-s;r.m[8]=s;r.m[10]=c;return r;}
static inline M4 rotX(float a){M4 r=iden();float c=cosf(a),s=sinf(a);r.m[5]=c;r.m[6]=s;r.m[9]=-s;r.m[10]=c;return r;}
static inline M4 rotZ(float a){M4 r=iden();float c=cosf(a),s=sinf(a);r.m[0]=c;r.m[1]=s;r.m[4]=-s;r.m[5]=c;return r;}
static inline M4 ejes(v3 x,v3 y,v3 z,v3 p){M4 r=iden();r.m[0]=x.x;r.m[1]=x.y;r.m[2]=x.z;r.m[4]=y.x;r.m[5]=y.y;r.m[6]=y.z;r.m[8]=z.x;r.m[9]=z.y;r.m[10]=z.z;r.m[12]=p.x;r.m[13]=p.y;r.m[14]=p.z;return r;}
static inline v3 por(const M4&a,v3 p){return {a.m[0]*p.x+a.m[4]*p.y+a.m[8]*p.z+a.m[12],a.m[1]*p.x+a.m[5]*p.y+a.m[9]*p.z+a.m[13],a.m[2]*p.x+a.m[6]*p.y+a.m[10]*p.z+a.m[14]};}
static inline M4 persp(float fovy,float asp,float n,float f){M4 r;memset(&r,0,sizeof r);float h=1/tanf(fovy/2);r.m[0]=h/asp;r.m[5]=h;r.m[10]=(f+n)/(n-f);r.m[11]=-1;r.m[14]=2*f*n/(n-f);return r;}
static inline M4 orto(float w,float h){M4 r=iden();r.m[0]=2/w;r.m[5]=-2/h;r.m[10]=-.01f;r.m[12]=-1;r.m[13]=1;return r;}
struct M3{ v3 x,y,z; }; // filas
static inline v3 por(const M3&a,v3 p){return {dot(a.x,p),dot(a.y,p),dot(a.z,p)};}
static inline M3 tra(const M3&a){return {{a.x.x,a.y.x,a.z.x},{a.x.y,a.y.y,a.z.y},{a.x.z,a.y.z,a.z.z}};}
static inline M3 operator*(const M3&a,const M3&b){M3 t=tra(b);return {{dot(a.x,t.x),dot(a.x,t.y),dot(a.x,t.z)},{dot(a.y,t.x),dot(a.y,t.y),dot(a.y,t.z)},{dot(a.z,t.x),dot(a.z,t.y),dot(a.z,t.z)}};}
static inline M3 id3(){return {{1,0,0},{0,1,0},{0,0,1}};}

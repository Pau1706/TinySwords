// Luz de las antorchas por vertice, con sombras del propio laberinto. gcc -O3 -shared -fPIC -ffast-math
#include <math.h>
#include <stdint.h>
static const uint8_t*vx; static int W,H,N;
static inline int aire(float x,float y,float z){ int i=(int)floorf(x/3),k=(int)floorf(z/3),h=(int)floorf(y/1.5f); if(i<0||k<0||h<0||i>=W||k>=H||h>=N) return 0; return vx[(h*H+k)*W+i]; }
void luz(const uint8_t*v,int w,int h,int n,const float*p,const float*no,int np,const float*L,int nl,const float*amb,float*out){
  vx=v;W=w;H=h;N=n;
  for(int a=0;a<np;a++){ float x=p[a*3]+no[a*3]*.08f,y=p[a*3+1]+no[a*3+1]*.08f,z=p[a*3+2]+no[a*3+2]*.08f; float r=amb[a*3],g=amb[a*3+1],b=amb[a*3+2];
    float oc=0; for(int s=0;s<8;s++) oc+=!aire(x+no[a*3]*.35f+((s&1)?.45f:-.45f),y+no[a*3+1]*.35f+((s&2)?.45f:-.45f),z+no[a*3+2]*.35f+((s&4)?.45f:-.45f));
    float ao=1-.085f*oc;
    r*=ao;g*=ao;b*=ao;
    for(int l=0;l<nl;l++){ const float*q=L+l*7; float dx=q[0]-x,dy=q[1]-y,dz=q[2]-z,d2=dx*dx+dy*dy+dz*dz; if(d2>q[3]*q[3]) continue; float d=sqrtf(d2)+1e-4f;
      float nd=(dx*no[a*3]+dy*no[a*3+1]+dz*no[a*3+2])/d; nd=.3f+.7f*nd; if(nd<=0) continue;
      int ns=(int)(d/.25f)+1; int ok=1; for(int s=1;s<ns;s++){ float t=(float)s/ns; if(!aire(x+dx*t,y+dy*t,z+dz*t)){ok=0;break;} } if(!ok) continue;
      float f=1-d2/(q[3]*q[3]); f=f*f*nd*(.6f+.4f*ao); r+=q[4]*f; g+=q[5]*f; b+=q[6]*f; }
    out[a*3]=r;out[a*3+1]=g;out[a*3+2]=b; } }

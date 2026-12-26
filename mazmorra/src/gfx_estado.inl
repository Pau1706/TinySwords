struct Vista{ float vp[16],fog[4],luz[4][4],luzC[4][4]; }; struct Objeto{ float m[16],t[4]; };
static Vista gv; static Objeto go; static float gp[4]; static bool sv=true,so=true,sp=true;
void gVP(const float*m){memcpy(gv.vp,m,64);sv=true;} void gModelo(const float*m){memcpy(go.m,m,64);so=true;}
void gTinte(float r,float g,float b,float a){go.t[0]=r;go.t[1]=g;go.t[2]=b;go.t[3]=a;so=true;}
void gNiebla(float i,float f,float a,float r,float g,float b){gv.fog[0]=i;gv.fog[1]=1/(f-i);gv.fog[2]=a;gp[0]=r;gp[1]=g;gp[2]=b;sv=sp=true;}
void gLuz(int i,float x,float y,float z,float R,float r,float g,float b){float*l=gv.luz[i],*c=gv.luzC[i];l[0]=x;l[1]=y;l[2]=z;l[3]=1/(R*R);c[0]=r;c[1]=g;c[2]=b;sv=true;}

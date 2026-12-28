// Decide cuando y en que modo encender el MotionPlus para no perder nunca el Nunchuk.
// En modo "solo" (4) el mando deja de informar del Nunchuk, asi que solo se usa como ultimo recurso y se vuelve a mirar.
#pragma once
enum{ MP_NADA=0, MP_APAGA=-1, MP_SOLO=4, MP_NUN=5 };
struct Mpls{ int gracia=70,espera=0,fallos=0,sin=0,tope=180,conN=0; bool nun=false;
  int paso(int st,int ext){ // st: modo activo (0 apagado); ext: extension que ve la consola
    bool ve=ext==1||ext==6; if(ve){ conN=20; } else if(conN>0) conN--; nun=conN>0;
    if(st==0){ sin=0; if(espera>0){ espera--; return MP_NADA; } if(!ve&&gracia>0){ gracia--; return MP_NADA; } espera=70; if(ve||fallos<2){ if(!ve) fallos++; return MP_NUN; } fallos=0; return MP_SOLO; }
    if(ve){ sin=0; tope=180; fallos=0; if(st==MP_SOLO){ espera=20; gracia=0; return MP_APAGA; } return MP_NADA; }
    if(++sin>tope){ sin=0; if(tope<1440) tope*=2; espera=20; gracia=70; return MP_APAGA; } return MP_NADA; } };

# python3 sonidos.py <datos>: efectos y musica sintetizados desde cero (22050 Hz, mono)
import numpy as np,sys,pickle,wave
SR=22050; R=np.random.RandomState(8); D=sys.argv[1]; OUT=[]
t_=lambda s:np.arange(int(s*SR))/SR
def filtra(x,lo=0,hi=11025,sua=.25):   # filtro por FFT con bordes suaves
    X=np.fft.rfft(x); f=np.fft.rfftfreq(len(x),1/SR); g=np.ones(len(f))
    if lo>0: g*=1/(1+(lo/np.maximum(f,1))**(1/sua))
    if hi<11025: g*=1/(1+(f/hi)**(1/sua))
    return np.fft.irfft(X*g,len(x))
def ruido(s): return R.randn(int(s*SR))
def env(n,a,d,p=1.0): t=np.arange(n)/SR; return np.minimum(1,t/max(a,1e-4))*np.exp(-np.maximum(0,t-a)/d)**p
def eco(x,s=1.2,mez=.35,hi=3500,cola=None):
    n=int(s*SR*1.6); ir=R.randn(n)*np.exp(-np.arange(n)/(s*SR*.32)); ir=filtra(ir,120,hi); ir/=np.sqrt((ir**2).sum()); L=len(x)+(n if cola is None else int(cola*SR)); N=len(x)+n; y=np.fft.irfft(np.fft.rfft(x,N)*np.fft.rfft(ir,N),N); o=np.zeros(N); o[:len(x)]=x; return (o*(1-mez)+y*mez)[:L]
def norma(x,p=.9): return x/(np.abs(x).max()+1e-9)*p
def guarda(n,x,v=.9,b=0):
    if not b: x=x*np.minimum(1,(len(x)-np.arange(len(x)))/(.02*SR))
    OUT.append((n,(norma(x,v)*32000).astype('<i2'),b))
def seno(f,s,ph=0): 
    f=np.broadcast_to(f,(int(s*SR),)); return np.sin(2*np.pi*np.cumsum(f)/SR+ph)
def metal(fs,s,d,ruid=.2): t=t_(s); x=sum(np.sin(2*np.pi*f*t+i)*np.exp(-t/(d*(1-.09*i)+.01))/(1+.35*i) for i,f in enumerate(fs)); return x+ruid*filtra(ruido(s),3000)*np.exp(-t/.02)
# --- efectos ---
def zum(s,f0,f1,v): t=t_(s); n=ruido(s); e=np.sin(np.pi*np.minimum(1,t/s))**1.6; a=filtra(n,f0,f0*2.2); b=filtra(n,f1,f1*2.2); k=np.sin(np.pi*t/s); return (a*(1-k)+b*k)*e
guarda('tajo',zum(.24,420,1500,1)+.8*zum(.24,140,420,1),.6); guarda('tajoG',zum(.42,220,800,1),.8); guarda('tajoF',zum(.4,350,2400,1)+.5*metal([660,990,1480],.4,.15),.8)
guarda('choque',eco(metal([523,1187,1933,2741,3907,5200],.7,.16,.7),.7,.25),.85); guarda('parada',eco(metal([880,1320,1980,2970,4400,6200],1.3,.42,.5)+.8*np.pad(filtra(ruido(.08),60,400)*env(int(.08*SR),.001,.03),(0,int(1.3*SR)-int(.08*SR))),1.2,.35),.95)
guarda('bloquea',eco(filtra(ruido(.3),80,900)*env(int(.3*SR),.001,.05)*2+.5*metal([310,622,1240,2100],.3,.07,.3),.5,.2),.9); guarda('rompeg',eco(filtra(ruido(.6),60,1500)*env(int(.6*SR),.001,.12)+.5*metal([220,415,890],.6,.2),.8,.3),.95)
# --- golpe: chasquido, mazazo grave, desgarro humedo y un hilo de metal, con algo de sala ---
def granos(s,dens,lo,hi,d,ini=.008):
    n=int(s*SR); y=np.zeros(n); t=ini
    while t<s*.8:
        k=int(R.uniform(.003,.014)*SR); i=int(t*SR); 
        if i+k<n: y[i:i+k]+=R.randn(k)*np.hanning(k)*R.uniform(.3,1)*np.exp(-t/d)
        t+=R.exponential(1/dens)
    return filtra(y,lo,hi)*1.0
def golpe(s,f0,f1,dg,peso,hum,hierro,sala):
    n=int(s*SR); t=np.arange(n)/SR
    cl=filtra(R.randn(n),2200,9000)*np.exp(-t/.0035)
    gr=np.tanh(2.2*seno((f0-f1)*np.exp(-t*34)+f1,s))*np.exp(-t/dg)*np.minimum(1,t/.0015)
    cu=filtra(R.randn(n),90,480)*np.exp(-t/(dg*.55))
    de=norma(granos(s,170,650,4200,.085),1); fr=np.interp(t,[0,.05,.22,s],[2300,1500,520,380]); ph=R.randn(n); hu=norma(filtra(ph,300,1500)*(.5+.5*np.sign(np.sin(2*np.pi*np.cumsum(38+30*np.exp(-t*6))/SR)))*np.exp(-np.maximum(0,t-.02)/.075)*np.minimum(1,t/.012),1)
    me=sum(np.sin(2*np.pi*f*R.uniform(.97,1.03)*t)*np.exp(-t/d) for f,d in ((2480,.09),(3710,.07),(5320,.05),(1610,.06)))
    x=.55*norma(cl,1)+peso*norma(gr,1)+.8*norma(cu,1)+hum*de+hum*.9*hu+hierro*norma(me,1); x=np.tanh(1.5*x)
    return eco(x,sala,.16,2600,cola=sala*.5)
for i in range(5): guarda('corte%d'%i,golpe(.40,R.uniform(180,230),R.uniform(56,68),.07,1.0,R.uniform(.12,.2),.55,.5),.95)
for i in range(2): guarda('corteF%d'%i,golpe(.62,R.uniform(210,250),R.uniform(42,50),.13,1.35,.25,.7,.8),.98)
t=t_(1.5); b_=np.tanh(2.4*seno(110*np.exp(-t*16)+34,1.5))*np.exp(-t/.34)*np.minimum(1,t/.002); g_=golpe(.7,240,42,.15,1.2,.3,.8,.5); x=1.2*b_; x[:len(g_)]+=1.1*g_[:len(x)]; ch=.5*norma(metal([990,1480,2370,3300],1.5,.4,.1),1); guarda('critico',eco(np.tanh(1.2*(x+ch)),1.5,.24,2400),.98)
t=t_(1.5); m_=sum(np.sin(2*np.pi*f*t+f)*np.exp(-t/d)*a for f,d,a in ((392,.7,.8),(1046,.55,1),(1731,.42,.7),(2674,.3,.6),(3920,.2,.45),(5236,.12,.3))); guarda('postura',eco(.9*norma(m_,1)+1.1*np.tanh(2*seno(90*np.exp(-t*14)+38,1.5))*np.exp(-t/.26)+.5*filtra(ruido(1.5),1800,8000)*np.exp(-t/.012),1.6,.34),.95)
t=t_(1.5); cz=norma(granos(1.5,260,1800,8500,.55,.05),1)*.55+norma(filtra(ruido(1.5),250,2600)*np.minimum(1,t/.25)*np.exp(-t/.42),1)*.8+.35*norma(sum(np.sin(2*np.pi*f*t)*np.exp(-t/.5)*np.minimum(1,t/.2) for f in (587,740,880,1175)),1); guarda('ceniza',eco(cz,1.5,.35),.75)
t=t_(.32); guarda('carne',filtra(ruido(.32),70,1100)*env(len(t),.002,.055)+.9*seno(140*np.exp(-t*9)+45,.32)*env(len(t),.002,.08)+.35*filtra(ruido(.32),1500,4000)*env(len(t),.01,.03),.95)
t=t_(.5); guarda('herida',filtra(ruido(.5),60,700)*env(len(t),.002,.09)+1.0*seno(95*np.exp(-t*5)+38,.5)*env(len(t),.002,.16),.95)
def voz(s,f,form,asp=.25,mod=None):   # gruñido: sierra con formantes
    n=int(s*SR); f=np.broadcast_to(f,(n,)).copy(); f*=1+.03*np.interp(np.arange(n),np.linspace(0,n,int(s*30)+2),R.randn(int(s*30)+2)); ph=np.cumsum(f)/SR; x=2*(ph%1)-1; x+=.6*(2*((ph*.502)%1)-1); x+=asp*R.randn(n)*2; y=np.zeros(n)
    for fo,b,a in form: y+=a*filtra(x,fo-b,fo+b,.12)
    return y
FA=[(420,110,1),(980,160,.6),(2300,300,.25)]; FO=[(300,80,1),(700,120,.5),(1900,250,.15)]
n=int(1.0*SR); e=np.sin(np.pi*np.linspace(0,1,n))**.7; guarda('zgime',eco(voz(1.0,np.linspace(92,70,n)+8*np.sin(np.linspace(0,9,n)),FO,.4)*e,.7,.25),.75)
n=int(1.5*SR); e=np.minimum(1,np.arange(n)/SR/.05)*np.exp(-np.arange(n)/SR/.6); guarda('zmuere',eco(voz(1.5,np.linspace(120,48,n),FO,.55)*e,.8,.3),.8)
n=int(.7*SR); e=np.sin(np.pi*np.linspace(0,1,n)**.6)**.8; guarda('ogime',eco(voz(.7,np.linspace(74,96,n),FA,.35)*e,.6,.2),.8)
n=int(1.3*SR); e=np.minimum(1,np.arange(n)/SR/.03)*np.exp(-np.arange(n)/SR/.5); guarda('omuere',eco(voz(1.3,np.linspace(130,42,n),FA,.5)*e,.9,.3),.85)
n=int(2.6*SR); e=np.minimum(1,np.arange(n)/SR/.18)*np.exp(-np.maximum(0,np.arange(n)/SR-1.1)/.6); guarda('rugido',eco(np.tanh(2.5*norma(voz(2.6,np.interp(np.linspace(0,1,n),[0,.3,1],[52,78,36]),FA,.7)))*e,1.8,.4),.98)
t=t_(.55); guarda('aviso',eco(seno(1760,.55)*env(len(t),.002,.09)+.6*seno(2637,.55)*env(len(t),.002,.12),.6,.3),.5)
t=t_(.8); guarda('bola',filtra(ruido(.8),300,2200)*env(len(t),.03,.16)+.8*seno(520*np.exp(-t*3)+90,.8)*env(len(t),.01,.2),.75); t=t_(1.1); guarda('cargab',(seno(120+260*t**2,1.1)+.5*seno(181+390*t**2,1.1)+.3*filtra(ruido(1.1),500,3000))*(t/1.1)**1.3,.6)
t=t_(.5); guarda('puf',filtra(ruido(.5),200,1500)*env(len(t),.002,.1),.6)
def madera(s,k): x=np.zeros(int(s*SR)); 
def golpes(s,q):
    x=np.zeros(int(s*SR))
    for t0,f,a,d in q: n=int(min(.4,s-t0)*SR); t=np.arange(n)/SR; x[int(t0*SR):int(t0*SR)+n]+=a*(np.sin(2*np.pi*f*t)*np.exp(-t/d)+.8*filtra(R.randn(n),f*1.5,f*7)*np.exp(-t/(d*.6)))
    return x
guarda('caecuerpo',eco(golpes(.6,[(0,75,1.2,.07),(.05,110,.7,.05),(.16,88,.6,.05)])+.4*filtra(ruido(.6),200,1600)*np.exp(-t_(.6)/.05),.6,.2),.9)
guarda('madera',golpes(.7,[(0,170,1,.05),(.03,260,.8,.04),(.07,340,.6,.03),(.12,210,.5,.04),(.2,420,.3,.02),(.27,300,.25,.03),(.36,500,.15,.02)]),.9)
guarda('piedra',eco(golpes(1.4,[(k*.07*R.uniform(.6,1.4),R.uniform(60,190),1/(1+k*.35),.09) for k in range(12)])+filtra(ruido(1.4),40,260)*env(int(1.4*SR),.005,.35)*1.2,1.1,.3),.98)
guarda('fuego',filtra(ruido(1.1),120,1300)*env(int(1.1*SR),.04,.3)*(1+.5*np.interp(np.arange(int(1.1*SR)),np.arange(0,int(1.1*SR)+400,400),R.rand(int(1.1*SR)//400+2))),.9)
def puerta():
    s=1.7; n=int(s*SR); t=np.arange(n)/SR; f=np.interp(t,[0,.3,.8,1.2,s],[95,140,110,170,120])*(1+.1*np.interp(np.arange(n),np.arange(0,n+900,900),R.randn(n//900+2))); ph=np.cumsum(f)/SR; x=((ph%1)<.12)*1.0; x=filtra(x,300,2400)*np.sin(np.pi*np.minimum(1,t/1.25))**.5*(t<1.25); return eco(x*1.3+golpes(s,[(0,120,.9,.05),(1.28,70,1.6,.12)])*.8,1.2,.35)
guarda('puerta',puerta(),.85); guarda('cerrada',golpes(.35,[(0,150,1,.035),(.09,140,.8,.035)]),.6)
guarda('cofre',eco(golpes(.8,[(0,700,.5,.02),(.08,900,.5,.02),(.3,130,1,.07)])+np.pad(metal([1400,2300],.3,.05),(0,int(.8*SR)-int(.3*SR)))*.3,.7,.25),.8)
def campana(f,s,d): return metal([f,f*2.0,f*2.4,f*3.0,f*4.2,f*5.4],s,d,.05)
def notas(q,s,ins): 
    x=np.zeros(int(s*SR)+SR*3)
    for t0,f,d,a in q: y=ins(f,d)*a; i=int(t0*SR); x[i:i+len(y)]+=y[:len(x)-i]
    return x[:int(s*SR)]
M=lambda m:440*2**((m-69)/12)
guarda('tesoro',eco(notas([(0,M(62),1.4,1),(.22,M(65),1.4,1),(.44,M(69),1.4,1),(.66,M(74),2.4,1.2),(.66,M(50),2.4,1),(.66,M(57),2.4,.8)],3,lambda f,d:campana(f,d,.55*d)),2,.45),.75)
guarda('victoria',eco(notas([(0,M(38),4,1.2),(0,M(50),4,1),(0,M(57),4,.8),(1.1,M(62),3.4,.8),(1.1,M(65),3.4,.7),(2.0,M(69),2.6,.7)],4.6,lambda f,d:campana(f,d,.8*d)),2.6,.5),.8)
def coro(f,s,vo=((620,110,1),(1050,140,.55),(2600,300,.22)),n=6):
    N=int(s*SR); y=np.zeros(N); t=np.arange(N)/SR
    for i in range(n): d=2**((R.randn()*9)/1200); ph=np.cumsum(f*d*(1+.0045*np.sin(2*np.pi*(4.6+R.rand())*t+R.rand()*6)))/SR+R.rand(); y+=2*(ph%1)-1
    o=np.zeros(N)
    for fo,b,a in vo: o+=a*filtra(y,fo-b,fo+b,.14)
    return o+.18*filtra(y,0,f*1.5)
def suave(x,a,r): n=len(x); t=np.arange(n)/SR; T=n/SR; return x*np.minimum(1,t/a)*np.minimum(1,np.maximum(0,(T-t))/r)
guarda('muerte',eco(suave(coro(M(38),3.4)+coro(M(39),3.4)*.8+coro(M(45),3.4)*.5,.05,2.8)+np.pad(golpes(1,[(0,48,3,.3)]),(0,int(3.4*SR)-SR)),2.5,.45),.9)
guarda('altar',eco(suave(coro(M(62),2.6)+coro(M(69),2.6)*.7+coro(M(74),2.6)*.4,.25,1.9)+.12*notas([(0,M(86),2,1),(.18,M(93),2,.7)],2.6,lambda f,d:campana(f,d,.6)),2,.45),.7)
t=t_(.9); guarda('cura',eco(sum(seno(M(m)*1.0,.9)*env(len(t),.05+.07*i,.25) for i,m in enumerate((69,74,78,81))),1.2,.4),.55)
t=t_(.7); b=np.zeros(len(t)); 
for k in range(5): i=int((.05+k*.13)*SR); n=int(.09*SR); q=np.arange(n)/SR; b[i:i+n]+=np.sin(2*np.pi*np.cumsum(260+k*22+900*q)/SR)*np.sin(np.pi*q/.09)
guarda('bebe',b+.1*filtra(ruido(.7),400,1500)*np.sin(np.pi*t/.7),.6)
t=t_(.75); guarda('carga',(seno(220+440*(t/.75)**2,.75)+.5*seno(331+660*(t/.75)**2,.75))*(t/.75)**1.5+.2*filtra(ruido(.75),2000,6000)*(t/.75)**2,.45); guarda('listo',eco(metal([1175,1760,2350,3520],.9,.3,.1),1,.4),.55)
def paso(lo,hi,d,s=.16): return filtra(ruido(s),lo,hi)*env(int(s*SR),.002,d)+.6*seno(70,s)*env(int(s*SR),.002,.03)
guarda('paso',eco(paso(200,1700,.022),.6,.25),.6); guarda('pasoT',paso(120,900,.035)+.4*filtra(ruido(.16),2000,6000)*env(int(.16*SR),.02,.03),.55); guarda('pasoA',eco(paso(300,2600,.045,.22)+.3*seno(np.linspace(300,700,int(.22*SR)),.22)*env(int(.22*SR),.03,.03),.8,.35),.55)
t=t_(.5); guarda('rueda',filtra(ruido(.5),90,900)*np.sin(np.pi*t/.5)**.8+np.pad(paso(80,600,.05),(int(.3*SR),SR))[:len(t)]*1.2,.7); t=t_(.35); guarda('salto',zum(.35,250,700,1),.5); t=t_(1.1); guarda('caida',zum(1.1,900,200,1)*(1-t/1.1)+.2*seno(500*np.exp(-t*2),1.1)*(1-t/1.1),.7)
guarda('pincho',metal([1700,2900,4300],.35,.06,.8),.55); guarda('mapa',eco(notas([(0,M(81),.4,1),(.07,M(88),.5,.7)],.6,lambda f,d:campana(f,d,.12)),.8,.35),.35)
t=t_(.35); guarda('latido',seno(62*np.exp(-t*4)+34,.35)*env(len(t),.008,.075),.98); t=t_(.5); g=np.zeros(len(t))
for k in range(4): i=int(k*.1*SR); n=int(.08*SR); q=np.arange(n)/SR; g[i:i+n]+=np.sin(2*np.pi*np.cumsum(700+R.uniform(0,500)+2500*q)/SR)*np.exp(-q/.02)
guarda('gotas',eco(g,.8,.35),.45)
# --- musica: instrumentos y mezcla en bucle ---
def organo(f,s): t=t_(s); return suave(sum(a*np.sin(2*np.pi*f*h*t+h) for h,a in ((.5,.5),(1,1),(2,.6),(3,.32),(4,.3),(6,.12),(8,.12)))*(1+.02*np.sin(2*np.pi*5.5*t)),.03,.12)
def clave(f,s): t=t_(max(s,1.2)); return sum(np.sin(2*np.pi*f*h*t)*np.exp(-t*(1.6+.9*h))/h**.75 for h in range(1,14) if f*h<9000)*np.minimum(1,t/.002)
def cuerda(f,s): 
    N=int(s*SR); y=np.zeros(N); t=np.arange(N)/SR
    for i in range(4): ph=np.cumsum(f*2**(R.randn()*6/1200)*(1+.003*np.sin(2*np.pi*5.2*t+i*1.7)))/SR+R.rand(); y+=2*(ph%1)-1
    return suave(filtra(y,60,min(6000,f*5+500)),min(.22,s*.3),min(.35,s*.3))
def grave(f,s): return suave(cuerda(f,s)+.8*seno(f,s),.4,.6)
def bombo(f=52,s=.9): t=t_(s); return seno(f*(1+1.6*np.exp(-t*26)),s)*np.exp(-t/.24)+.35*filtra(ruido(s),60,700)*np.exp(-t/.03)
def flauta(f,s): t=t_(s); v=1+.008*np.sin(2*np.pi*5*t)*np.minimum(1,t/.4); return suave(np.sin(2*np.pi*np.cumsum(f*v)/SR)+.25*np.sin(4*np.pi*np.cumsum(f*v)/SR)+.10*filtra(ruido(s),f*.8,f*2.5),.09,.18)
class Pista:
    def __init__(s,T): s.N=int(T*SR); s.x=np.zeros(s.N)
    def pon(s,t,y,a): i=int(t*SR)%s.N; idx=(i+np.arange(len(y)))%s.N; np.add.at(s.x,idx,y*a)
    def fin(s,sec=2.6,mez=.42,hi=3200):
        n=min(s.N,int(sec*SR*1.4)); ir=R.randn(n)*np.exp(-np.arange(n)/(sec*SR*.3)); ir=filtra(ir,110,hi); ir/=np.sqrt((ir**2).sum()); y=np.fft.irfft(np.fft.rfft(s.x)*np.fft.rfft(ir,s.N),s.N); return s.x*(1-mez)+y*mez
def acorde(p,t,ms,s,ins,a): [p.pon(t,ins(M(m),s),a) for m in ms]
# titulo: organo y coro lentos en re menor
p=Pista(48); prog=[(50,57,62,65),(46,53,62,65),(43,55,58,62),(45,52,61,64),(50,57,62,65),(41,53,60,65),(43,55,58,64),(45,57,61,67)]
for i,c in enumerate(prog): acorde(p,i*6,c,6.3,organo,.10); acorde(p,i*6,[c[2]+0,c[3]],6.4,lambda f,s:suave(coro(f,s),1.2,1.8),.10); p.pon(i*6,suave(seno(M(c[0]-12),6.2),.4,1),.35)
for i,m in enumerate([74,72,70,69,65,67,69,73,74,77,76,74,70,69,67,69]): p.pon(i*3+1.5,clave(M(m),2.6),.16)
guarda('m_tit',p.fin(3.4,.5),.62,1)
# mazmorra: bordon, coro lejano, campana
p=Pista(56)
for i in range(7): p.pon(i*8,suave(cuerda(M(38),9.5)+.7*cuerda(M(38)*1.004,9.5),2.5,3),.16)
for i,c in enumerate([(62,65),(61,64),(58,65),(57,62),(62,68),(60,63),(57,61)]): acorde(p,i*8+2,c,6,lambda f,s:suave(coro(f,s),2,2.6),.12)
for t,m in ((3,74),(4.5,73),(11,69),(19.5,77),(21,76),(22.5,73),(30,74),(37,68),(38.5,69),(47,65),(48.2,64),(49.4,62)): p.pon(t,campana(M(m),3,.9),.07)
for t in (0,16,32,48): p.pon(t,bombo(44,1.4),.5)
guarda('m_maz',p.fin(3.6,.5,2600),.5,1)
# cloacas: goteo y zumbido
p=Pista(44); p.x+=filtra(R.randn(p.N),40,130)*.25*(1+.4*np.sin(2*np.pi*np.arange(p.N)/p.N*5))
for i in range(4): p.pon(i*11,suave(cuerda(M(36),12.5)+cuerda(M(42),12.5)*.5,3,4),.14)
for i in range(60): f=R.uniform(700,1900); q=t_(.12); p.pon(R.uniform(0,44),np.sin(2*np.pi*np.cumsum(f+2600*q)/SR)*np.exp(-q/.02),R.uniform(.04,.2))
for t,m in ((6,48),(7,54),(17,47),(18,53),(29,48),(30,55),(31,54),(39,42)): p.pon(t,suave(organo(M(m),3.5),.6,1.6),.07)
guarda('m_clo',p.fin(2.8,.5,2400),.48,1)
# cripta: coro disonante y campana de entierro
p=Pista(52)
for i,c in enumerate([(45,52,57),(46,52,58),(44,51,56),(45,52,60),(41,48,53),(40,47,56)]): acorde(p,i*8.66,c,8.8,lambda f,s:suave(coro(f,s,((420,90,1),(800,120,.5),(2500,300,.12)),7),1.8,2.4),.13)
for i in range(6): p.pon(i*8.66,campana(M(45),6,2.4),.13)
for t,m in ((13,81),(14.4,80),(15.8,76),(30.5,77),(32,76),(33.5,72),(35,71),(46,69)): p.pon(t,suave(coro(M(m),2.6,((700,130,1),(1150,150,.6),(2900,350,.3)),3),.5,1),.07)
guarda('m_cri',p.fin(4.2,.55,3000),.5,1)
# bosque: viento y flauta en mi dorico
p=Pista(56); v=np.interp(np.arange(p.N),np.linspace(0,p.N,29),np.concatenate([R.rand(28),[0]])); v[-1]=v[0]; w=filtra(R.randn(p.N),180,620); p.x+=w*(.10+.25*v)
for i,c in enumerate([(40,47),(38,45),(43,50),(40,47),(36,43),(38,45),(40,47)]): acorde(p,i*8,c,9,lambda f,s:suave(cuerda(f,s),2,3),.09)
for t,m,d in ((2,76,1.4),(3.5,78,.7),(4.2,79,2.6),(8,78,.8),(8.8,74,.8),(9.6,71,3),(18,71,1),(19,74,1),(20,76,1.2),(21.2,73,3.2),(26,71,3),(34,79,1.4),(35.4,78,.7),(36.1,76,2),(38.2,74,.8),(39,71,3.4),(48,67,1),(49,69,1),(50,71,3.5)): p.pon(t,flauta(M(m),d),.12)
guarda('m_bos',p.fin(3.2,.45,4000),.5,1)
# castillo: clavecin y organo, 3/4, en sol menor
bp=.36; p=Pista(bp*3*32); P_=[(43,55,58,62),(43,55,58,62),(45,54,60,62),(43,55,58,62),(39,55,58,63),(41,53,57,60),(46,53,58,62),(38,54,57,60)]*4
for i,c in enumerate(P_):
    t=i*bp*3; p.pon(t,clave(M(c[0]),2),.20); p.pon(t,cuerda(M(c[0]-0),bp*3.1),.07)
    for k,j in enumerate((1,2,3,2,3,2)): p.pon(t+k*bp/2,clave(M(c[j]+(12 if i%16>=8 else 0)),.9),.085)
    if i>=16: acorde(p,t,c[1:],bp*3.05,organo,.025)
mel=[(0,74,2),(2,72,1),(3,70,2),(5,69,1),(6,66,2),(8,69,1),(9,67,3),(12,75,2),(14,74,1),(15,72,2),(17,70,1),(18,74,1),(19,72,1),(20,70,1),(21,69,3)]
for r in range(4):
    for b,m,d in mel: p.pon((r*24+b)*bp,(cuerda if r%2 else flauta)(M(m+(12 if r==3 else 0)),d*bp*1.05),.10 if r else .05)
guarda('m_cas',p.fin(2.2,.36,3800),.55,1)
# jefe: tambores, cuerda en ostinato y coro
bp=60/132; p=Pista(bp*4*16); ost=[38,38,41,38,43,38,44,43]
for c in range(16):
    t=c*bp*4; b=[0,0,-2,-2,-4,-4,-5,-5][c//2] if c<16 else 0
    for k in range(8): p.pon(t+k*bp/2,suave(cuerda(M(ost[k]+b),bp*.52),.01,.08),.17); p.pon(t+k*bp/2,suave(cuerda(M(ost[k]+b+12),bp*.45),.01,.08),.08)
    for q,a in ((0,1),(.75,.6),(1.5,.8),(2.5,.7),(3,.9),(3.5,.5)): p.pon(t+q*bp,bombo(56,.8),.75*a)
    for q in (1,3): p.pon(t+q*bp,filtra(ruido(.25),900,5000)*env(int(.25*SR),.001,.05),.16)
    ch=[(62,65,69),(60,65,69),(58,62,65),(57,61,64)][(c//2)%4]
    if c%2==0: acorde(p,t,[m+12 if c>=8 else m for m in ch],bp*7.6,lambda f,s:suave(coro(f,s),.12,.9),.11); acorde(p,t,[ch[0]-24,ch[0]-12],bp*1.2,organo,.10)
for r,off in ((4,0),(12,12)):
    for b,m,d in ((0,74,3),(3,73,1),(4,74,2),(6,77,2),(8,76,3),(11,74,1),(12,73,4)): p.pon((r*4+b)*bp,cuerda(M(m+off*0),d*bp*1.05),.15)
guarda('jefe',p.fin(1.6,.30,4200),.68,1)
# final: resuelve en mayor
p=Pista(40)
for i,c in enumerate([(50,57,62,66),(47,54,62,66),(43,55,59,62),(45,52,57,61),(50,57,62,69)]): acorde(p,i*8,c,8.6,lambda f,s:suave(coro(f,s),1.6,2.6),.10); acorde(p,i*8,c[:2],8.6,lambda f,s:suave(cuerda(f,s),1.5,2.5),.09)
for i,m in enumerate([78,76,74,69,71,74,73,69,67,71,74,76,74,69,66,62]): p.pon(i*2.5,clave(M(m),2.6),.15)
guarda('m_fin',p.fin(3.4,.5),.55,1)
pickle.dump(OUT,open(D+'/sonidos.pkl','wb')); print(len(OUT),'sonidos',round(sum(len(x[1])*2 for x in OUT)/1e6,1),'MB')
for n,x,b in OUT:
    if b or n in('parada','puerta','corte0','corteF0','critico','postura'): w=wave.open(f'/tmp/s_{n}.wav','wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes(x.tobytes()); w.close()

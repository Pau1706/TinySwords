# El plano del laberinto: 4 plantas sobre una cuadricula. Lo usa mundo.py; ejecutado solo, lo dibuja y lo comprueba.
import random,sys
from collections import deque
W,H,NL=46,33,4
DIR={'n':(0,-1),'s':(0,1),'e':(1,0),'o':(-1,0)}; OPU={'n':'s','s':'n','e':'o','o':'e'}
class Plano:
    def __init__(s):
        s.c=[[[None]*W for _ in range(H)] for _ in range(NL)]   # None=roca o dict
        s.ent=[]; s.salas=[]; s.esc=[]
    def cel(s,L,x,z): return s.c[L][z][x] if 0<=x<W and 0<=z<H and 0<=L<NL else None
    def pon(s,L,x,z,zona,reg,t='.',**k):
        d=dict(t=t,zona=zona,reg=reg); d.update(k); s.c[L][z][x]=d; return d
    def region(s,nombre,zona,L): s.salas.append(dict(n=nombre,zona=zona,L=L)); return len(s.salas)-1
    def sala(s,L,x,z,w,h,nombre,zona,vacio=None):
        r=s.region(nombre,zona,L)
        for j in range(z,z+h):
            for i in range(x,x+w):
                s.pon(L,i,j,zona,r,'o' if vacio and vacio(i,j) else '.')
        return r
    def paso(s,L,pts,zona,nombre='Pasillo',reg=None):
        r=s.region(nombre,zona,L) if reg is None else reg; x,z=pts[0]; n=0
        def p(x,z):
            if s.c[L][z][x] is None: s.pon(L,x,z,zona,r)
        p(x,z)
        for X,Z in pts[1:]:
            while (x,z)!=(X,Z):
                x+=(X>x)-(X<x) if x!=X else 0; z+=((Z>z)-(Z<z)) if x==X and z!=Z else 0; p(x,z)
        return r
    def marana(s,L,x0,z0,nx,nz,zona,nombre,semilla,lazos=.18,fuera=()):
        # laberinto de nx*nz nudos separados 2 casillas
        R=random.Random(semilla); vis=set(); con=set(); st=[(0,0)]; vis.add((0,0)); ok=lambda i,j:0<=i<nx and 0<=j<nz and (i,j) not in fuera
        while st:
            i,j=st[-1]; o=[(i+a,j+b) for a,b in DIR.values() if ok(i+a,j+b) and (i+a,j+b) not in vis]
            if not o: st.pop(); continue
            q=R.choice(o); vis.add(q); con.add(frozenset([(i,j),q])); st.append(q)
        for i in range(nx):
            for j in range(nz):
                for a,b in ((1,0),(0,1)):
                    if ok(i,j) and ok(i+a,j+b) and R.random()<lazos: con.add(frozenset([(i,j),(i+a,j+b)]))
        regs={}
        def rg(i,j):
            k=(i//3,j//3)
            if k not in regs: regs[k]=s.region(nombre,zona,L)
            return regs[k]
        for i in range(nx):
            for j in range(nz):
                if ok(i,j) and s.c[L][z0+2*j][x0+2*i] is None: s.pon(L,x0+2*i,z0+2*j,zona,rg(i,j))
        for k in con:
            (i,j),(a,b)=sorted(k); x,z=x0+i+a,z0+j+b
            if s.c[L][z][x] is None: s.pon(L,x,z,zona,rg(i,j))
        s.c_fondo=[(x0+2*i,z0+2*j) for i in range(nx) for j in range(nz) if ok(i,j) and sum((i,j) in k for k in con)==1]
        return s.c_fondo
    def escalera(s,L,x,z,d,zona,nombre='Escalera'):
        # tres casillas desde (x,z) hacia d; arriba se sale por la cuarta
        r=s.region(nombre,zona,L); dx,dz=DIR[d]
        for k in range(3):
            i,j=x+dx*k,z+dz*k
            assert s.c[L][j][i] is None and s.c[L+1][j][i] is None,('escalera pisa',L,i,j)
            s.pon(L,i,j,zona,r,'e',d=d,k=k); s.pon(L+1,i,j,zona,r,'E',d=d,k=k)
        s.esc.append((L,x,z,d)); return (x+dx*3,z+dz*3)
    def e(s,t,L,x,z,**k): d=dict(t=t,L=L,x=x,z=z); d.update(k); s.ent.append(d); return d
    def cierre(s,t,L,x,z,d,**k):   # puerta, reja, muro, zarza, abismo en una casilla de paso; d = eje de paso ('n' o 'e')
        c=s.cel(L,x,z); assert c,(t,L,x,z); c['cierre']=t; c['eje']=d; return s.e(t,L,x,z,d=d,**k)
def puebla(p,F):
    # tesoros en los fondos de saco, y enemigos y pinchos repartidos por cada laberinto
    R=random.Random(7); E=p.e
    zona=dict(m=(1,'Laberinto del oeste'),a=(0,'Cloacas'),b=(2,'Bosque muerto'),c=(0,'Cripta'),t=(2,'Pasillos del castillo'))
    gente=dict(m=['zombi']*4,a=['zombi']*5+['orco'],b=['zombi']*4+['bruja','orco'],c=['zombi']*6+['bruja'],t=['orco','orco','zombi','zombi','elfo'])
    tes=dict(m=['pocion'],a=['pocion','pocion'],b=['pocion'],c=['corazon','pocion'],t=['pocion','corazon'])
    trampas=dict(m=1,a=0,b=0,c=4,t=3)
    for k,(L,n) in zona.items():
        ocu=[(e['x'],e['z']) for e in p.ent if e['L']==L]
        reg={i for i,s in enumerate(p.salas) if s['n']==n and s['L']==L}
        celd=[(x,z) for z in range(H) for x in range(W) if p.c[L][z][x] and p.c[L][z][x]['reg'] in reg and p.c[L][z][x]['t']=='.' and 'cierre' not in p.c[L][z][x]]
        f=[q for q in F[k] if q not in ocu]; R.shuffle(f)
        for it in tes[k]:
            if f: q=f.pop(); E('cofre',L,*q,item=it); ocu.append(q)
        R.shuffle(celd)
        def lib(q,d): return all(abs(q[0]-o[0])+abs(q[1]-o[1])>=d for o in ocu)
        ent=[(6,27),(12,16),(14,16),(41,20),(26,17),(36,13),(10,23),(12,17),(23,4),(11,12)]
        for g in gente[k]:
            for dist in (5,4,3,2):
                c=[q for q in celd if lib(q,dist) and all(abs(q[0]-o[0])+abs(q[1]-o[1])>=4 for o in ent)]
                if c: q=c[0]; E(g,L,*q,**({'duerme':1} if g=='zombi' and (k=='c' or R.random()<.35) else {})); ocu.append(q); break
        n=0
        for q in celd:
            if n>=trampas[k]: break
            v=[d for d,(a,b) in DIR.items() if p.cel(L,q[0]+a,q[1]+b)]
            if lib(q,2) and sorted(v) in (['e','o'],['n','s']): E('pinchos',L,*q,fase=R.random()); ocu.append(q); n+=1
def relieves(p):
    # tres relieves en paredes de la cripta, separados y lejos de la puerta que los pide
    reg={i for i,s in enumerate(p.salas) if s['n']=='Cripta'}; c=[(x,z) for z in range(H) for x in range(W) if p.c[0][z][x] and p.c[0][z][x]['reg'] in reg and p.c[0][z][x]['t']=='.' and p.cel(0,x,z-1) is None and p.cel(0,x-1,z) and p.cel(0,x+1,z)]
    R=random.Random(12); mejor=None
    for _ in range(3000):
        t=R.sample(c,3); d=min(abs(a[0]-b[0])+abs(a[1]-b[1]) for a in t for b in t if a!=b)
        if mejor is None or d>mejor[0]: mejor=(d,t)
    for i,(x,z) in enumerate(sorted(mejor[1],key=lambda q:-q[0])): p.e('relieve',0,x,z,d='n',n=i)
def haz():
    p=Plano(); E=p.e; C=p.cierre
    # ---------- PLANTA 1: MAZMORRA ----------
    p.sala(1,3,26,3,3,'Celda','M'); p.paso(1,[(6,27),(8,27)],'M','Celda',0)
    p.sala(1,8,25,5,5,'Sala de la espada','M'); 
    r=p.paso(1,[(13,28),(14,28),(14,20),(15,20)],'M','Galería sur'); 
    p.sala(1,16,14,8,8,'Gran sala','M')
    C('puerta',1,6,27,'e'); C('puerta',1,13,28,'e'); C('puerta',1,15,20,'e')
    E('espada',1,10,27); E('altar',1,9,26); E('lore',1,4,27,txt=0)
    E('zombi',1,14,25); E('zombi',1,14,22)
    # laberinto oeste y llave
    f1=p.marana(1,3,9,5,6,'M','Laberinto del oeste',11,.16)
    p.paso(1,[(15,16),(12,16)],'M','Umbral oeste'); C('puerta',1,15,16,'e')
    p.sala(1,3,3,7,4,'Cámara de la llave','M'); p.paso(1,[(7,8),(7,7)],'M','Umbral de la llave'); C('puerta',1,7,7,'n',ac=1); E('caliz',1,19,17)
    E('cofre',1,4,4,item='llave'); E('orco',1,6,5); E('zombi',1,8,4,duerme=1)
    # norte: abismo y antecripta
    p.paso(1,[(19,13),(19,9)],'C','Puente roto'); C('abismo',1,19,11,'n')
    p.sala(1,17,4,6,5,'Antecripta','C'); E('altar',1,18,5); E('bruja',1,21,5)
    # este: puerta de hierro y cuerpo de guardia
    p.paso(1,[(24,17),(27,17)],'M','Paso de hierro'); C('hierro',1,25,17,'e')
    p.sala(1,28,14,6,6,'Cuerpo de guardia','M'); E('orco',1,30,16); E('zombi',1,32,18,duerme=1); E('zombi',1,29,18,duerme=1); E('cofre',1,32,15,item='pocion')
    # sur: zarzas y capilla
    p.paso(1,[(20,22),(20,24)],'M','Paso de las zarzas'); C('zarza',1,20,23,'n')
    p.sala(1,18,25,7,6,'Capilla','T'); E('altar',1,24,26); E('orco',1,21,28); E('orco',1,19,29)
    # secreto tras muro agrietado en la galeria
    p.paso(1,[(13,22),(12,22)],'M','Nicho'); C('muro',1,13,22,'e'); E('cofre',1,12,22,item='corazon')
    p.paso(1,[(24,15),(26,15)],'M','Repisa'); C('abismo',1,25,15,'e'); E('cofre',1,26,15,item='corazon')
    # ---------- PLANTA 0: ALCANTARILLAS ----------
    s=p.escalera  
    # baja desde el cuerpo de guardia: la escalera sube de (34,17)L0 a (31..)
    p.paso(1,[(34,16),(35,16)],'M','Umbral de las cloacas'); sal=p.escalera(0,38,16,'o','A','Bajada a las cloacas'); assert sal==(35,16)
    p.sala(0,39,14,5,5,'Colector','A'); E('altar',0,40,15); E('zombi',0,42,17)
    f2=p.marana(0,27,20,8,6,'A','Cloacas',23,.2)
    p.paso(0,[(41,19),(41,20)],'A','Umbral'); 
    p.sala(0,28,12,7,6,'Gran cisterna','A'); p.paso(0,[(31,18),(31,20)],'A','Aliviadero'); C('puerta',0,31,18,'n')
    E('zombi',0,29,14); E('zombi',0,33,15); E('bruja',0,31,13)
    p.sala(0,19,21,6,6,'Foso del verdugo','A'); p.paso(0,[(25,24),(27,24)],'A','Umbral del foso'); C('puerta',0,25,24,'e')
    E('cofre',0,20,25,item='guante'); E('orco',0,21,23,jefe=1); 
    # atajo: del foso a la galeria sur (se abre desde dentro)
    p.paso(0,[(18,23),(18,23)],'A','Desagüe'); C('tranca',0,18,23,'e',lado='e'); sal=p.escalera(0,17,23,'o','A','Atajo de las cloacas')  # sale en la galeria (14,23)
    # muro agrietado de la cisterna -> subida al bosque
    p.paso(0,[(35,14),(37,14),(37,10)],'A','Grieta'); C('muro',0,36,14,'e')
    sal=p.escalera(0,38,10,'e','A','Subida larga'); p.paso(1,[sal,(41,8)],'A','Descansillo'); E('zombi',1,41,9,duerme=1)
    sal=p.escalera(1,40,8,'o','A','Subida al bosque')         # sale en (37,8) L2
    # ---------- PLANTA 2: BOSQUE MUERTO ----------
    p.sala(2,34,6,4,5,'Claro del pozo','B'); E('altar',2,35,7); 
    f3=p.marana(2,26,13,9,9,'B','Bosque muerto',37,.3)
    p.paso(2,[(36,11),(36,13)],'B','Sendero'); E('bruja',2,36,17)
    p.sala(2,26,3,6,7,'Claro del Astado','B'); p.paso(2,[(28,10),(28,13)],'B','Sendero norte'); C('puerta_b',2,28,11,'n')
    E('elfo',2,28,5,jefe=1); E('cofre',2,28,4,item='botas')
    p.sala(2,37,24,6,6,'Cementerio','B'); E('zombi',2,39,24); E('cofre',2,42,29,item='corazon')
    for i,(x,z) in enumerate(((38,25),(41,25),(39,27),(42,27),(40,29))): E('tumba',2,x,z,n=i,item='hueso' if i==2 else None)
    # atajo bosque -> balcon de la gran sala
    v=lambda i,j: 17<=i<=22 and 15<=j<=20
    p.sala(2,16,14,8,8,'Balcón de la gran sala','M',vacio=v)
    p.paso(2,[(24,17),(26,17)],'M','Atajo del bosque'); C('tranca',2,25,17,'e',lado='e'); E('cofre',2,16,14,item='corazon')
    # ---------- CRIPTA (planta 0, norte) ----------
    sal=p.escalera(0,26,6,'o','C','Bajada a la cripta'); p.paso(1,[sal,sal],'C','Umbral de la cripta')
    p.sala(0,27,4,3,5,'Vestíbulo de huesos','C'); E('zombi',0,28,5,duerme=1); E('zombi',0,28,8,duerme=1)
    f4=p.marana(0,3,2,10,6,'C','Cripta',41,.2)
    p.paso(0,[(27,4),(23,4),(21,4)],'C','Osario'); 
    p.sala(0,8,15,7,5,'Tumba de la llama','C'); p.paso(0,[(11,14),(11,12)],'C','Umbral de la llama'); C('puerta',0,11,14,'n',ac=2)
    E('cofre',0,11,18,item='fuego'); E('elfo',0,9,17); E('orco',0,13,17); E('altar',0,13,15)
    # atajo cripta -> galeria sur / celda
    p.paso(0,[(7,17),(5,17),(5,20)],'C','Pasadizo'); sal=p.escalera(0,5,21,'s','C','Atajo de la cripta')
    # sale en (5,24) L1
    p.paso(1,[(5,24),(5,25)],'M','Tras la celda'); C('tranca',1,5,25,'n',lado='n')
    # ---------- CASTILLO (planta 2) Y TORRE (3) ----------
    sal=p.escalera(1,17,29,'o','T','Escalera real'); p.paso(2,[sal,sal],'T','Rellano')
    p.sala(2,9,26,5,5,'El suelo de los muertos','T'); E('fantasma',2,13,29); 
    f5=p.marana(2,2,9,6,8,'T','Pasillos del castillo',53,.22)
    p.paso(2,[(10,25),(10,23)],'T','Umbral del castillo'); C('puerta',2,10,25,'n')
    p.paso(2,[(15,17),(12,17)],'T','Atajo del castillo'); C('tranca',2,14,17,'e',lado='o')
    sal=p.escalera(2,4,8,'n','T','Escalera de la torre')      # sale en (4,5) L3
    p.sala(3,3,2,3,4,'Vestíbulo del trono','T'); E('altar',3,3,3); E('reina',3,5,3)
    p.paso(3,[(6,4),(7,4)],'T','Umbral del trono'); C('jefe',3,7,4,'e')
    p.sala(3,8,1,11,9,'Sala del trono','T'); E('rey',3,16,5)
    p.paso(0,[(44,15),(45,15)],'A','Escondrijo'); C('zarza',0,44,15,'e'); E('cofre',0,45,15,item='corazon')
    relieves(p)
    puebla(p,dict(m=f1,a=f2,b=f3,c=f4,t=f5))
    p.fondos=dict(m=f1,a=f2,b=f3,c=f4,t=f5)
    return p
def pasa(p,L,x,z,d,hab):      # se puede entrar en la casilla moviendose hacia d
    n=p.cel(L,x,z); k=n.get('cierre') if n else 1
    if not n: return False
    if k=='tranca' and (L,x,z) not in hab:
        en=[e for e in p.ent if e['t']=='tranca' and (e['L'],e['x'],e['z'])==(L,x,z)][0]
        return OPU[d]==en['lado']
    return not (k in PIDE and PIDE[k] not in hab)
PIDE={'puerta_b':'hueso','hierro':'llave','muro':'guante','abismo':'botas','zarza':'fuego'}
def vecinos(p,L,x,z,hab):
    c=p.cel(L,x,z); o=[]
    if c['t'] in 'eE':
        i=c['k']; dx,dz=DIR[c['d']]
        sig=(L,x+dx,z+dz) if i<2 else (L+1,x+dx,z+dz); ant=(L,x-dx,z-dz)
        if pasa(p,*sig,c['d'],hab): o.append(sig)
        if pasa(p,*ant,OPU[c['d']],hab): o.append(ant)
        return o
    for d,(dx,dz) in DIR.items():
        X,Z=x+dx,z+dz; n=p.cel(L,X,Z)
        if not n: continue
        if n['t']=='e':
            if n['k']==0 and n['d']==d: o.append((L,X,Z))
        elif n['t']=='E':
            if n['k']==2 and OPU[n['d']]==d: o.append((L-1,X,Z))
        elif n['t']=='o':
            if p.cel(L-1,X,Z): o.append((L-1,X,Z))
        elif pasa(p,L,X,Z,d,hab): o.append((L,X,Z))
    return o
def bfs(p,ini,hab):
    d={ini:0}; q=deque([ini])
    while q:
        u=q.popleft()
        for v in vecinos(p,*u,hab):
            if v not in d: d[v]=d[u]+1; q.append(v)
    return d
def comprueba(p,ver=True):
    pos=(1,4,27); hab=set(); tot=0; orden=[]; items=[e for e in p.ent if e['t']=='cofre' or (e['t']=='tumba' and e['item'])]; cog=set()
    while True:
        d=bfs(p,pos,hab)
        for e in p.ent:
            if e['t']=='tranca' and (e['L'],e['x'],e['z']) in d: hab.add((e['L'],e['x'],e['z']))
        d=bfs(p,pos,hab)
        # nadie se queda atrapado: desde todo lo alcanzable se vuelve a la gran sala
        malos=[u for u in d if (1,19,17) not in bfs(p,u,hab)] if orden or True else []
        if malos: print('  !! atrapado en',malos[:5],'con',hab)
        n=[(d[(e['L'],e['x'],e['z'])],i) for i,e in enumerate(items) if i not in cog and (e['L'],e['x'],e['z']) in d and e['item']!='pocion' and e['item']!='corazon']
        if not n: break
        k,i=min(n); e=items[i]; cog.add(i); tot+=k; pos=(e['L'],e['x'],e['z']); hab.add(e['item']); orden.append((e['item'],k))
    d=bfs(p,pos,hab); fin=[e for e in p.ent if e['t']=='rey'][0]; k=d.get((fin['L'],fin['x'],fin['z']))
    for (L,x,z,dd) in p.esc:
        dx,dz=DIR[dd]
        for k_ in range(3):
            for l in (L,L+1):
                for s_ in (1,-1):
                    if p.cel(l,x+dx*k_+dz*s_,z+dz*k_+dx*s_): print('  !! escalera tocada',l,x+dx*k_+dz*s_,z+dz*k_+dx*s_)
        if p.cel(L+1,x-dx,z-dz): print('  !! hueco arriba',L+1,x-dx,z-dz)
        if p.cel(L,x+3*dx,z+3*dz): print('  !! choca abajo',L,x+3*dx,z+3*dz)
    ncel=sum(1 for L in p.c for f in L for c in f if c and c['t'] in '.e'); ina=[(L,x,z) for L in range(NL) for z in range(H) for x in range(W) if p.c[L][z][x] and p.c[L][z][x]['t']=='.' and (L,x,z) not in d]
    if ver: print('orden',orden,'rey',k,'pasos camino perfecto',tot+(k or 0),'casillas',ncel,'alcanzadas',len(d),'inalcanzables',ina[:8])
    return orden,k,ina
if __name__=='__main__':
    p=haz(); ch={'puerta':'+','hierro':'K','muro':'R','zarza':'T','abismo':'P','tranca':'=','jefe':'J','puerta_b':'+'}
    for L in range(NL):
        print('PLANTA',L); m={(e['x'],e['z']):e for e in p.ent if e['L']==L}
        for z in range(H):
            f=''
            for x in range(W):
                c=p.c[L][z][x]; e=m.get((x,z))
                f+=' ' if not c else ch[c['cierre']] if c.get('cierre') else {'cofre':'$','zombi':'z','orco':'O','bruja':'b','elfo':'L','altar':'*','rey':'X','reina':'Q','espada':'!','lore':'?','pinchos':'x','caliz':'C','relieve':'r','tumba':'t','fantasma':'f'}[e['t']] if e else {'n':'^','s':'v','e':'>','o':'<'}[c['d']] if c['t']=='e' else ':' if c['t'] in 'Eo' else '.'
            if f.strip(): print('%2d %s'%(z,f))
    comprueba(p); print({k:len(v) for k,v in p.fondos.items()})

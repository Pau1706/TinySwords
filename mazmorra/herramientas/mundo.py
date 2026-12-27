# python3 mundo.py <assets> <datos> <salida.bin>: monta el laberinto en 3D, la luz, el mapa y empaqueta todo
import sys,struct,pickle,math,random,ctypes,os,numpy as np
from PIL import Image,ImageDraw,ImageFont,ImageFilter
import plano
from plano import DIR,OPU,W,H,NL
A,D,SAL=sys.argv[1:4]; R=random.Random(3); RN=np.random.RandomState(4)
P=plano.haz(); _,_,ina=plano.comprueba(P); assert not ina
PZ,TXP=pickle.load(open(D+'/piezas.pkl','rb')); PSX=A+'/wiiu/PSX_Dungeon/Textures/'
NH=NL*3; T=3.0; ALT=4.5
# ---------------- texturas ----------------
tex={}; ordt=[]
def mete(n,im,suave=0,rep=1): im=im.convert('RGBA'); tex[n]=(im,suave,rep); ordt.append(n); return n
def achica(p,n,esc=1.0,suave=0,tinte=None,rep=1):
    im=Image.open(p).convert('RGBA'); im=im.resize((n,n) if isinstance(n,int) else n,Image.BOX)
    if esc!=1 or tinte: a=np.array(im).astype(float); a[...,:3]*=esc*np.array(tinte or (1,1,1)); im=Image.fromarray(np.clip(a,0,255).astype('uint8'))
    return im
mete('blanco',Image.new('RGBA',(8,8),(255,255,255,255)))
for f in ['Dungeon_Map','Doors_Map','CratesAndBarrels_Map','TEX_Wall_03','TEX_Ground_04','TEX_Decor_02','TEX_Arch_02','TEX_Planks_01','TEX_Rusty_Metal_01','TEX_Metal_01','TEX_Chain_02','TEX_Skull_Wall','TEX_Pillar_01','TEX_Water_01','TEX_Stair_02']: mete(f,Image.open(PSX+f+'.png'))
S=A+'/sewer/Sewer/Textures/'
_b=Image.open(S+'bricks.jpg').convert('RGB'); _b.crop((0,0,_b.width//2,_b.height//2)).save('/tmp/_lad.png'); mete('cloaca',achica('/tmp/_lad.png',128,.8,tinte=(.9,1,.8))); mete('cemento',achica(S+'concrete_dirty.jpg',128,.75,tinte=(.85,1,.85))); mete('fango',achica(S+'soil_mud.jpg',128,.7,tinte=(.8,1,.75)))
mete('s_Metal',achica(S+'Metal.jpg',64,.8)); mete('s_Pipes',achica(S+'Pipes.png',128,.8)); mete('s_debris_02',achica(S+'debris_02.jpg',128)); mete('s_Trash_01',achica(S+'Trash_01.png',128))
V=A+'/wiiu/Vegetation/Textures/'
mete('suelo_b',achica(V+'Ground.png',128,.75,tinte=(.8,.95,.85)))
usadas=set(t for g in PZ.values() for t in g)
def alfa(im):
    a=np.array(im); a[...,3]=np.where(a[...,3]>90,255,0); return Image.fromarray(a)
for t in sorted(usadas):
    if t in tex or t=='blanco': continue
    im=achica(TXP[t],128); mete(t,alfa(im),0)
def ruido(w,h,esc,s=0): 
    r=np.random.RandomState(s); a=Image.fromarray((r.rand(max(2,h//esc),max(2,w//esc))*255).astype('uint8')).resize((w,h),Image.BICUBIC); return np.array(a)/255.
# grieta: pared + rajas
b=tex['TEX_Wall_03'][0].copy().resize((128,128),Image.NEAREST); d=ImageDraw.Draw(b); r_=random.Random(5)
for k in range(9):
    x,y=64+r_.uniform(-14,14),64+r_.uniform(-14,14); an=k*.7+r_.random(); w_=3
    for q in range(9):
        X,Y=x+math.cos(an)*9,y+math.sin(an)*9; d.line([x,y,X,Y],fill=(12,10,8,255),width=int(w_)); d.line([x+1,y+1,X+1,Y+1],fill=(120,118,96,255)); x,y=X,Y; an+=r_.uniform(-.6,.6); w_=max(1,w_-.25)
mete('grieta',b)
g=np.zeros((64,32,4)); yy,xx=np.mgrid[0:64,0:32]; n=ruido(32,64,4,1)
g[...,:3]=(np.array([.72,.76,.85])*(.75+.25*n)[...,None]); g[...,:3]+=.18*(np.abs(xx-16)<2)[...,None]; g[...,3]=1; mete('hoja',Image.fromarray((np.clip(g,0,1)*255).astype('uint8')))
n=ruido(32,32,4,2); g=np.ones((32,32,4)); g[...,:3]=np.array([.86,.66,.28])*(.6+.4*n)[...,None]; mete('oro',Image.fromarray((g*255).astype('uint8')))
mete('cuero',tex['TEX_Planks_01'][0])
# escudo del jugador
e=Image.new('RGBA',(64,64)); d=ImageDraw.Draw(e); d.rectangle([0,0,64,64],fill=(110,28,26,255)); d.rectangle([0,0,31,31],fill=(150,120,52,255)); d.rectangle([32,32,64,64],fill=(150,120,52,255)); d.rectangle([28,0,35,64],fill=(190,190,200,255)); d.rectangle([0,24,64,31],fill=(190,190,200,255))
a=np.array(e).astype(float); a[...,:3]*=(.65+.45*ruido(64,64,4,3))[...,None]; mete('escudo',Image.fromarray(np.clip(a,0,255).astype('uint8')))
# llamas: tira de 8 fotogramas 32x64
F_=Image.new('RGBA',(256,64)); 
for f in range(8):
    y,x=np.mgrid[0:64,0:32].astype(float); t=f/8*2*math.pi; u=(x-15.5)/16; v=(63-y)/64
    u=u+.16*v*np.sin(t+v*7)+.07*v*np.sin(2*t+v*13); an=.62*np.sqrt(np.clip(v+.06,0,1))*(1-v)**.8*1.9; k=np.clip(1-np.abs(u)/(an+1e-3),0,1)*(v<.96)*(v>.01)
    k=np.floor(k*5)/5; c=np.stack([np.clip(k*3,0,1),np.clip(k*1.7-.25,0,1),np.clip(k*1.6-.9,0,1),np.clip(k*2.5,0,1)],-1); F_.paste(Image.fromarray((c*255).astype('uint8')),(f*32,0))
mete('llama',F_,0,0)
y,x=np.mgrid[0:64,0:64]; r=np.hypot(x-31.5,y-31.5)/32; g=np.clip(1-r,0,1)**2; mete('halo',Image.fromarray((np.stack([np.ones_like(g)]*3+[g],-1)*255).astype('uint8')),1,0)
y,x=np.mgrid[0:64,0:64]; r=np.hypot(x-31.5,y-31.5); m=(r<26); n=ruido(64,64,8,9); c=np.stack([.80*(.75+.3*n),.86*(.75+.3*n),1.0*(.8+.2*n),np.where(m,1,0)],-1); mete('luna',Image.fromarray((np.clip(c,0,1)*255).astype('uint8')),0,0)
# mancha/arañazo, chispa y tajo
g=np.zeros((64,64,4)); y,x=np.mgrid[0:64,0:64]; u=(x-31.5)/32; v=(y-31.5)/32; k=np.clip(1-np.abs(v)*5/(1-np.minimum(1,np.abs(u))+.05),0,1)*(np.abs(u)<1); g[...,:3]=1; g[...,3]=k; mete('tajo',Image.fromarray((g*255).astype('uint8')),1,0)
rs=np.random.RandomState(6); y,x=np.mgrid[0:64,0:64]; an=np.arctan2(y-31.5,x-31.5); r=np.hypot(x-31.5,y-31.5)/32; k=np.zeros((64,64)); bor=.42+sum(.055*np.sin(an*n+rs.rand()*6) for n in (3,5,7,11)); k[r<bor]=1
for _ in range(26): a,d,q=rs.rand()*6.28,rs.uniform(.45,.93),rs.uniform(.02,.085); k[np.hypot(x-31.5-32*d*np.cos(a),y-31.5-32*d*np.sin(a))<32*q*(1.2-d*.5)]=1
mete('sangre',Image.fromarray((np.stack([.75+.25*rs.rand(64,64)]*3+[k],-1)*255).astype('uint8')),0,0)
# iconos 32x32 x 12
IC=Image.new('RGBA',(384,32)); d=ImageDraw.Draw(IC)
def ic(i,f): 
    q=Image.new('RGBA',(32,32)); f(ImageDraw.Draw(q)); 
    a=np.array(q)[...,3]>0; o=np.zeros((32,32,4),'uint8'); o[...,3]=0
    for dx,dy in ((1,0),(-1,0),(0,1),(0,-1)): s=np.roll(np.roll(a,dx,1),dy,0); o[s]=(20,14,12,255)
    b=Image.fromarray(o); b.alpha_composite(q); IC.paste(b,(i*32,0))
def corazon(d,c,h): d.ellipse([4,6,16,18],fill=c); d.ellipse([15,6,27,18],fill=c); d.polygon([(5,14),(26,14),(15,27)],fill=c); d.rectangle([8,9,11,11],fill=h)
ic(0,lambda d:corazon(d,(196,34,40,255),(255,170,160,255))); ic(1,lambda d:corazon(d,(58,40,44,255),(80,60,64,255)))
ic(2,lambda d:(d.ellipse([4,4,16,16],fill=(190,120,60,255)),d.ellipse([8,8,12,12],fill=(20,14,12,255)),d.line([14,14,26,26],fill=(190,120,60,255),width=3),d.line([22,22,26,18],fill=(190,120,60,255),width=3)))
ic(3,lambda d:(d.rectangle([9,12,23,27],fill=(150,155,170,255)),d.rectangle([9,5,12,13],fill=(170,175,190,255)),d.rectangle([14,4,17,13],fill=(170,175,190,255)),d.rectangle([19,5,22,13],fill=(170,175,190,255)),d.rectangle([4,14,9,20],fill=(130,135,150,255)),d.rectangle([9,20,23,22],fill=(200,150,60,255))))
ic(4,lambda d:(d.polygon([(8,5),(17,5),(17,17),(27,21),(27,26),(8,26)],fill=(120,74,40,255)),d.polygon([(8,10),(1,5),(3,13),(8,16)],fill=(235,235,245,255)),d.rectangle([8,24,27,27],fill=(60,38,24,255))))
ic(5,lambda d:(d.polygon([(16,2),(24,14),(22,26),(16,29),(10,26),(8,14)],fill=(240,110,30,255)),d.polygon([(16,11),(20,19),(16,27),(12,19)],fill=(255,225,110,255))))
ic(6,lambda d:(d.rectangle([13,3,18,10],fill=(180,180,190,255)),d.ellipse([6,9,25,28],fill=(200,40,60,255)),d.ellipse([9,13,14,18],fill=(255,160,160,255))))
ic(7,lambda d:(d.rectangle([14,2,17,20],fill=(210,215,230,255)),d.rectangle([9,20,22,22],fill=(210,165,70,255)),d.rectangle([14,23,17,29],fill=(110,70,40,255))))
ic(8,lambda d:d.polygon([(16,2),(26,28),(16,21),(6,28)],fill=(255,255,255,255)))
ic(9,lambda d:(d.rectangle([14,12,17,28],fill=(230,215,170,255)),d.polygon([(16,2),(20,9),(16,12),(12,9)],fill=(255,180,60,255))))
ic(10,lambda d:(d.polygon([(6,6),(16,3),(26,6),(25,18),(16,29),(7,18)],fill=(170,60,50,255)),d.rectangle([14,5,17,26],fill=(210,210,220,255)),d.rectangle([7,11,25,14],fill=(210,210,220,255))))
ic(11,lambda d:(d.ellipse([6,4,26,22],fill=(225,220,200,255)),d.rectangle([10,20,22,28],fill=(225,220,200,255)),d.ellipse([9,10,14,16],fill=(20,14,12,255)),d.ellipse([18,10,23,16],fill=(20,14,12,255))))
mete('iconos',IC,0,0)
# letras
LET=''.join(chr(c) for c in range(32,127))+'áéíóúüñÁÉÍÓÚÜÑ¿¡«»…·°'
def fuente(n,f,tam,aw):
    ft=ImageFont.truetype(f,tam); asc,des=ft.getmetrics(); x=y=1; h=asc+des+3; q=[]; im=Image.new('L',(aw,aw)); d=ImageDraw.Draw(im)
    for c in LET:
        w=int(ft.getlength(c)+.99); 
        if x+w+5>aw: x=1; y+=h+int(tam*.5)
        d.text((x+2,y),c,font=ft,fill=255); q.append((x,y,w+4,int(h*.90),ft.getlength(c))); x+=w+6+int(tam*.16)
    im=im.crop((0,0,aw,2**math.ceil(math.log2(y+h)))); a=np.array(im); o=np.full(a.shape+(4,),255,'uint8'); o[...,3]=a; mete(n,Image.fromarray(o),1,0); return q
CARDO='/usr/share/fonts/truetype/google-fonts/ofl/cardo/Cardo-Bold.ttf'
FU=[fuente('letra',CARDO,30,512),fuente('titulo',CARDO,72,1024)]
for f in ['T_Orc_Male_BaseColor_1','T_Elf_Male_BaseColor_1']: mete(f,achica(f'{D}/tex_{f}.png',128,1.15 if 'Orc' in f else .8,tinte=None if 'Orc' in f else (.8,.8,1.1)))
for f in ['T_Orc_Male_BaseColor_1','T_Elf_Male_BaseColor_1']:
    a=np.array(tex[f][0]).astype(float); gr_=a[...,:3].mean(-1,keepdims=True); a[...,:3]=(a[...,:3]*.55+gr_*.45)*(.85 if 'Orc' in f else .95); rj=(a[...,0]>a[...,1]*1.35)&('Orc' in f); a[rj,:3]*=np.array([.5,.42,.4]); tex[f]=(Image.fromarray(np.clip(a,0,255).astype('uint8')),0,1)
for f in ['T_Eye_Orc','T_Eye_Green']: mete(f,achica(f'{D}/tex_{f}.png',32))
im=achica(f'{D}/tex_T_FantasyHair_BaseColor_1.png',128); a=np.array(im); a[...,3]=255; mete('T_FantasyHair_BaseColor_1.png',Image.fromarray(a))
# ---------------- volumen de aire ----------------
cel=P.c; BX0=25
def bosque(L,x,z): return L==2 and x>BX0
def aire(x,z,h):
    if not(0<=x<W and 0<=z<H and 0<=h<NH+3): return False
    L,s=divmod(h,3)
    if x>BX0 and h>=6: return True
    if L>=NL: return False
    c=cel[L][z][x]
    if s<2: return c is not None
    if c is None: return False
    u=cel[L+1][z][x] if L+1<NL else None
    return u is not None and u['t'] in 'oE'
vox=np.zeros((NH+3,H,W),'uint8')
for h in range(NH+3):
    for z in range(H):
        for x in range(W): vox[h,z,x]=aire(x,z,h)
ab=[(e['L'],e['x'],e['z']) for e in P.ent if e['t']=='abismo']
for L,x,z in ab: vox[3*L-1,z,x]=1
# ---------------- geometria ----------------
class G:   # triangulos por (trozo, textura)
    def __init__(s): s.t={}
    def mete(s,k,tx,p,uv,n,c=None,amb=None):
        p=np.asarray(p,'f4').reshape(-1,3); s.t.setdefault((k,tx),[]).append((p,np.asarray(uv,'f4').reshape(-1,2),np.asarray(n,'f4').reshape(-1,3),np.asarray(c if c is not None else np.ones((len(p),3)),'f4').reshape(-1,3)*1.0))
g=G(); TR=6
def trozo(x,y,z): return (int(max(0,min(NL-1,(y+.2)//ALT))),int(x//(T*TR)),int(z//(T*TR)))
def cara(o,du,dv,n,tx,uv0,duv,su=2,sv=2,c=(1,1,1),c2=None):
    # cuadrilatero o+du*a+dv*b, normal n; el orden de vertices se ajusta solo
    o,du,dv,n=[np.array(q,float) for q in (o,du,dv,n)]; inv=np.dot(np.cross(du,dv),n)<0; ps=[];us=[];cs=[]
    c=np.array(c,float); c2=c if c2 is None else np.array(c2,float)
    for i in range(su):
        for j in range(sv):
            q=[(i,j),(i+1,j),(i+1,j+1),(i,j+1)]; ix=[0,1,2,0,2,3] if not inv else [0,2,1,0,3,2]
            if (i+j)&1: ix=[1,2,3,1,3,0] if not inv else [1,3,2,1,0,3]
            for k in ix:
                a,b=q[k][0]/su,q[k][1]/sv; ps.append(o+du*a+dv*b); us.append((uv0[0]+duv[0]*a,uv0[1]+duv[1]*b)); cs.append(c*(1-b)+c2*b)
    m=o+du/2+dv/2+n*.1; g.mete(trozo(*m),tx,ps,us,[n]*len(ps),cs)
def pieza(nom,x,y,z,rot=0,esc=1.0,c=(1,1,1),k=None,cambia=None,giro=None):
    a=math.radians(rot); e=np.array(esc if hasattr(esc,'__len__') else (esc,)*3,float); M=np.array([[math.cos(a),0,math.sin(a)],[0,1,0],[-math.sin(a),0,math.cos(a)]])
    if giro is not None: M=M@giro
    for tx,(p,uv,n) in PZ[nom].items():
        q=(p.reshape(-1,3)*e)@M.T+np.array([x,y,z]); nn=(n.reshape(-1,3)/e); nn/=np.linalg.norm(nn,axis=1,keepdims=True)+1e-9; g.mete(k or trozo(x,y+.3,z),(cambia or {}).get(tx,tx),q,uv,nn@M.T,np.tile(c,(len(q),1)))
def caja(x,y,z,sx,sy,sz,tx,c=(1,1,1),uvs=1.0,k=None,rot=0):
    a=math.radians(rot); M=np.array([[math.cos(a),0,math.sin(a)],[0,1,0],[-math.sin(a),0,math.cos(a)]]); ps=[];us=[];ns=[]
    for ax in range(3):
        for s in (-1,1):
            u,v=(ax+1)%3,(ax+2)%3; S_=(sx,sy,sz); n=np.zeros(3); n[ax]=s; q=[]
            for i,j in ((-1,-1),(1,-1),(1,1),(-1,1)): w=np.zeros(3); w[ax]=s*S_[ax]/2; w[u]=i*S_[u]/2; w[v]=j*S_[v]/2; q.append((w,((i+1)/2*S_[u]*uvs,(j+1)/2*S_[v]*uvs)))
            if s<0: q.reverse()
            for t in (0,1,2,0,2,3): ps.append(M@q[t][0]+np.array([x,y+sy/2,z])); us.append(q[t][1]); ns.append(M@n)
    g.mete(k or trozo(x,y+.3,z),tx,ps,us,ns,np.tile(c,(len(ps),1)))
PARED=dict(M='TEX_Wall_03',C='TEX_Wall_03',T='TEX_Wall_03',A='cloaca',B='TEX_Wall_03'); SUELO=dict(M='TEX_Ground_04',C='TEX_Ground_04',T='TEX_Ground_04',A='cemento',B='suelo_b')
TIN=dict(M=(1,1,1),C=(.88,.95,1.05),T=(1.1,.98,.9),A=(1,1,1),B=(.9,1,1))
circ=[]   # estorbos redondos: L,x,z,r
def centro(L,x,z): return (x*T+T/2,L*ALT,z*T+T/2)
def zona_de(x,z,h):
    L=min(NL-1,h//3)
    for l in (L,L+1,L-1):
        if 0<=l<NL and cel[l][z][x]: return cel[l][z][x]['zona']
    return 'B' if x>BX0 else 'M'
esc_dir={}
for L in range(NL):
    for z in range(H):
        for x in range(W):
            c=cel[L][z][x]; x0,z0,y0=x*T,z*T,L*ALT
            fuera=bosque(L,x,z)
            if fuera and not(c and c['t']=='E'):   # terreno del bosque, tambien bajo los arboles
                cara((x0,y0,z0),(T,0,0),(0,0,T),(0,1,0),'suelo_b',(x/2,z/2),(.5,.5))
            if c is None: continue
            zz=c['zona']; ti=TIN[zz]
            if c['t']=='.' and not fuera:
                if c.get('cierre')=='abismo': cara((x0,y0-1.5,z0),(T,0,0),(0,0,T),(0,1,0),'blanco',(0,0),(1,1),1,1,(0,0,0))
                else: cara((x0,y0,z0),(T,0,0),(0,0,T),(0,1,0),SUELO[zz],((x%2)*.5,(z%2)*.5) if zz=='A' else (0,0),(.5,.5) if zz=='A' else (1,1),c=ti)
            if c['t']=='e':
                dx,dz=DIR[c['d']]; n=5; a0=np.array([x0+T/2-dx*T/2,y0+c['k']*1.5,z0+T/2-dz*T/2]); lat=np.array([abs(dz),0,abs(dx)],float)
                for i in range(n):
                    p=a0+np.array([dx,0,dz])*T/n*i-lat*T/2; y=1.5/n
                    cara(p+[0,y*i,0],lat*T,(0,y,0),(-dx,0,-dz),PARED[zz],(0,i*.2),(2,.2),2,1,(.8,.8,.8))
                    cara(p+[0,y*(i+1),0],lat*T,(dx*T/n,0,dz*T/n),(0,1,0),SUELO[zz],(0,i/n),(1,1/n),2,1)
            # techo
            top=3*L+1; 
            if not aire(x,z,3*L+2) and not (fuera or (c['t']=='E' and x>BX0)):
                cara((x0,y0+3,z0),(T,0,0),(0,0,T),(0,-1,0),PARED[zz],(0,0),(2,2) if zz!='A' else (1,1),c=[.72*q for q in ti])
for h in range(NH+1):   # paredes: cada voxel de aire contra roca
    for z in range(H):
        for x in range(W):
            if not vox[h,z,x]: continue
            L=h//3; s=h%3; zz=zona_de(x,z,h); y=h*1.5; ab_=(L+1,x,z) in ab and s==2
            for d,(dx,dz) in DIR.items():
                X,Z=x+dx,z+dz
                if 0<=X<W and 0<=Z<H and vox[h,Z,X]: continue
                if x>BX0 and h>=6 and (X>BX0 or h>10): continue
                if x>BX0 and h>=6: zz='T'
                o=np.array([x*T+T/2+dx*T/2,y,z*T+T/2+dz*T/2]); lat=np.array([abs(dz),0,abs(dx)],float); o=o-lat*T/2
                tx=PARED[zz]; ti=TIN[zz]; uv=(0,2-s-1) ; duv=(2,-1) ; uv0=(0,2-s)
                if zz=='A': uv0,duv=(0,1-s*.5),(1,-.5)
                if ab_: cara(o,lat*T,(0,1.5,0),(-dx,0,-dz),tx,uv0,duv,2,2,(0,0,0),(.7,.7,.7)); continue
                if s==2 and zz in 'TM' and not(x>BX0): cara(o,lat*T,(0,1.5,0),(-dx,0,-dz),'TEX_Decor_02',(0,1),(2,-1),2,1,ti); continue
                if s==0 and zz=='A': tx='cemento'
                if zz=='T' and s==0 and x<=BX0: tx='TEX_Arch_02' if 0 else tx
                cara(o,lat*T,(0,1.5,0),(-dx,0,-dz),tx,uv0,duv,2,1,ti)
# ---------------- adornos ----------------
luces=[]; llamas=[]; 
COLZ=dict(M=(1.75,1.02,.50),C=(.55,1.32,1.2),A=(1.2,1.38,.62),B=(.6,.95,1.6),T=(1.8,.88,.40))
def luz(x,y,z,r,col,f=1): luces.append((x,y,z,r,col[0]*f,col[1]*f,col[2]*f))
def llama(x,y,z,t,tipo=0): llamas.append((x,y,z,t,tipo))
ZT=dict(M=0,C=1,A=2,B=3,T=0)
libre=lambda L,x,z: (lambda c:c is not None and c['t']=='.')(P.cel(L,x,z))
ocup={(e['L'],e['x'],e['z']):e for e in P.ent}
def antorcha(L,x,z,d,zz):
    cx,y,cz=centro(L,x,z); dx,dz=DIR[d]; px,pz=cx+dx*1.36,cz+dz*1.36
    caja(px,y+1.45,pz,.09,.5,.09,'cuero',(.9,.7,.5)); caja(px,y+1.86,pz,.2,.1,.2,'TEX_Rusty_Metal_01',(1.2,1.1,1)); caja(px+dx*.06,y+1.6,pz+dz*.06,.12 if dx else .3,.08,.12 if dz else .3,'TEX_Rusty_Metal_01')
    llama(px,y+1.9,pz,.62,ZT[zz]); luz(cx+dx*1.05,y+2.15,cz+dz*1.05,8.2,COLZ[zz],1.05)
puestas=[]
def lejos(L,x,z,d): return all(l!=L or abs(x-a)+abs(z-b)>=d for l,a,b in puestas)
celdas=[(L,x,z) for L in range(NL) for z in range(H) for x in range(W) if libre(L,x,z)]
salas={}
for L,x,z in celdas: salas.setdefault(cel[L][z][x]['reg'],[]).append((x,z))
for r,cs in salas.items():
    L=P.salas[r]['L']; zz=P.salas[r]['zona']; xs=[c[0] for c in cs]; zs=[c[1] for c in cs]; w,h=max(xs)-min(xs)+1,max(zs)-min(zs)+1; n=P.salas[r]['n']
    if len(cs)==w*h and w>=4 and h>=4 and zz!='B' and n!='Balcón de la gran sala':
        cx,cz=(min(xs)+max(xs)+1)/2*T,(min(zs)+max(zs)+1)/2*T; alto=6 if n=='Gran sala' else 3
        if zz in 'MT':
            k=(L,)+trozo(cx,L*ALT+.5,cz)[1:]; y=L*ALT+2.05 if alto==3 else L*ALT+4.9; ec=.42 if alto==3 else .75
            for ox in ([0] if w<9 else [-6,6]):
                pieza('Chandelier',cx+ox,y,cz,0,ec,(1.1,1,.9),k)
                for a_ in range(6): q=a_*math.pi/3+math.pi/6; llama(cx+ox+1.28*ec*math.cos(q),y+.80*ec,cz+1.28*ec*math.sin(q),.32*ec,0)
                luz(cx+ox,y+.1,cz,15 if alto>3 else 11,COLZ[zz],1.05)
            puestas.append((L,int(cx//T),int(cz//T)))
        # pilares
        if w>=6 and h>=5 or w>=7:
            for i in (min(xs)+1,max(xs)-1):
                for j in (min(zs)+1,max(zs)-1):
                    if (L,i,j) in ocup or any(P.cel(L,i+a,j+b) and P.cel(L,i+a,j+b).get('cierre') for a in (-2,-1,0,1,2) for b in (-2,-1,0,1,2)) and zz!='T': continue
                    X,y,Z=centro(L,i,j); roto=R.random()<.25 and n not in('Sala del trono','Gran sala')
                    if roto: pieza('Pillar_Collapsed_01',X,y,Z); pieza('Pillar_Collapsed_02',X+.9,y,Z+.7,R.uniform(0,360))
                    elif n=='Gran sala': pieza('Pillar',X,y,Z,0,(1.5,7.5/4.53,1.5),k=(1,)+trozo(X,y+.5,Z)[1:]); circ.append((2,X,Z,.6))
                    else: pieza('Pillar',X,y,Z,0,(1.2,3/4.53,1.2))
                    circ.append((L,X,Z,.55))
R.shuffle(celdas)
for L,x,z in celdas:
    c=cel[L][z][x]; zz=c['zona']; e=ocup.get((L,x,z))
    if zz=='B' or c.get('cierre'): continue
    if not lejos(L,x,z,dict(M=6,C=6,A=6,T=5)[zz]): continue
    ds=[d for d,(a,b) in DIR.items() if P.cel(L,x+a,z+b) is None]
    if not ds or (e and e['t'] in('cofre',)): continue
    antorcha(L,x,z,R.choice(ds),zz); puestas.append((L,x,z))
for (L,x,z,d) in P.esc:   # luz en las escaleras
    dx,dz=DIR[d]; X,y,Z=centro(L,x+dx,z+dz); c=cel[L][z][x]; s_=np.array([abs(dz),abs(dx)]); px,pz=X+s_[0]*1.36,Z+s_[1]*1.36
    if not(L==1 and x>BX0): llama(px,y+3.7,pz,.6,ZT[c['zona']]); caja(px,y+3.3,pz,.09,.45,.09,'cuero'); luz(X+s_[0],y+4,Z+s_[1],9,COLZ[c['zona']])
# decoracion de paredes y suelos
def pared_libre(L,x,z): return [d for d,(a,b) in DIR.items() if P.cel(L,x+a,z+b) is None]
ANG={'n':0,'s':180,'e':-90,'o':90}
for L,x,z in celdas:
    c=cel[L][z][x]; zz=c['zona']; e=ocup.get((L,x,z)); X,y,Z=centro(L,x,z); ds=pared_libre(L,x,z)
    if e and e['t']=='relieve': continue
    if c.get('cierre') or zz=='B': continue
    ti=TIN[zz]
    for d in ds:
        if (L,x,z) in [(l,a,b) for l,a,b in puestas]: continue
        dx,dz=DIR[d]; q=R.random(); px,pz=X+dx*1.5,Z+dz*1.5; an=ANG[d]
        if zz=='C' and q<.30: pieza('Skull_Wall',px+dx*.26,y,pz+dz*.26,an,1,ti)
        elif zz in 'MT' and q<.14: pieza('Wall_02',px+dx*.32,y,pz+dz*.32,an,1,ti)
        elif zz in 'MT' and q<.24: pieza('Windowed_Wall_02',px+dx*.42,y,pz+dz*.42,an,1,ti)
        elif zz in 'MC' and q<.30: pieza('Wall_Decor_01',px-dx*.1,y+1.1,pz-dz*.1,an,1)
        elif zz=='M' and q<.36: pieza('Wall_Border_01',px+dx*.28,y,pz+dz*.28,an,1,ti)
        elif zz=='T' and q<.42: pieza('Wall_Border_02',px+dx*.28,y+1.5,pz+dz*.28,an,1,ti)
        elif zz=='A' and q<.22:
            for t in (-1,0,1): pieza('tubo3',X+dx*1.28+(t*1.0 if dz else 0),y+2.35,Z+dz*1.28+(t*1.0 if dx else 0),90 if dz else 0,(2.0,2.0,1.45))
    if len(ds)>=2 and not e and (L,x,z) not in puestas:
        q=R.random(); esq=[(a,b) for a in (-1,1) for b in (-1,1) if ('e' if a>0 else 'o') in ds and ('s' if b>0 else 'n') in ds]
        if esq:
            a,b=R.choice(esq); ex,ez=X+a*1.0,Z+b*1.0
            if q<.16: pieza('Debris',ex-.2*a,y,ez-.2*b,R.uniform(0,360),.8,ti)
            elif q<.30 and zz!='A': pieza('Candle_02',ex+.15*a,y,ez+.15*b,R.uniform(0,360),1); llama(ex+.15*a,y+.52,ez+.15*b,.2,ZT[zz]); 
            elif q<.4 and zz=='A': pieza('cascote0',ex-.3*a,y,ez-.3*b,R.uniform(0,360),.8)
    v=sorted(k for k,(a,b) in DIR.items() if P.cel(L,x+a,z+b))
    if len(ds)==2 and v in (['e','o'],['n','s']) and zz in 'MTC' and (x+z)%3==0 and not e: pieza('Arch',X,y+1.21,Z,0 if v[0]=='n' else 90,(1,1,1.2),ti)
    if zz in 'MC' and R.random()<.05 and not e: 
        for t in range(R.randint(1,2)): pieza('Chain',X+.8,y+1.5-t*1.5+.0,Z-.6,0,1)
# agua en las cloacas (canal)
# marcos de puerta
for e in P.ent:
    if e['t'] in('puerta','hierro','tranca','jefe','puerta_b'):
        X,y,Z=centro(e['L'],e['x'],e['z']); zz=cel[e['L']][e['z']][e['x']]['zona']
        pieza('Door_Frame_02' if e['t'] in('hierro','jefe','puerta_b') else 'Door_Frame_01',X,y,Z,0 if e['d']=='n' else 90,1,TIN[zz])
# trono
X,y,Z=centro(3,17,5); 
for i,(s_,h_) in enumerate(((7,.18),(5.6,.36))): caja(X,y,Z,s_*.6,h_,s_,'TEX_Ground_04',TIN['T'],.5)
caja(X+.6,y+.36,Z,1.0,.6,1.3,'TEX_Decor_02',(1.2,1,.7),1); caja(X+1.05,y+.36,Z,.22,2.4,1.5,'TEX_Decor_02',(1.2,1,.7),1); circ.append((3,X+.7,Z,1.1))
for s_ in (-1,1): caja(X+.55,y+.96,Z+s_*.72,.9,.22,.16,'oro'); pieza('Candle_03',X-.2,y+.36,Z+s_*2.2,0,2); llama(X-.2,y+1.0,Z+s_*2.2,.35)
for i in range(8,18): 
    X_,y_,Z_=centro(3,i,5); cara((i*T,y_+.012,Z_-1.0),(T,0,0),(0,0,2.0),(0,1,0),'TEX_Wall_03' if 0 else 'blanco',(0,0),(1,1),2,2,(.42,.07,.07))
# gran sala: circulo central
X,y,Z=20*T,ALT,18*T; pieza('Hexagon',X,y,Z,0,(.62,.32,.62),TIN['M']); 
# ---- bosque ----
zb=random.Random(9)
arb=['arbol2','arbol3','arbol4','arbol5','arbol6','arbolB','arbol2','arbolB']; EA={'arbol2':2.0,'arbol3':1.35,'arbol4':1.5,'arbol5':1.5,'arbol6':1.25,'arbolB':1.3}
TB=(.62,.74,.86)
for z in range(H):
    for x in range(BX0+1,W):
        c=cel[2][z][x]; X,y,Z=centro(2,x,z)
        if c is None:
            v=[d for d,(a,b) in DIR.items() if P.cel(2,x+a,z+b)]; v2=any(P.cel(2,x+a,z+b) for a in (-1,0,1) for b in (-1,0,1))
            if v2:
                q=zb.random()
                if q<.42: t=zb.choice(arb); pieza(t,X+zb.uniform(-.4,.4),y-.05,Z+zb.uniform(-.4,.4),zb.uniform(0,360),EA[t]*zb.uniform(.9,1.15),TB)
                n=zb.choice(['roca0','roca2','roca3','roca5','roca6','roca0']) if q>=.25 else zb.choice(['roca4','roca1','tronco1','tocon'])
                pieza(n,X+zb.uniform(-.15,.15),y-.12,Z+zb.uniform(-.15,.15),zb.uniform(0,360),zb.uniform(.85,1.05)*(1.1 if n in('roca0','roca3') else 1),TB)
                for d in v:
                    a,b=DIR[d]
                    if zb.random()<.6: pieza(zb.choice(['hierba0','hierba1','hierba2','zarza0']),X+a*1.2+b*zb.uniform(-1,1),y-.03,Z+b*1.2+a*zb.uniform(-1,1),zb.uniform(0,360),zb.uniform(.8,1.1),TB)
                    if zb.random()<.5: pieza(zb.choice(['roca1','roca4']),X+a*1.25+b*zb.uniform(-1.2,1.2),y-.1,Z+b*1.25+a*zb.uniform(-1.2,1.2),zb.uniform(0,360),zb.uniform(.6,1),TB)
            elif zb.random()<.35: t=zb.choice(['arbol4','arbol6','arbol3']); pieza(t,X,y-.05,Z,zb.uniform(0,360),EA[t],TB)
        elif c['t']=='.' and zb.random()<.35 and not c.get('cierre'): pieza(zb.choice(['hierba1','hierba0','roca4']),X+zb.choice((-1,1))*zb.uniform(.8,1.3),y-.05,Z+zb.choice((-1,1))*zb.uniform(.8,1.3),zb.uniform(0,360),zb.uniform(.4,.7),TB)
for L,x,z in celdas:
    if cel[L][z][x]['zona']=='B' and lejos(L,x,z,7) and not cel[L][z][x].get('cierre'):
        X,y,Z=centro(L,x,z); v=pared_libre(L,x,z); a,b=DIR[v[0]] if v else (0,0); fx,fz=X+a*.9,Z+b*.9
        llama(fx,y+1.3,fz,.3,3); luz(fx,y+1.4,fz,8,COLZ['B'],.9); puestas.append((L,x,z))
# cementerio: lapidas
for x,z in ((38,25),(41,25),(39,27),(42,27),(40,29)):
    X,y,Z=centro(2,x,z); k=zb.uniform(-8,8); caja(X,y-.1,Z-.9,.85,1.15,.18,'TEX_Decor_02',(.9,1,1.1),1,rot=k); caja(X,y,Z+.15,1.0,.16,1.8,'TEX_Ground_04',(.8,.9,1),.6); circ.append((2,X,Z-.8,.4))
# pozo del claro
X,y,Z=centro(2,36,8)
# altares
for e in P.ent:
    if e['t']=='altar':
        X,y,Z=centro(e['L'],e['x'],e['z']); k=ZT[cel[e['L']][e['z']][e['x']]['zona']]
        caja(X,y,Z,1.1,.16,1.1,'TEX_Ground_04',(1,1,1),.6); caja(X,y+.16,Z,.62,.62,.62,'TEX_Decor_02',(1.1,1.05,.95),1.6); caja(X,y+.78,Z,.86,.1,.86,'TEX_Ground_04',(1.1,1.1,1),.8)
        for a_ in range(4): q=a_*math.pi/2+.4; pieza('Candle_01',X+.27*math.cos(q),y+.88,Z+.27*math.sin(q),a_*40,.55); llama(X+.27*math.cos(q),y+1.1,Z+.27*math.sin(q),.16,1)
        luz(X,y+1.9,Z,7,(.5,.75,1.1),.8); circ.append((e['L'],X,Z,.6))
for e in P.ent:
    if e['t']=='relieve':
        X,y,Z=centro(e['L'],e['x'],e['z']); puestas.append((e['L'],e['x'],e['z'])); caja(X,y+.35,Z-1.46,1.9,2.25,.16,'TEX_Decor_02',(1.15,1.2,1.2),.8); caja(X,y+.45,Z-1.40,1.65,2.05,.10,'TEX_Wall_03',(.62,.68,.70),.7)
        for s_ in (-1,1): pieza('Candle_01',X+s_*1.15,y,Z-1.2,0,.8); llama(X+s_*1.15,y+.33,Z-1.2,.26,1)
        luz(X,y+1.5,Z-.5,6.5,COLZ['C'],.75)
    if e['t']=='caliz':
        X,y,Z=centro(e['L'],e['x'],e['z']); caja(X,y,Z,.95,.2,.95,'TEX_Ground_04',(1,1,1),.6); caja(X,y+.2,Z,.5,.7,.5,'TEX_Decor_02',(1.2,1,.95),1.5); circ.append((1,X,Z,.5)); luz(X,y+1.9,Z,6,(1.4,.35,.25),.9)
    if e['t']=='puerta' and e.get('ac')==1:
        X,y,Z=centro(e['L'],e['x'],e['z']); caja(X+.98,y,Z+.75,.34,.95,.34,'TEX_Decor_02',(1.2,1,.95),1.5); caja(X+.98,y+.95,Z+.75,.5,.12,.5,'TEX_Ground_04',(1.3,1,.95),.8); caja(X+.98,y+1.071,Z+.75,.36,.005,.36,'blanco',(.30,.02,.02)); luz(X+.5,y+1.8,Z+1.2,5,(1.4,.35,.25),.8)
for z in range(26,31):
    for x in range(9,14):
        X,y,Z=centro(2,x,z)
        for a_,b_,w_,h_ in ((X,Z-1.47,3,.07),(X,Z+1.47,3,.07),(X-1.47,Z,.07,3),(X+1.47,Z,.07,3)): cara((a_-w_/2,y+.006,b_-h_/2),(w_,0,0),(0,0,h_),(0,1,0),'blanco',(0,0),(1,1),1,1,(.10,.08,.08))
# espada en su pedestal
X,y,Z=centro(1,10,27); caja(X,y,Z,1.0,.3,1.0,'TEX_Ground_04',(1,1,1),.6); caja(X,y+.3,Z,.6,.25,.6,'TEX_Wall_03',(1.1,1.1,1),.7); circ.append((1,X,Z,.55)); luz(X,y+2.4,Z,6,(1.1,1,.8),.8)
# ---------------- mallas sueltas ----------------
MALL={}
def suelta(nom,f):
    global g
    v=g; g=G(); f(); o={}
    for (k,tx),l in g.t.items():
        for q in l: o.setdefault(tx,[]).append(q)
    g=v; r={}
    for tx,l in o.items():
        p,u,n,c=[np.concatenate([q[i] for q in l]) for i in range(4)]
        s=.70+.22*n[:,1]+.14*n[:,2]+.10*n[:,0]; r[tx]=(p,u,np.clip(c*s[:,None],0,1))
    MALL[nom]=r
K0=(0,0,0)
suelta('puerta',lambda:pieza('Door_02',0,0,0,k=K0)); suelta('hierro',lambda:pieza('Door_01',0,0,0,k=K0,c=(1.3,1.3,1.4))); suelta('tranca',lambda:pieza('Door_03',0,0,0,k=K0,esc=(1,1,1.4)))
suelta('jefe',lambda:(pieza('Door_01',0,0,0,k=K0,c=(1.5,.8,.7)),caja(0,1.2,.17,.5,.5,.06,'oro',k=K0)))
suelta('cofre',lambda:pieza('Chest_Caja',0,0,0,k=K0)); suelta('tapa',lambda:pieza('Chest_Tapa',0,0,0,k=K0)); suelta('barril',lambda:pieza('Barrel',0,0,0,esc=.8,k=K0)); suelta('cajon',lambda:pieza('Box',0,0,0,esc=.8,k=K0))
suelta('pinchos',lambda:[pieza('Spikes',0,0,0,rot=r,esc=(1,.85,.55),k=K0,c=(1.5,1.3,1.2)) for r in (0,)])
def muro():
    for s in (-1,1): cara((-1.5,0,s*.5),(3,0,0),(0,3,0),(0,0,s),'grieta',(0,1),(1,-1),1,1)
suelta('muro',muro)
def zarza():
    q=random.Random(2)
    for i in range(7): pieza('zarza1',q.uniform(-.6,.6),q.uniform(-.1,1.3),q.uniform(-.5,.5),q.uniform(0,360),q.uniform(.9,1.2),(.95,.45,.40),K0)
suelta('zarza',zarza)
suelta('cascote',lambda:pieza('Debris',0,0,0,k=K0)); suelta('trozo',lambda:caja(0,-.12,0,.3,.24,.26,'TEX_Wall_03',k=K0)); suelta('astilla',lambda:caja(0,-.2,0,.09,.4,.06,'TEX_Planks_01',k=K0))
def hoja(col=(1,1,1),L_=.98,w=.036,e=.011):
    def f():
        caja(0,-.13,0,.034,.23,.034,'cuero',(.7,.5,.4),4,K0); caja(0,-.18,0,.06,.055,.06,'oro',k=K0); caja(0,.09,0,.27,.035,.05,'oro',k=K0); caja(0,.075,0,.07,.065,.06,'oro',k=K0)
        ys=[.12,.55,.86,L_]; ws=[w,w*.93,w*.8,0.0]
        for i in range(3):
            a,b,wa,wb=ys[i],ys[i+1],ws[i],ws[i+1]; eb=e if i<2 else .001
            for s in (1,-1):
                for l in (1,-1):
                    q=[(0,a,s*e),(l*wa,a,0),(l*wb,b,0),(0,b,s*eb)]; uv=[(.5,a),(.5+l*.45,a),(.5+l*.45,b),(.5,b)]
                    if s*l<0: q.reverse(); uv.reverse()
                    n=np.array([l*.5,0,s*.85]); 
                    ix=(0,1,2,0,2,3); g.mete(K0,'hoja',[q[t] for t in ix],[uv[t] for t in ix],[n]*6,np.tile(np.array(col)*(1.25 if l>0 else .85),(6,1)))
    return f
suelta('espada',hoja())
def guante():   # mano enguantada y antebrazo, agarrando el pomo en el origen; el brazo sale hacia -Z local (atras)
    c1=(.8,.82,.9); caja(0,-.075,.0,.085,.10,.095,'TEX_Metal_01',(1.6,1.6,1.7),3,K0); caja(.045,-.07,.03,.03,.085,.05,'TEX_Metal_01',(1.4,1.4,1.5),3,K0)
    caja(0,-.085,.10,.095,.11,.13,'TEX_Metal_01',(1.35,1.35,1.45),3,K0); caja(0,-.075,.17,.12,.13,.03,'oro',k=K0); caja(0,-.08,.38,.10,.115,.40,'cuero',(.75,.5,.4),2,K0)
suelta('mano',guante)
def escudo():
    # escudo de cometa curvado; cara hacia -Z (delante), plano XY, centro en el origen
    N=6; M_=7; pts={}
    for j in range(M_+1):
        v=j/M_; an=.30*(1 if v<.45 else math.sqrt(max(0,1-((v-.45)/.55)**2))) 
        for i in range(N+1): u=i/N*2-1; x=u*an; pts[i,j]=(x,.36-v*.86+(.045*(1-u*u) if j==0 else 0),.10*u*u+.03*(v-.4)**2-.06)
    for j in range(M_):
        for i in range(N):
            q=[pts[i,j],pts[i,j+1],pts[i+1,j+1],pts[i+1,j]]; uv=[(i/N,j/M_),(i/N,(j+1)/M_),((i+1)/N,(j+1)/M_),((i+1)/N,j/M_)]; n=np.array([(i-N/2)/N*.9,.25,-1]); n/=np.linalg.norm(n)
            for s,tx,cc in ((1,'escudo',(1.25,1.25,1.25)),(-1,'TEX_Planks_01',(.8,.65,.5))):
                ix=(0,2,1,0,3,2) if s>0 else (0,1,2,0,2,3); f=1.0+.35*(-n[0]) if s>0 else .8
                g.mete(K0,tx,[np.array(q[t])+[0,0,(0 if s>0 else .012)] for t in ix],[uv[t] for t in ix],[np.array([0,.6,.6])]*6,np.tile(np.array(cc)*f,(6,1)))
    for j in range(M_):   # canto
        for i in (0,N):
            a,b=np.array(pts[i,j]),np.array(pts[i,j+1]); k=np.array([.022 if i else -.022,0,.0]); 
            for z_ in (-.012,.02):
                q=[a+[0,0,z_],b+[0,0,z_],b+k+[0,0,z_],a+k+[0,0,z_]]; 
                for ix in ((0,1,2,0,2,3),(0,2,1,0,3,2)): g.mete(K0,'TEX_Metal_01',[q[t] for t in ix],[(0,0),(0,1),(1,1),(0,0),(1,1),(1,0)],[np.array([0,.7,.7])]*6,np.tile((1.7,1.7,1.8),(6,1)))
    caja(0,-.09,-.10,.10,.10,.07,'oro',k=K0); caja(.0,-.06,.09,.07,.07,.12,'TEX_Metal_01',(1.4,1.4,1.5),3,K0); caja(0,-.075,.30,.10,.11,.34,'cuero',(.75,.5,.4),2,K0)
suelta('escudo',escudo)
def torno(perf,N,tx,cc):
    for (r0,y0),(r1,y1) in zip(perf,perf[1:]):
        for i in range(N):
            a,b=2*math.pi*i/N,2*math.pi*(i+1)/N; q=[(r0*math.cos(a),y0,r0*math.sin(a)),(r0*math.cos(b),y0,r0*math.sin(b)),(r1*math.cos(b),y1,r1*math.sin(b)),(r1*math.cos(a),y1,r1*math.sin(a))]; m=(a+b)/2; n=np.array([math.cos(m),.3,math.sin(m)]); f=.7+.5*max(0,math.cos(m-1))
            for ix in ((0,2,1,0,3,2),(0,1,2,0,2,3)): g.mete(K0,tx,[q[t] for t in ix],[(i/N*2,q[t][1]*4) for t in ix],[n]*6,np.tile(np.array(cc)*f,(6,1)))
suelta('caliz',lambda:torno([(.075,-.13),(.075,-.115),(.016,-.09),(.016,.0),(.03,.01),(.075,.05),(.088,.11),(.090,.16)],12,'oro',(1.15,1.1,1.0)))
def caballero():   # figura de piedra para los relieves y la puerta del juramento
    c=(1.25,1.32,1.35); t='TEX_Ground_04'; k=.8
    caja(0,.62,0,.40,.40,.18,t,c,k,K0); caja(0,1.0,0,.52,.26,.2,t,c,k,K0); caja(0,1.26,0,.10,.05,.1,t,c,k,K0); caja(0,1.30,.02,.25,.30,.22,t,(1.45,1.5,1.5),k,K0); caja(0,1.60,.02,.06,.09,.2,t,c,k,K0)
    caja(0,1.43,.13,.19,.035,.02,'blanco',(0,0,0),1,K0); caja(0,1.33,.13,.03,.10,.02,'blanco',(0,0,0),1,K0); caja(0,.58,.02,.46,.06,.2,'oro',(.9,.9,.8),1,K0)
    for s_ in (-1,1): caja(s_*.12,0,0,.17,.58,.17,t,c,k,K0); caja(s_*.12,0,.05,.18,.08,.26,t,c,k,K0); caja(s_*.32,1.06,.02,.2,.2,.24,t,(1.4,1.45,1.45),k,K0); caja(s_*.33,.80,.04,.12,.28,.13,t,c,k,K0)
suelta('caballero',caballero)
suelta('cubo',lambda:caja(0,-.5,0,1,1,1,'blanco',k=K0))
# barriles y cajones que se rompen, en las salas
rb=random.Random(21); barr=[]
for r,cs in salas.items():
    s=P.salas[r]; xs=[c[0] for c in cs]; zs=[c[1] for c in cs]
    if s['zona']=='B' or len(cs)<16 or s['n'] in('Sala del trono','Balcón de la gran sala') or len(cs)!=(max(xs)-min(xs)+1)*(max(zs)-min(zs)+1): continue
    for a,b in ((min(xs),min(zs)),(max(xs),max(zs)),(min(xs),max(zs)),(max(xs),min(zs))):
        if (s['L'],a,b) in ocup or (s['L'],a,b) in puestas or rb.random()<.3 or len(pared_libre(s['L'],a,b))<2: continue
        sx=-1 if a==min(xs) else 1; sz=-1 if b==min(zs) else 1; X,y,Z=centro(s['L'],a,b)
        for ox,oz in ((.85,.85),(-.25,.95),(.9,-.2))[:rb.randint(1,3)]: barr.append((rb.random()<.55,s['L'],X+sx*ox,Z+sz*oz,rb.uniform(0,360)))
# ---------------- luz ----------------
lib=ctypes.CDLL('/home/claude/work/luz.so'); fp=lambda a:a.ctypes.data_as(ctypes.POINTER(ctypes.c_float))
LA=np.array(luces,'f4'); print('luces',len(LA),'llamas',len(llamas))
AMB=dict(M=(.235,.210,.225),C=(.170,.245,.265),A=(.30,.34,.25),B=(.40,.52,.70),T=(.255,.195,.185))
zmap=np.zeros((NH+3,H,W,3),'f4')
for h in range(NH+3):
    for z in range(H):
        for x in range(W): zmap[h,z,x]=AMB['B' if x>BX0 and h>=6 else zona_de(x,z,min(h,NH-1))]
def ilumina(p,n):
    p=p.astype('f4'); n=n.astype('f4'); q=p+n*.2; ix=np.clip((q[:,0]//T).astype(int),0,W-1); iz=np.clip((q[:,2]//T).astype(int),0,H-1); ih=np.clip((q[:,1]//1.5).astype(int),0,NH+2)
    am=zmap[ih,iz,ix].copy(); fu=(ix>BX0)&(ih>=6); 
    lunar=np.clip(n@np.array([.35,.8,.48]),0,1)*.55+.55; am[fu]*=lunar[fu][:,None]; am[~fu]*=(.85+.15*n[~fu][:,1:2])
    am=np.ascontiguousarray(am,'f4'); out=np.zeros_like(p); vv=np.ascontiguousarray(vox)
    lib.luz(vv.ctypes.data_as(ctypes.POINTER(ctypes.c_uint8)),W,H,NH+3,fp(np.ascontiguousarray(p)),fp(np.ascontiguousarray(n)),len(p),fp(LA),len(LA),fp(am),fp(out)); return out
# ---------------- empaqueta ----------------
B=bytearray(); u32=lambda v:B.extend(struct.pack('>I',int(v))); f32=lambda *v:B.extend(struct.pack('>%df'%len(v),*[float(q) for q in v])); nm=lambda s,n=32:B.extend(s.encode()[:n-1].ljust(n,b'\0'))
ti={n:i for i,n in enumerate(ordt)}
ti.update({'@hoja':ti['hoja'],'@oro':ti['oro'],'@cuero':ti['cuero']})
nm('MAZMORRA1',16); u32(len(ordt))
for n in ordt:
    im,s,r=tex[n]; nm(n); u32(im.width);u32(im.height);u32(s|r<<1); B.extend(im.tobytes())
for q in FU:
    u32(len(q)); 
    for c,(x,y,w,h,a) in zip(LET,q): u32(ord(c)); f32(x,y,w,h,a)
def malla(gr):   # gr: {tex:(pos,uv,col)} -> indexa
    vs=[];ix=[];gs=[]
    for tx in gr:
        p,u,c=gr[tx]; c=np.clip(c,0,1); r=np.concatenate([p.astype('f4'),u.astype('f4')],1); q=np.round(np.concatenate([r*[2000,2000,2000,4000,4000],c*255],1)).astype('i8'); _,a,b=np.unique(q,axis=0,return_index=True,return_inverse=True); b=b.reshape(-1)
        base=sum(len(x) for x in vs); d=np.zeros(len(a),dtype=[('p','>f4',5),('c','u1',4)]); d['p']=r[a]; d['c'][:,:3]=np.round(c[a]*255); d['c'][:,3]=255; vs.append(d); gs.append((ti[tx],sum(len(x) for x in ix),len(b))); ix.append(b+base)
    v=np.concatenate(vs).astype([('p','>f4',5),('c','u1',4)]); i=np.concatenate(ix); assert len(v)<65536,len(v); u32(len(gs))
    for x in gs: u32(x[0]);u32(x[1]);u32(x[2])
    u32(len(v)); B.extend(v.tobytes()); u32(len(i)); B.extend(i.astype('>u2').tobytes()); 
    if len(i)%2: B.extend(b'\0\0')
    return len(v),len(i)//3
u32(len(MALL)); 
for n,gr in MALL.items(): nm(n); malla(gr)
PJ=['zombi0','zombi1','zombi2','bruja','orco','elfo','rey','reina']; u32(len(PJ))
for n in PJ:
    z=np.load(f'{D}/p_{n}.npz',allow_pickle=True); F=z['F']; nm(n); u32(F.shape[1]);u32(F.shape[0]); k=float(np.abs(F).max())/32000; f32(k)
    u32(len(z['grupos'])); 
    for t,a,b in z['grupos']: u32(ti[t]);u32(a);u32(b)
    u32(len(z['clips']))
    for a,i,c,d in z['clips']: nm(a,16);u32(i);u32(c);f32(d)
    d=np.zeros(F.shape[1],dtype=[('u','>f4',2),('c','u1',4)]); d['u']=z['uv']; cc=z['col']; cc=cc*.62+cc.mean(-1,keepdims=True)*.38 if n!='rey' else cc*.85+cc.mean(-1,keepdims=True)*.1; d['c'][:,:3]=np.clip(cc,0,1)*255; d['c'][:,3]=255; B.extend(d.tobytes())
    t=z['tri'].reshape(-1); u32(len(t)); B.extend(t.astype('>u2').tobytes()); 
    if len(t)%2: B.extend(b'\0\0')
    q=np.round(F/k).astype('>i2').tobytes(); B.extend(q); 
    if len(q)%4: B.extend(b'\0\0')
# casillas
TI={'.':1,'o':2,'e':3,'E':4}; ZI={z:i for i,z in enumerate('MACBT')}; DI={'n':0,'e':1,'s':2,'o':3}
CI={None:0,'puerta':1,'hierro':2,'muro':3,'zarza':4,'abismo':5,'tranca':6,'jefe':7,'puerta_b':8}
u32(W);u32(H);u32(NL)
pc=[];
for L in range(NL):
    for z in range(H):
        for x in range(W): X,y,Z=centro(L,x,z); c=cel[L][z][x]; pc.append((X,y+1.2+(c['k']*1.5+.75 if c and c['t']=='e' else 0),Z))
pc=np.array(pc,'f4'); lc=sum(ilumina(pc,np.tile(np.array(n,'f4'),(len(pc),1))) for n in ((0,1,0),(1,0,0),(-1,0,0),(0,0,1),(0,0,-1)))/5
i=0
for L in range(NL):
    for z in range(H):
        for x in range(W):
            c=cel[L][z][x]; l=np.clip(lc[i]*170,0,255).astype(int); i+=1
            if not c: B.extend(bytes([0,0,0,0,0,l[0],l[1],l[2]]))
            else: B.extend(bytes([TI[c['t']],ZI[c['zona']],DI[c.get('d',c.get('eje','n'))]|(c.get('k',0)<<2),CI[c.get('cierre')],c['reg'],l[0],l[1],l[2]]))
# trozos del escenario
tr={}
for (k,tx),l in g.t.items():
    p,u,n,c=[np.concatenate([q[j] for q in l]) for j in range(4)]; tr.setdefault(k,{})[tx]=(p,u,np.clip(ilumina(p,n)*c,0,1))
ks=sorted(tr); u32(len(ks)); tt=0
for k in ks:
    al=np.concatenate([q[0] for q in tr[k].values()]); f32(*al.min(0),*al.max(0)); tt+=malla(tr[k])[1]
print('trozos',len(ks),'triangulos',tt)
u32(len(llamas)); [f32(*l) for l in llamas]
u32(len(circ)); [f32(*c) for c in circ]
u32(len(barr)); [f32(*c) for c in barr]
ET={n:i for i,n in enumerate(['zombi','orco','bruja','elfo','rey','reina','cofre','altar','espada','lore','pinchos','puerta','hierro','muro','zarza','abismo','tranca','jefe','puerta_b','caliz','relieve','tumba','fantasma'])}
IT={n:i for i,n in enumerate(['nada','llave','guante','botas','fuego','pocion','corazon','hueso'])}
u32(len(P.ent))
for e in P.ent:
    L,x,z=e['L'],e['x'],e['z']; v=pared_libre(L,x,z); 
    d=e.get('d'); 
    if e['t']=='cofre': 
        ab_=[k for k in ('s','n','e','o') if P.cel(L,x+DIR[k][0],z+DIR[k][1])]; d=ab_[0]
    p2=IT.get(e.get('item'),0) if e['t']=='cofre' else e.get('ac',0) if e['t']=='puerta' else e['n'] if e['t'] in('relieve','tumba') else e.get('txt',0) if e['t']=='lore' else DI[e['lado']] if e['t']=='tranca' else int(1000*e.get('fase',0)) if e['t']=='pinchos' else (e.get('duerme',0)|e.get('jefe',0)*2)
    for q in (ET[e['t']],L,x,z,DI[d] if d else 0,p2): u32(q)
# ---------------- mapa 3D del mando ----------------
u32(len(P.salas)); ntri=nl=0
for r,s in enumerate(P.salas):
    caras=[];lin=[]
    def lado(a,b): lin.append((a,b))
    for L in range(NL):
        for z in range(H):
            for x in range(W):
                c=cel[L][z][x]
                if not c or c['reg']!=r or c['t'] in 'oE': continue
                x0,x1,z0,z1=x*T,x*T+T,z*T,z*T+T; y=L*ALT
                if c['t']=='e':
                    dx,dz=DIR[c['d']]; f=lambda X,Z:y+(((X-(x0+T/2))*dx+(Z-(z0+T/2))*dz)/T+.5+c['k'])*1.5
                else: f=lambda X,Z:y
                q=[(x0,f(x0,z0),z0),(x0,f(x0,z1),z1),(x1,f(x1,z1),z1),(x1,f(x1,z0),z0)]; caras.append((q,1.0))
                for d,(i0,i1) in {'o':(0,1),'s':(1,2),'e':(2,3),'n':(3,0)}.items():
                    n=P.cel(L,x+DIR[d][0],z+DIR[d][1]); mismo=n and n['reg']==r and n['t']!='o' and (n['t']!='E')
                    if c['t']=='e' and ((d==c['d'] and (c['k']<2 or 1)) or d==OPU[c['d']]): continue
                    if mismo and not(c['t']!='e' and n['t']=='e' and False): continue
                    a,b=q[i0],q[i1]; h_=2.2 if not (n and n['t'] not in 'oE') else 0
                    lado(a,b)
                    if h_:
                        A_=(a[0],a[1]+h_,a[2]);B_=(b[0],b[1]+h_,b[2]); caras.append(([a,b,B_,A_],.55)); lado(A_,B_)
    # une segmentos seguidos en linea recta
    S_=set((min(a,b),max(a,b)) for a,b in lin); cam=True
    porini={}
    segs=sorted(S_); usado=set(); fin=[]
    idx_={}
    for a,b in segs: idx_.setdefault(a,[]).append(b)
    for a,b in segs:
        if (a,b) in usado: continue
        d0=np.array(b)-np.array(a); e_=b; usado.add((a,b))
        while True:
            nx=[q for q in idx_.get(e_,[]) if (e_,q) not in usado and np.allclose(np.array(q)-np.array(e_),d0)]
            if not nx: break
            usado.add((e_,nx[0])); e_=nx[0]
        fin.append((a,e_))
    V_=[]
    esqs={}
    for a,b in fin: 
        for q in (a,b): esqs.setdefault((q[0],q[2]),[]).append(q[1])
    vs=[]
    def vert(p,l,ca): vs.append((p[0],p[1],p[2],ca,0,int(255*l)))
    for q,l in caras:
        for t in (0,1,2,0,2,3): vert(q[t],l,0)
    nc=len(vs)
    ver=[((X,min(ys),Z),(X,max(ys),Z)) for (X,Z),ys in esqs.items() if max(ys)-min(ys)>1.5]
    for a,b in fin+ver:
        a,b=np.array(a),np.array(b); d=b-a; d=d/(np.linalg.norm(d)+1e-9); up=np.array([0,1,0]) if abs(d[1])<.9 else np.array([1,0,0]); s1=np.cross(d,up); s1/=np.linalg.norm(s1); s2=np.cross(d,s1); w_=.085
        for s_ in (s1,s2):
            q=[a-s_*w_-d*w_,b-s_*w_+d*w_,b+s_*w_+d*w_,a+s_*w_-d*w_]
            for t in (0,1,2,0,2,3): vert(q[t],1,1)
    nm(s['n']); u32(ZI[s['zona']]); u32(s['L']); u32(nc); u32(len(vs)-nc); ntri+=len(vs)//3
    d=np.zeros(len(vs),dtype=[('p','>f4',5),('c','u1',4)]); 
    if vs: a=np.array(vs); d['p'][:,:3]=a[:,:3]; d['c'][:]=255; d['c'][:,3]=a[:,5]; B.extend(d.tobytes())
print('mapa',len(P.salas),'salas',ntri,'tri')
if os.path.exists(D+'/sonidos.pkl'):
    so=pickle.load(open(D+'/sonidos.pkl','rb')); u32(len(so))
    for n,x,b in so:
        nm(n); u32(len(x)); u32(b); B.extend(x.astype('>i2').tobytes()); 
        if len(x)%2: B.extend(b'\0\0')
open(SAL,'wb').write(B); print('datos',round(len(B)/1e6,1),'MB')

# blender -b --factory-startup -P personajes.py -- <carpeta de assets> <salida>
# Pasa las animaciones (UAL) a cada personaje y guarda los fotogramas ya deformados.
import bpy,sys,os,math,numpy as np,mathutils
from mathutils import Matrix,Vector,Quaternion
A,OUT=sys.argv[sys.argv.index('--')+1:][:2]
UAL1=A+'/anim/Universal Animation Library[Standard]/Unreal-Godot/UAL1_Standard.glb'
UAL2=A+'/anim/Universal Animation Library 2[Standard]/Unreal-Godot/UAL2_Standard.glb'
QUAT=A+'/wiiu/Characters - Fantasy Races Kit[Standard]/Exports/GLB (Godot-Unreal)/'
PEOPLE=A+'/wiiu/Free Medieval 3D People Low Poly Pack/fbx/people_unity/'
PALETA=A+'/wiiu/Free Medieval 3D People Low Poly Pack/texture/people_texture_map.png'
def limpia(): bpy.ops.wm.read_factory_settings(use_empty=True)
def importa(f):
    (bpy.ops.import_scene.fbx if f.lower().endswith('fbx') else bpy.ops.import_scene.gltf)(filepath=f)
    return [o for o in bpy.data.objects if o.type=='ARMATURE'][0]
def M3(m): return np.array(m.to_3x3().normalized())
# --- origen: matrices de reposo y de cada fotograma
SRC={}
def lee(f,clips,paso=2):
    limpia(); a=importa(f); sc=bpy.context.scene
    W=a.matrix_world
    rest={b.name:(M3(W@b.matrix_local),np.array(W@b.head_local)) for b in a.data.bones}
    SRC['rest']=rest; SRC['hijo']={b.name:(b.children[0].name if b.children else None) for b in a.data.bones}
    if a.animation_data:
        for t in list(a.animation_data.nla_tracks): a.animation_data.nla_tracks.remove(t)
    else: a.animation_data_create()
    for c in clips:
        act=bpy.data.actions[c+'_Armature']; a.animation_data.action=act
        f0,f1=act.frame_range; n=max(1,int(round((f1-f0)/paso))); fr=[]
        for i in range(n+1):
            t=f0+(f1-f0)*i/n; sc.frame_set(int(t),subframe=t-int(t)); bpy.context.view_layer.update()
            fr.append({p.name:(M3(W@p.matrix),np.array(W@p.head)) for p in a.pose.bones})
        SRC[c]=(fr,(f1-f0)/24.0/n)
        print('clip',c,len(fr))
lee(UAL1,['Idle_Loop','Walk_Loop','Sword_Idle','Sword_Attack','Hit_Chest','Hit_Head','Death01','Spell_Simple_Enter','Spell_Simple_Idle_Loop','Spell_Simple_Shoot','Idle_Talking_Loop','Jog_Fwd_Loop'])
lee(UAL2,['Sword_Regular_A','Sword_Regular_A_Rec','Sword_Regular_B','Sword_Regular_B_Rec','Sword_Regular_C','Sword_Heavy_Combo','Sword_Block','Sword_Dash','Hit_Knockback','Zombie_Idle_Loop','Zombie_Walk_Fwd_Loop','Zombie_Scratch','LayToIdle','Idle_Shield_Break','OverhandThrow'])
def gira(a,b):
    q=Vector(a).rotation_difference(Vector(b)); return np.array(q.to_matrix())
ALINEA=['upperarm_l','upperarm_r','lowerarm_l','lowerarm_r','thigh_l','thigh_r','calf_l','calf_r','clavicle_l','clavicle_r']
def espada(largo,ancho,tipo):
    # hoja en +Y, plano en X. devuelve quads (4 puntos, uv, textura, color)
    q=[]; 
    def caja(x0,x1,y0,y1,z0,z1,tex,c):
        P=lambda x,y,z:(x,y,z)
        for f in [[(x0,y0,z1),(x1,y0,z1),(x1,y1,z1),(x0,y1,z1)],[(x1,y0,z0),(x0,y0,z0),(x0,y1,z0),(x1,y1,z0)],[(x1,y0,z1),(x1,y0,z0),(x1,y1,z0),(x1,y1,z1)],[(x0,y0,z0),(x0,y0,z1),(x0,y1,z1),(x0,y1,z0)],[(x0,y1,z1),(x1,y1,z1),(x1,y1,z0),(x0,y1,z0)],[(x0,y0,z0),(x1,y0,z0),(x1,y0,z1),(x0,y0,z1)]]:
            q.append((f,[(0,0),(1,0),(1,1),(0,1)],tex,c))
    caja(-.018,.018,-.13,.10,-.018,.018,'cuero',(.75,.6,.5))
    caja(-.03,.03,-.18,-.13,-.03,.03,'oro',(1,.85,.5))
    caja(-.15 if tipo!='orco' else -.07,.15 if tipo!='orco' else .07,.10,.14,-.028,.028,'oro',(1,.85,.5) if tipo!='orco' else (.6,.55,.5))
    w=ancho/2; e=.014; y0=.14; ys=[y0,y0+(largo-y0)*.45,y0+(largo-y0)*.86,largo]
    ws=[w,w*.92,w*.8,0] if tipo!='orco' else [w*.8,w*1.1,w*1.5,w*.3]
    for i in range(3):
        a,b,wa,wb=ys[i],ys[i+1],ws[i],ws[i+1]; ea=e; eb=e if i<2 else .002
        for s in (1,-1):
            for lado in (1,-1):
                p=[(0,a,s*ea),(lado*wa,a,0),(lado*wb,b,0),(0,b,s*eb)]
                uv=[(.5,a),(.5+lado*.5,a),(.5+lado*.5,b),(.5,b)]
                if s*lado<0: p.reverse(); uv.reverse()
                l=1.0 if lado>0 else .72
                q.append((p,uv,'hoja',(l,l,l)))
    return q
def personaje(nombre,fich,clips,tris,alto=None,arma=None,tinte=(1,1,1),paleta=False):
    limpia(); a=importa(fich); 
    ms=[o for o in bpy.data.objects if o.type=='MESH' and o.vertex_groups]
    W=a.matrix_world; bones=a.data.bones; low={b.name.lower():b for b in bones}
    P=lambda n:np.array(W@low[n].head_local)
    up=P('head')-P('pelvis'); up/=np.linalg.norm(up); iz=P('upperarm_l')-P('upperarm_r'); iz-=up*iz.dot(up); iz/=np.linalg.norm(iz)
    N=np.array([iz,np.cross(up,iz),up])  # filas: a base x=izquierda, z=arriba
    for o in ms:
        if o.data.shape_keys: o.shape_key_clear()
    tot=sum(len(p.vertices)-2 for o in ms for p in o.data.polygons)
    for o in ms:
        if tris<tot:
            for m in list(o.modifiers):
                if m.type!='ARMATURE': o.modifiers.remove(m)
            d=o.modifiers.new('d','DECIMATE'); d.ratio=tris/tot
            bpy.context.view_layer.objects.active=o; 
            while o.modifiers[0]!=d: bpy.ops.object.modifier_move_up(modifier='d')
            bpy.ops.object.modifier_apply(modifier='d')
    pal=None
    if paleta:
        im=bpy.data.images.load(PALETA); pal=np.array(im.pixels[:]).reshape(im.size[1],im.size[0],4)
    idx={b.name:i for i,b in enumerate(bones)}
    pos=[];uvs=[];cols=[];w=[];grupos={} ; key={}
    for o in ms:
        me=o.data; me.calc_loop_triangles(); Wm=o.matrix_world; ul=me.uv_layers.active.data
        gn={g.index:g.name for g in o.vertex_groups}; vw=[]
        for v in me.vertices:
            L=[(idx[gn[g.group]],g.weight) for g in v.groups if gn.get(g.group) in idx and g.weight>.001]; L=sorted(L,key=lambda x:-x[1])[:4]; s=sum(x[1] for x in L) or 1
            vw.append([(i,x/s) for i,x in L] or [(idx[low['pelvis'].name],1)])
        co=np.array([Wm@v.co for v in me.vertices])@N.T
        N3=np.array(Wm.to_3x3().inverted().transposed())
        no=np.array([v.normal for v in me.vertices])@N3.T@N.T; no/=np.linalg.norm(no,axis=1)[:,None]+1e-9
        for t in me.loop_triangles:
            mat=me.materials[t.material_index] if me.materials else None
            tex='blanco'
            if not paleta and mat and mat.use_nodes:
                bs=[n for n in mat.node_tree.nodes if n.type=='BSDF_PRINCIPLED']; 
                if bs and bs[0].inputs['Base Color'].links:
                    nd=bs[0].inputs['Base Color'].links[0].from_node
                    while nd.type!='TEX_IMAGE' and any(i.links for i in nd.inputs): nd=[i for i in nd.inputs if i.links][0].links[0].from_node
                    if nd.type=='TEX_IMAGE': tex=nd.image.name
            tri=[]
            for li in t.loops:
                vi=me.loops[li].vertex_index; uv=ul[li].uv; n=no[vi]
                s=.62+.25*n[2]+.18*(-n[1]); s=max(.3,min(1.05,s))
                c=np.array([s,s,s])*tinte
                if pal is not None:
                    H_,W_=pal.shape[:2]; px=pal[int(min(H_-1,max(0,uv[1]%1*H_))),int(min(W_-1,uv[0]%1*W_))][:3]; c=c*px; u=(0,0)
                else: u=(uv[0],1-uv[1])
                k=(id(o),vi,round(u[0],4),round(u[1],4),tuple(np.round(c,2)))
                if k not in key: key[k]=len(pos); pos.append(co[vi]); uvs.append(u); cols.append(c); w.append(vw[vi])
                tri.append(key[k])
            grupos.setdefault(tex,[]).append(tri)
    if arma:
        h=low['hand_r']; ph=N@P('hand_r'); f1=[n for n in low if n.startswith('index_01_r')][0]; f2=[n for n in low if n.startswith('pinky_01_r') or n.startswith('ring_01_r')][0]; fm=[n for n in low if n.startswith('middle_01_r') or n.startswith('ring_01_r')][0]
        ej=N@(P(f1)-P(f2)); ej/=np.linalg.norm(ej); med=(N@P(fm)-ph); med/=np.linalg.norm(med); ej-=med*ej.dot(med); ej/=np.linalg.norm(ej)
        n3=np.cross(med,ej); c0=ph+(N@P(fm)-ph)*.9+n3*0
        B=np.stack([med,ej,np.cross(med,ej)],1); esc=np.linalg.norm(up) 
        for q,uv,tex,c in espada(*arma):
            b=len(pos)
            for p,u in zip(q,uv): pos.append(c0+B@np.array(p)); uvs.append(u); cols.append(np.array(c)); w.append([(idx[h.name],1)])
            grupos.setdefault('@'+tex,[]).extend([[b,b+1,b+2],[b,b+2,b+3]])
    pos=np.array(pos); nV=len(pos)
    RT={b.name:N@M3(W@b.matrix_local) for b in bones}; HT={b.name:N@np.array(W@b.head_local) for b in bones}
    src=SRC['rest']; sl={k.lower():k for k in src}
    esc=(HT[low['thigh_l'].name][2]-HT[low['foot_l'].name][2])/(src['thigh_l'][1][2]-src['foot_l'][1][2])
    AL={}
    for n in ALINEA:
        b=low[n]; c=[x for x in b.children][0]; dt=HT[c.name]-HT[b.name]; hs=SRC['hijo'][sl[n]]; ds=src[hs][1]-src[sl[n]][1]; AL[b.name]=gira(dt,ds)
    orden=[]
    def rec(b): orden.append(b); [rec(c) for c in b.children]
    [rec(b) for b in bones if not b.parent]
    WI=np.zeros((nV,4),int); WW=np.zeros((nV,4))
    for i,l in enumerate(w):
        for j,(k,x) in enumerate(l[:4]): WI[i,j]=k; WW[i,j]=x
    RR=np.stack([RT[b.name] for b in bones]); HH=np.stack([HT[b.name] for b in bones])
    local=pos[:,None,:]-HH[WI]                              # nV,4,3
    local=np.einsum('vkji,vkj->vki',RR[WI],local)           # al espacio del hueso
    F=[];tabla=[];suelo=pos[:,2].min()
    def pose(q,rec_,aj=None):
        R={};H={};R0={}
        for b in orden:
            n=b.name.lower(); s=sl.get(n); pa=b.parent.name if b.parent else None
            if s is not None:
                r=q[s][0]@src[s][0].T; r=r@AL[b.name] if b.name in AL else r; R0[b.name]=r@RT[b.name]
            else: R0[b.name]=(R0[pa]@RT[pa].T@RT[b.name]) if pa else RT[b.name]
            R[b.name]=R[pa]@R0[pa].T@R0[b.name] if pa else R0[b.name]     # sigue al padre si a este lo han movido
            if not pa: H[b.name]=HT[b.name]
            elif n=='pelvis':
                d=(q['pelvis'][1]-src['pelvis'][1])*esc
                if rec_: d[0]=d[1]=0
                if aj: d=d+np.array(aj['baja'])
                H[b.name]=HT[b.name]+d
            else: H[b.name]=H[pa]+R[pa]@RT[pa].T@(HT[b.name]-HT[pa])
            if aj and n=='spine_01': R[b.name]=aj['tronco']@R[b.name]
            if aj:
                for l in 'rl':
                    m=mano_[l]
                    if n=='upperarm_'+l:
                        S=H[b.name]; T_=aj['mano'] if l=='r' else aj['mano']-aj['hoja']*.17*tal; v=T_-S; L1,L2=m['l1'],m['l2']; dd=min(np.linalg.norm(v),(L1+L2)*.985); u=v/np.linalg.norm(v); T_=S+u*dd; ca=(L1*L1+dd*dd-L2*L2)/(2*L1*dd); ca=max(-1,min(1,ca)); po=np.array([-.55 if l=='r' else .55,.15,-1.0]); po-=u*po.dot(u); po/=np.linalg.norm(po); E_=S+u*L1*ca+po*L1*math.sqrt(1-ca*ca); m['E']=E_; m['T']=T_
                        ch=low['lowerarm_'+l].name; dc=R[b.name]@RT[b.name].T@(HT[ch]-HT[b.name]); R[b.name]=gira(dc,E_-S)@R[b.name]
                    elif n=='lowerarm_'+l:
                        ch=low['hand_'+l].name; dc=R[b.name]@RT[b.name].T@(HT[ch]-HT[b.name]); R[b.name]=gira(dc,m['T']-H[b.name])@R[b.name]; m['fd']=(m['T']-H[b.name])
                    elif n=='hand_'+l:
                        h_=aj['hoja']; me_=m['fd']-h_*m['fd'].dot(h_); me_=me_/(np.linalg.norm(me_)+1e-9); Bd=np.stack([me_,h_,np.cross(me_,h_)],1); R[b.name]=Bd@m['B'].T@RT[b.name]
        r_=np.stack([R[b.name] for b in bones]); h_=np.stack([H[b.name] for b in bones])
        v=np.einsum('vkij,vkj->vki',r_[WI],local)+h_[WI]; return (v*WW[:,:,None]).sum(1)
    for alias,(cs,rec_) in clips.items():
        ini=len(F); dt=0
        for c in cs:
            fr,dt=SRC[c]
            for q in fr: F.append(pose(q,rec_))
        tabla.append((alias,ini,len(F)-ini,dt))
    if arma:
        mano_={}; tal=(HT[low['head'].name][2]-suelo)/1.6; ho=HT[low['upperarm_r'].name][2]
        for l in 'rl':
            g=lambda *ks:HT[[low[n].name for k in ks for n in low if n.startswith(k+'_'+l)][0]]; ph_=g('hand'); e_=g('index_01')-g('pinky_01','ring_01','middle_01'); e_/=np.linalg.norm(e_); m_=g('middle_01','ring_01','index_01')-ph_; m_/=np.linalg.norm(m_); e_-=m_*e_.dot(m_); e_/=np.linalg.norm(e_)
            mano_[l]=dict(l1=np.linalg.norm(g('lowerarm')-g('upperarm')),l2=np.linalg.norm(ph_-g('lowerarm')),B=np.stack([m_,e_,np.cross(m_,e_)],1))
        q0=SRC['Sword_Idle'][0]; ade=np.array([0,-1.,0]); al=mano_['r']['l1']+mano_['r']['l2']
        def rz(a): c,s=math.cos(a),math.sin(a); return np.array([[c,-s,0],[s,c,0],[0,0,1.]])
        def rx(a): c,s=math.cos(a),math.sin(a); return np.array([[1.,0,0],[0,c,-s],[0,s,c]])
        cen=np.array([0,0,ho-.24*tal])
        su=lambda x:max(0,min(1,x))**2*(3-2*max(0,min(1,x)))
        for i,te in enumerate((0,180,-90,-45,-135)):      # tajos: hacia donde van vistos por el jugador
            D3=np.array([math.cos(math.radians(te)),0,math.sin(math.radians(te))]); ini=len(F); dt=.0333
            for k in range(28):
                t=k*dt; f0,f1,f2=-118,82,20
                fi=f0*su(t/.26) if t<.30 else f0+(f1-f0)*((t-.30)/.16)**1.15 if t<.46 else f1 if t<.56 else f1+(f2-f1)*su((t-.56)/.34)
                fi=math.radians(fi); w=su(t/.2); ho_=math.cos(fi)*ade+math.sin(fi)*D3; ho_=ho_+np.array([0,0,.12]); ho_/=np.linalg.norm(ho_)
                ma=cen+ade*al*(.62+.22*max(0,math.cos(fi)))+D3*math.sin(fi)*al*.42; 
                if te==-90 and math.sin(fi)<0: ma=ma+np.array([0,.10*tal,.12*tal])
                tr=rz(math.sin(fi)*math.cos(math.radians(te))*.55)@rx(-math.sin(fi)*math.sin(math.radians(te))*-.28+.10*w)
                av=.0 if t<.3 else .16*su((t-.3)/.14)*(1-su((t-.56)/.34))
                F.append(pose(q0[int(t/ .12)%len(q0)],1,dict(mano=ma,hoja=ho_,tronco=tr,baja=[0,-av*tal,-.05*tal*w])))
            tabla.append(('a%d'%i,ini,28,dt))
        for i,al_ in enumerate((0,90,45,135)):            # guardias: angulo de la hoja visto por el jugador
            ini=len(F); dt=.14
            for k in range(9):
                o=math.sin(k/8*2*math.pi); a_=math.radians(al_+2.5*o); ho_=np.array([math.cos(a_)*.95,-.30,math.sin(a_)*.95]); ho_/=np.linalg.norm(ho_); ma=cen+ade*al*.80-np.array([ho_[0],0,ho_[2]])*.36*tal+np.array([0,0,.02*o-.02])
                F.append(pose(q0[k%len(q0)],1,dict(mano=ma,hoja=ho_,tronco=rx(.06),baja=[0,0,-.03*tal+.01*o])))
            tabla.append(('g%d'%i,ini,9,dt))
    F=np.array(F); F[:,:,2]-=suelo
    k=(alto/(pos[:,2].max()-suelo)) if alto else 1; F*=k
    G=np.stack([F[:,:,0],F[:,:,2],-F[:,:,1]],-1).astype(np.float32)
    texs=[]
    tr=[];gr=[]
    for t,l in grupos.items():
        gr.append((t,len(tr)*3,len(l)*3)); tr+=l
        if t in bpy.data.images and t not in ('Render Result',):
            im=bpy.data.images[t]; p=f'{OUT}/tex_{t.split(".")[0]}.png'
            if im.size[0] and not os.path.exists(p): im.filepath_raw=p; im.file_format='PNG'; im.save()
    np.savez(f'{OUT}/p_{nombre}.npz',F=G,uv=np.array(uvs,np.float32),col=np.clip(np.array(cols),0,1.2).astype(np.float32),tri=np.array(tr,np.uint16),grupos=np.array(gr,object),clips=np.array(tabla,object))
    print('PJ',nombre,'verts',nV,'tris',len(tr),'frames',len(F),'MB',round(F.shape[0]*nV*6/1e6,2),'alto',round(float(G[0,:,1].max()),2),[ (g[0],g[2]//3) for g in gr])
GO={'golpe2':(['Hit_Head'],1),'tumba':(['Hit_Knockback'],0)}
Z={'quieto':(['Zombie_Idle_Loop'],1),'anda':(['Zombie_Walk_Fwd_Loop'],1),'ataca':(['Zombie_Scratch'],1),'golpe':(['Hit_Chest'],1),'muere':(['Death01'],0),'levanta':(['LayToIdle'],0)}
S={'quieto':(['Sword_Idle'],1),'anda':(['Walk_Loop'],1),'corre':(['Jog_Fwd_Loop'],1),'tajo':(['Sword_Regular_A','Sword_Regular_A_Rec'],1),'reves':(['Sword_Regular_B','Sword_Regular_B_Rec'],1),'golpe':(['Hit_Chest'],1),'guardia':(['Sword_Block'],1),'muere':(['Death01'],0),'aturde':(['Idle_Shield_Break'],1),'mazazo':(['Sword_Attack'],1)}
B={'quieto':(['Idle_Loop'],1),'anda':(['Walk_Loop'],1),'carga':(['Spell_Simple_Enter','Spell_Simple_Idle_Loop'],1),'lanza':(['Spell_Simple_Shoot'],1),'golpe':(['Hit_Head'],1),'muere':(['Death01'],0)}
Z.update(GO); S.update(GO); B.update(GO); S['levanta']=B['levanta']=(['LayToIdle'],0)
K=dict(S); K.update({'combo':(['Sword_Heavy_Combo'],1),'dash':(['Sword_Dash'],1),'habla':(['Idle_Talking_Loop'],1),'lanza':(['OverhandThrow'],1)})
for i,n in enumerate(['peasant_1','peasant_3','city_dwellers_2']): personaje('zombi%d'%i,PEOPLE+n+'.fbx',Z,1800,tinte=(.72,.85,.66),paleta=True,alto=1.75)
personaje('bruja',PEOPLE+'peasant_6.fbx',B,1800,tinte=(.75,.6,.9),paleta=True,alto=1.8)
personaje('orco',QUAT+'Orc_Male.glb',S,2600,arma=(.95,.075,'orco'),alto=2.0)
personaje('elfo',QUAT+'Elf_Male.glb',S,2600,arma=(1.1,.05,'elfo'),alto=2.15,tinte=(.72,.72,.95))
personaje('rey',PEOPLE+'king.fbx',K,2600,arma=(1.35,.10,'rey'),alto=2.45,tinte=(.8,.75,.85),paleta=True)
personaje('reina',PEOPLE+'queen.fbx',{'quieto':(['Idle_Loop'],1),'habla':(['Idle_Talking_Loop'],1)},1800,paleta=True,alto=1.8)

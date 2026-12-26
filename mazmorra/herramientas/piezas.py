# blender -b --factory-startup -P piezas.py -- <assets> <salida>: piezas del escenario a triangulos sueltos
import bpy,sys,os,glob,pickle,numpy as np,mathutils
A,OUT=sys.argv[sys.argv.index('--')+1:][:2]; R={}; TX={}
def saca(o,texde,nombre,esc,centra=True):
    me=o.data; me.calc_loop_triangles(); W=np.array(o.matrix_world); M=W[:3,:3]; N=np.linalg.inv(M).T
    co=np.array([v.co for v in me.vertices])@M.T+W[:3,3]
    if hasattr(me,'calc_normals_split'): me.calc_normals_split()
    ul=me.uv_layers.active.data if me.uv_layers.active else None
    g={}
    for t in me.loop_triangles:
        m=me.materials[t.material_index] if len(me.materials) else None; tx=texde(m)
        p=[co[me.loops[l].vertex_index] for l in t.loops]; uv=[(ul[l].uv[0],1-ul[l].uv[1]) if ul else (0,0) for l in t.loops]; n=[np.array(me.loops[l].normal)@N.T for l in t.loops]
        if np.linalg.det(M)<0: p.reverse();uv.reverse();n.reverse()
        g.setdefault(tx,[]).append((p,uv,n))
    allp=np.concatenate([np.array([x[0] for x in l]).reshape(-1,3) for l in g.values()]); mn,mx=allp.min(0),allp.max(0); c=(mn+mx)/2; c[2]=mn[2]
    if not centra: c=np.zeros(3)
    out=R.setdefault(nombre,{})
    for tx,l in g.items():
        p=(np.array([x[0] for x in l])-c)*esc; uv=np.array([x[1] for x in l]); n=np.array([x[2] for x in l]); n/=np.linalg.norm(n,axis=-1,keepdims=True)+1e-9
        f=lambda a:np.stack([a[...,0],a[...,2],-a[...,1]],-1)
        b=(f(p).astype('f4'),uv.astype('f4'),f(n).astype('f4'))
        out[tx]=tuple(np.concatenate([x,y]) for x,y in zip(out[tx],b)) if tx in out else b
P=A+'/wiiu/PSX_Dungeon/'
mp={'N64':'Dungeon_Map','DoorsMap':'Doors_Map','CratesAndBarrels':'CratesAndBarrels_Map','Chain':'TEX_Chain_02','Material':'TEX_Rusty_Metal_01'}
for f in sorted(glob.glob(P+'Models/*.fbx')):
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=f); n=os.path.basename(f)[:-4]
    ob=[o for o in bpy.data.objects if o.type=='MESH']
    if n=='Chest':
        P_=[(o,) for o in ob]; 
        # caja y tapa con el mismo centro
        al=np.concatenate([np.array([o.matrix_world@v.co for v in o.data.vertices]) for o in ob]); c=(al.min(0)+al.max(0))/2; c[2]=al.min(0)[2]
        for o in ob:
            z=np.array([o.matrix_world@v.co for v in o.data.vertices])[:,2]
            o.matrix_world=mathutils.Matrix.Translation([-x for x in c])@o.matrix_world; bpy.context.view_layer.update()
            saca(o,lambda m:mp.get(m.name.split('.')[0],'Dungeon_Map'),'Chest_Tapa' if z.max()>7.9 else 'Chest_Caja',.13,False)
        print('cofre',[(o.name) for o in ob]); continue
    for o in ob: saca(o,lambda m:mp.get(m.name.split('.')[0] if m else '','Dungeon_Map'),n,.15)
def escena(f,texd,lista,pre=''):
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=f)
    idx={x.lower().rsplit('.',1)[0]:x for x in os.listdir(texd)}
    def tx(m):
        if not m: return 'blanco'
        im=[n for n in m.node_tree.nodes if n.type=='TEX_IMAGE' and n.image] if m.use_nodes else []
        nm=[os.path.splitext(os.path.basename(n.image.filepath.replace('\\','/')))[0].lower() or n.image.name.lower().split('.')[0] for n in im]
        p=next((idx[x] for x in nm if x in idx),None) or idx.get(m.name.lower().split('.')[0])
        if not p: return 'blanco'
        TX[pre+p.rsplit('.',1)[0]]=texd+'/'+p; return pre+p.rsplit('.',1)[0]
    for n,(alias,esc) in lista.items():
        o=bpy.data.objects.get(n)
        if not o: print('FALTA',n); continue
        saca(o,tx,alias,esc)
escena(A+'/wiiu/Vegetation/Models/Vegetation.fbx',A+'/wiiu/Vegetation/Textures',{'Rock_V':('roca0',.55),'Rock_05_V':('roca1',.5),'Rock_04_V':('roca2',.5),'Rock_10_V':('roca3',.42),'Rock_07_V':('roca4',.5),'Rock_09_V':('roca5',.26),'Rock_03_V':('roca6',.45),'Grass_P.001':('hierba0',.6),'Grass_P.002':('hierba1',.6),'Grass_P.005':('hierba2',.6),'Tree_B':('arbolB',.8),'Plane.014':('zarza0',.9),'Plane.016':('zarza1',.6),'Trunk_01_V':('tronco0',.55),'Trunk_V':('tronco1',.6),'Trunk_V.001':('tocon',.8),'Axe':('hacha',1.4),'Book.001':('libros',.8),'Cylinder.014':('taburete',1),'firewood':('lena',1),'Tree_06':('arbolG',.38)},'v_')
escena(A+'/sewer/Sewer/Models/Sewers.fbx',A+'/sewer/Sewer/Textures',{'Pipe':('tubo0',.35),'Pipe_005':('tubo1',.35),'Pipe_006':('tubo2',.35),'Pipe_004':('tubo3',.35),'SerwersP_011':('reja0',.7),'SerwersP1_010':('reja1',.7),'debris_03':('cascote0',.8),'debris_05':('cascote1',.8),'Bricks':('ladrillos',1),'TB':('pale',.8)},'s_')
bpy.ops.wm.read_factory_settings(use_empty=True)
escena(A+'/trees/Trees/Trees.fbx',A+'/trees/Trees',{n:('arbol%d'%i,.6) for i,n in enumerate(['Tree','Tree_1','Tree_2','Tree_3','Tree_5','Tree_6','Tree_7'])},'t_')
pickle.dump((R,TX),open(OUT+'/piezas.pkl','wb'))
for n,g in R.items():
    a=np.concatenate([x[0].reshape(-1,3) for x in g.values()]); print('PZ',n,sum(len(x[0]) for x in g.values()),[round(float(v),2) for v in a.min(0)],[round(float(v),2) for v in a.max(0)],list(g))

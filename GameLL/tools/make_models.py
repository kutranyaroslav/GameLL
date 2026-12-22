"""Generate original GameLL fixtures with only the Python standard library."""
import json, struct, zlib, math, base64, sys, uuid
from pathlib import Path
out=Path(__file__).resolve().parents[1]/'Assets/Models'
out.mkdir(parents=True,exist_ok=True)
def chunk(tag,b):
    return struct.pack('>I',len(b))+tag+b+struct.pack('>I',zlib.crc32(tag+b))
png=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',4,4,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(b''.join(b'\0'+bytes([v,v,v])*4 for v in [255,230,215,200])))+chunk(b'IEND',b'')
def generate(name):
    data=bytearray()
    clay = name == 'clay'
    editor_meshes = {}
    editor_clips = []
    nodes=[]; views=[]; acc=[]; meshes=[]; mats=[]; animations=[]
    g=dict(asset=dict(version='2.0',generator='GameLL fixture'),scene=0,scenes=[dict(nodes=[0])],nodes=nodes,meshes=meshes,materials=mats,accessors=acc,bufferViews=views,textures=[dict(source=0)])
    def view(b):
        data.extend(bytes(-len(data)%4))
        views.append(dict(buffer=0,byteOffset=len(data),byteLength=len(b))); data.extend(b)
        return len(views)-1
    def add(rows,fmt='f'):
        n=len(rows[0]);v=view(b''.join(struct.pack('<'+str(n)+fmt,*r) for r in rows))
        a=dict(bufferView=v,componentType={'H':5123,'f':5126}[fmt],type={1:'SCALAR',2:'VEC2',3:'VEC3',4:'VEC4',16:'MAT4'}[n],count=len(rows))
        if n in [1,3]:a.update(min=list(map(min,zip(*rows))),max=list(map(max,zip(*rows))))
        acc.append(a);return len(acc)-1
    g['images']=[dict(bufferView=view(png),mimeType='image/png')]
    def node(label,parent=None,t=(0,0,0)):
        if clay:
            label=label.replace('clavicle_', 'shoulder_')
            if label.endswith(('_l','_r')): label=label[:-1]+label[-1].upper()
        i=len(nodes);nodes.append(dict(name=label,translation=t))
        if parent is not None:nodes[parent].setdefault('children',[]).append(i)
        return i
    def box(parent,t,size,color,skin=False):
        i=node('part'+str(len(meshes)),parent,t)
        verts=[(x*size[0]/2,y*size[1]/2+(0.5 if skin else 0),z*size[2]/2) for z in (-1,1) for y in (-1,1) for x in (-1,1)]
        faces=[[4,5,7,6],[1,0,2,3],[0,4,6,2],[5,1,3,7],[6,7,3,2],[0,1,5,4]]
        vs=[verts[k] for f in faces for k in f]
        faces_indices = [(k*4+j,) for k in range(6) for j in [0,1,2,0,2,3]]
        if clay:
            palette = {'263244':'252940','c74336':'2379ff','e6cf91':'8be5ff','f3bd97':'ffe1b5',
                       '242135':'ffdd99','282138':'eeb877','231e29':'453046','35475e':'4fdb67',
                       '202636':'25ad52','151827':'107447','ac352e':'ff791b','353743':'ff962d',
                       'e7af8e':'ffb136'}
            color = palette.get(color,color)
            # Rounded, faceted clay lumps. Every rigid segment keeps its own pivot.
            vs = []
            for ring in range(1,6):
                lat=math.pi*ring/6
                for segment in range(10):
                    lon=2*math.pi*segment/10
                    vs.append((size[0]*math.sin(lat)*math.cos(lon)/2,
                               size[1]*math.cos(lat)/2,
                               size[2]*math.sin(lat)*math.sin(lon)/2))
            top=len(vs); vs.append((0,size[1]/2,0))
            bottom=len(vs); vs.append((0,-size[1]/2,0))
            triangles=[]
            for col in range(10):
                nxt=(col+1)%10
                triangles.append((top,nxt,col))
                for row in range(4):
                    m=row*10; a,b,c,d=m+col,m+nxt,m+10+col,m+10+nxt
                    triangles.extend([(a,b,c),(b,d,c)])
                triangles.append((bottom,40+col,40+nxt))
            # Verify outward winding for both caps and strips.
            for k,(a,b,c) in enumerate(triangles):
                A,B,C=vs[a],vs[b],vs[c]
                u=[B[j]-A[j] for j in range(3)]; v=[C[j]-A[j] for j in range(3)]
                normal=[u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]]
                if sum(normal[j]*(A[j]+B[j]+C[j]) for j in range(3))<0:
                    triangles[k]=(a,c,b)
            faces_indices=[(j,) for tri in triangles for j in tri]
            uv=[(.5,.2+(v[1]/size[1]+.5)*.6) for v in vs]
            editor_meshes[i]=(vs,triangles,color)
        else:
            uv=[(0,1),(1,1),(1,0),(0,0)]*6
        attrs=dict(POSITION=add(vs),TEXCOORD_0=add(uv))
        if skin:
            attrs.update(JOINTS_0=add([(0,int(y),0,0) for x,y,z in vs],'H'),WEIGHTS_0=add([(1-.9*y,.9*y,0,0) for x,y,z in vs]))
            nodes[i]['skin']=0
        nodes[i]['mesh']=len(meshes)
        meshes.append(dict(primitives=[dict(attributes=attrs,indices=add(faces_indices,'H'),material=len(mats))]))
        mats.append(dict(pbrMetallicRoughness=dict(baseColorTexture=dict(index=0),baseColorFactor=[v/255 for v in bytes.fromhex(color)]+[1],metallicFactor=0)))
    def clip(label,tracks,duration=1):
        a=dict(name=label,channels=[],samplers=[])
        for target,path,values in tracks:
            a['channels'].append(dict(target=dict(node=target,path=path),sampler=len(a['samplers'])))
            a['samplers'].append(dict(input=add([(duration*i/(len(values)-1),) for i in range(len(values))]),output=add(values)))
        animations.append(a)
        if clay: editor_clips.append((label,tracks,duration))
    def rx(a):return (math.sin(a/2),0,0,math.cos(a/2))
    if name in ['pistol','rifle']:
        r=node('weapon_root'); length=.54 if name=='pistol' else .86
        box(r,(0,0,length/2),(.14,.16,length),'566873');box(r,(0,-.12,.04),(.11,.24,.14),'202537')
        for label,z in [('muzzle',length),('grip_l',.3),('grip_r',0),('magazine_socket',.14)]:node(label,r,(0,0,z))
    elif name=='crate':
        r=node('root');box(r,(0,.38,0),(.9,.76,.9),'a76537')
        for y in [.08,.66]:box(r,(0,y,0),(.95,.09,.95),'e7b963')
    elif name=='skin':
        r=node('root');b=node('joint',r,(0,.5,0));box(None,(0,0,0),(.5,1,.4),'65ddeb',True)
        g['scenes'][0]['nodes'].append(2)
        g['skins']=[dict(joints=[r,b],skeleton=r,inverseBindMatrices=add([(1,0,0,0,0,1,0,0,0,0,1,0,0,y,0,1) for y in [0,-.5]]))]
        clip('bend',[(b,'rotation',[rx(0),rx(1.4),rx(0)])])
    else:
        r=node('root');p=node('pelvis',r,(0,.84,0));s=node('spine',p,(0,.12,0));c=node('chest',s,(0,.28,0))
        box(p,(0,.03,0),(.49,.24,.31),'263244');box(s,(0,.23,0),(.53,.48,.32),'c74336')
        box(c,(0,.1,.17),(.33,.09,.04),'e6cf91')
        h=node('head',node('neck',c,(0,.21,0)),(0,.19,0))
        box(h,(0,0,0),(.39,.39,.39),'f3bd97');box(h,(0,.16,-.03),(.44,.16,.46),'242135')
        box(h,(0,-.01,-.16),(.44,.33,.2),'282138');box(h,(0,.02,.2),(.31,.065,.03),'231e29')
        legs=[]; arms=[]; shins=[]
        for side,x in [('r',-.16),('l',.16)]:
            thigh=node('thigh_'+side,p,(x,0,0));legs.append(thigh)
            shin=node('shin_'+side,thigh,(0,-.38,0));foot=node('foot_'+side,shin,(0,-.38,0));shins.append(shin)
            box(thigh,(0,-.18,0),(.21,.41,.26),'35475e');box(shin,(0,-.18,0),(.2,.37,.24),'202636');box(foot,(0,0,.06),(.23,.16,.36),'151827')
            arm=node('upper_arm_'+side,node('clavicle_'+side,c),(x*2,.07,0));box(arm,(0,-.06,.13),(.15,.21,.34),'ac352e')
            fore=node('forearm_'+side,arm,(0,-.09,.29));box(fore,(-x*.5,0,.13),(.2,.15,.3),'353743')
            arms.append((arm,fore));hand=node('hand_'+side,fore,(-x,0,.28));box(hand,(0,0,0),(.16,.16,.17),'e7af8e')
            if side=='r':node('weapon_socket',hand,(0,.06,.04))
        for label,amp,sec in [('idle',.035,2),('walk',.45,1),('run',.75,.6),('aim',.01,1),('shoot',-.19,.18),('reload',.5,1),('melee',.55,.5),('hurt',-.45,.45),('death',1.45,1),('interact',.35,.8)] + ([('crouch',.05,1.6), ('crouch_walk',.38,1.1)] if clay else []):
            tracks=[(s,'rotation',[rx(0),rx(amp if label not in ('walk','run') else .09),rx(amp if label=='death' else 0)])]
            if label in ('walk','run'):
                for j,k in enumerate(legs):
                    v=amp*(-1)**j;tracks.append((k,'rotation',[rx(-v),rx(v),rx(-v)]))
            if clay:
                if label in ('crouch','crouch_walk'):
                    pulse=.06 if label=='crouch_walk' else .025
                    tracks=[(p,'translation',[(0,.55,0),(0,.55-pulse,0),(0,.55,0)]),
                            (s,'rotation',[rx(.25),rx(.31),rx(.25)])]
                    for j,k in enumerate(legs):
                        v=(-1)**j*(.37 if label=='crouch_walk' else .025)
                        tracks += [(k,'rotation',[rx(-.94-v),rx(-.94+v),rx(-.94-v)]),
                                   (shins[j],'rotation',[rx(1.86+v),rx(1.86-v),rx(1.86+v)])]
                elif label in ('walk','run'):
                    for j,k in enumerate(shins):
                        motion=amp*(-1)**j
                        tracks.append((arms[j][0],'rotation',[rx(.55+motion),rx(.55-motion),rx(.55+motion)]))
                        tracks.append((k,'rotation',[rx(max(0,motion)),rx(max(0,-motion)),rx(max(0,motion))]))
                elif label == 'death':
                    tracks=[(s,'rotation',[rx(0),rx(-.35),rx(0)])]
                    tracks += [(p,'translation',[(0,.84,0),(0,.48,0),(0,.2,0)]),
                               (p,'rotation',[rx(0),rx(-.65),rx(-1.5)])]
                elif label in ('aim','shoot','reload','melee','hurt','interact'):
                    if label=='aim':
                        tracks=[(s,'rotation',[rx(0),rx(.014),rx(0)]),
                                (arms[1][0],'rotation',[rx(-.1),rx(-.12),rx(-.1)])]
                    if label=='reload':
                        tracks.append((arms[1][0],'rotation',[rx(0),rx(1.18),rx(0)]))
                    if label=='melee':
                        tracks.append((arms[0][0],'rotation',[rx(0),rx(-1.3),rx(.85),rx(0)]))
                    motion={'aim':-.014,'shoot':-.42,'reload':.8,'melee':-1.0,'hurt':-.35,'interact':.5}[label]
                    tracks += [(arms[0][1],'rotation',[rx(0),rx(motion),rx(0)])]
                elif label == 'idle':
                    tracks += [(h,'rotation',[rx(0),rx(.105),rx(0)])]
                    for arm,fore in arms:
                        tracks.append((arm,'rotation',[rx(.63),rx(.70),rx(.63)]))
            clip(label,tracks,sec)
    if animations:g['animations']=animations
    g['buffers']=[dict(byteLength=len(data))]
    js=json.dumps(g,separators=(',',':')).encode();js+=b' '*(-len(js)%4);data.extend(bytes(-len(data)%4))
    (out/(name+'.glb')).write_bytes(struct.pack('<4sIII4s',b'glTF',2,28+len(js)+len(data),len(js),b'JSON')+js+struct.pack('<I4s',len(data),b'BIN\0')+data)
    if clay:
        write_bbmodel(name,nodes,editor_meshes,editor_clips)
    if name=='crate':
        g['buffers'][0]['uri']='data:application/octet-stream;base64,'+base64.b64encode(data).decode()
        (out/'crate.gltf').write_text(json.dumps(g))
        g['images']=[dict(uri='not_found.png')]
        (out/'missing.gltf').write_text(json.dumps(g))
def write_bbmodel(name,nodes,meshes,clips):
    def guid(label):
        return str(uuid.uuid5(uuid.NAMESPACE_URL,'GameLL/clay/'+str(label)))
    elements=[]; textures=[]; groups=[]
    def walk(i,parent):
        n=nodes[i]
        absolute=[parent[k]+16*n['translation'][k] for k in range(3)]
        if i in meshes:
            verts,tris,hex_color=meshes[i]
            rgb=bytes.fromhex(hex_color)
            png_data=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',16,16,8,2,0,0,0))+chunk(b'IDAT',zlib.compress((b'\0'+rgb*16)*16))+chunk(b'IEND',b'')
            texture=len(textures)
            textures.append(dict(name=hex_color+'.png',id=str(texture),uuid=guid('texture'+str(i)),
                                 source='data:image/png;base64,'+base64.b64encode(png_data).decode(),
                                 width=16,height=16,uv_width=16,uv_height=16,mode='bitmap'))
            faces={}
            for face,tri in enumerate(tris):
                keys=[str(k) for k in tri]
                faces[str(face)]=dict(vertices=keys,uv=dict(zip(keys,[(2,2),(14,2),(8,14)])),texture=texture)
            elements.append(dict(name=n['name'],type='mesh',uuid=guid(i),origin=absolute,rotation=[0,0,0],
                                 vertices={str(k):[16*v for v in xyz] for k,xyz in enumerate(verts)},faces=faces))
            return guid(i)
        groups.append(dict(name=n['name'],uuid=guid(i),origin=absolute,rotation=[0,0,0],export=True))
        return dict(uuid=guid(i),isOpen=True,children=[walk(c,absolute) for c in n.get('children',[])])
    tree=[walk(0,[0,0,0])]
    animations=[]
    for label,tracks,duration in clips:
        animators={}
        for node,path,values in tracks:
            a=animators.setdefault(guid(node),dict(name=nodes[node]['name'],type='bone',keyframes=[]))
            for k,v in enumerate(values):
                if path=='rotation':
                    transform=[math.degrees(2*math.atan2(v[0],v[3])),0,0]
                    channel='rotation'
                else:
                    transform=[16*(v[j]-nodes[node]['translation'][j]) for j in range(3)]
                    channel='position'
                a['keyframes'].append(dict(channel=channel,time=duration*k/(len(values)-1),interpolation='linear',
                     uuid=guid(f'{label}/{node}/{channel}/{k}'),data_points=[dict(zip('xyz',map(str,transform)))]))
        animations.append(dict(name=label,uuid=guid(label),length=duration,snapping=30,
                      loop='loop' if label in ['idle','walk','run','aim','crouch','crouch_walk'] else 'hold',animators=animators))
    model=dict(meta=dict(format_version='5.0',model_format='free',box_uv=False),name='GameLL Clay',
               resolution=dict(width=16,height=16),elements=elements,groups=groups,outliner=tree,
               textures=textures,animations=animations)
    (out/(name+'.bbmodel')).write_text(json.dumps(model,indent=2)+'\n',encoding='utf-8')

for name in sys.argv[1:] or ['agent','crate','skin','pistol','rifle','clay']:
    generate(name)

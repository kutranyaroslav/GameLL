"""Generate original GameLL fixtures with only the Python standard library."""
import json, struct, zlib, math, base64
from pathlib import Path
out=Path(__file__).resolve().parents[1]/'Assets/Models'
out.mkdir(parents=True,exist_ok=True)
def chunk(tag,b):
    return struct.pack('>I',len(b))+tag+b+struct.pack('>I',zlib.crc32(tag+b))
png=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',4,4,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(b''.join(b'\0'+bytes([v,v,v])*4 for v in [255,230,215,200])))+chunk(b'IEND',b'')
def generate(name):
    data=bytearray()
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
        i=len(nodes);nodes.append(dict(name=label,translation=t))
        if parent is not None:nodes[parent].setdefault('children',[]).append(i)
        return i
    def box(parent,t,size,color,skin=False):
        i=node('part'+str(len(meshes)),parent,t)
        verts=[(x*size[0]/2,y*size[1]/2+(0.5 if skin else 0),z*size[2]/2) for z in (-1,1) for y in (-1,1) for x in (-1,1)]
        faces=[[4,5,7,6],[1,0,2,3],[0,4,6,2],[5,1,3,7],[6,7,3,2],[0,1,5,4]]
        vs=[verts[k] for f in faces for k in f]
        attrs=dict(POSITION=add(vs),TEXCOORD_0=add([(0,1),(1,1),(1,0),(0,0)]*6))
        if skin:
            attrs.update(JOINTS_0=add([(0,int(y),0,0) for x,y,z in vs],'H'),WEIGHTS_0=add([(1-.9*y,.9*y,0,0) for x,y,z in vs]))
            nodes[i]['skin']=0
        nodes[i]['mesh']=len(meshes)
        meshes.append(dict(primitives=[dict(attributes=attrs,indices=add([(k*4+j,) for k in range(6) for j in [0,1,2,0,2,3]],'H'),material=len(mats))]))
        mats.append(dict(pbrMetallicRoughness=dict(baseColorTexture=dict(index=0),baseColorFactor=[v/255 for v in bytes.fromhex(color)]+[1],metallicFactor=0)))
    def clip(label,tracks,duration=1):
        a=dict(name=label,channels=[],samplers=[])
        for target,path,values in tracks:
            a['channels'].append(dict(target=dict(node=target,path=path),sampler=len(a['samplers'])))
            a['samplers'].append(dict(input=add([(duration*i/(len(values)-1),) for i in range(len(values))]),output=add(values)))
        animations.append(a)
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
        legs=[]
        for side,x in [('r',-.16),('l',.16)]:
            thigh=node('thigh_'+side,p,(x,0,0));legs.append(thigh)
            shin=node('shin_'+side,thigh,(0,-.38,0));foot=node('foot_'+side,shin,(0,-.38,0))
            box(thigh,(0,-.18,0),(.21,.41,.26),'35475e');box(shin,(0,-.18,0),(.2,.37,.24),'202636');box(foot,(0,0,.06),(.23,.16,.36),'151827')
            arm=node('upper_arm_'+side,node('clavicle_'+side,c),(x*2,.07,0));box(arm,(0,-.06,.13),(.15,.21,.34),'ac352e')
            fore=node('forearm_'+side,arm,(0,-.09,.29));box(fore,(-x*.5,0,.13),(.2,.15,.3),'353743')
            hand=node('hand_'+side,fore,(-x,0,.28));box(hand,(0,0,0),(.16,.16,.17),'e7af8e')
            if side=='r':node('weapon_socket',hand,(0,.06,.04))
        for label,amp,sec in [('idle',.035,2),('walk',.45,1),('run',.75,.6),('aim',.01,1),('shoot',-.19,.18),('reload',.5,1),('melee',.55,.5),('hurt',-.45,.45),('death',1.45,1),('interact',.35,.8)]:
            tracks=[(s,'rotation',[rx(0),rx(amp if label not in ('walk','run') else .09),rx(amp if label=='death' else 0)])]
            if label in ('walk','run'):
                for j,k in enumerate(legs):
                    v=amp*(-1)**j;tracks.append((k,'rotation',[rx(-v),rx(v),rx(-v)]))
            clip(label,tracks,sec)
    if animations:g['animations']=animations
    g['buffers']=[dict(byteLength=len(data))]
    js=json.dumps(g,separators=(',',':')).encode();js+=b' '*(-len(js)%4);data.extend(bytes(-len(data)%4))
    (out/(name+'.glb')).write_bytes(struct.pack('<4sIII4s',b'glTF',2,28+len(js)+len(data),len(js),b'JSON')+js+struct.pack('<I4s',len(data),b'BIN\0')+data)
    if name=='crate':
        g['buffers'][0]['uri']='data:application/octet-stream;base64,'+base64.b64encode(data).decode()
        (out/'crate.gltf').write_text(json.dumps(g))
        g['images']=[dict(uri='not_found.png')]
        (out/'missing.gltf').write_text(json.dumps(g))
for name in ['agent','crate','skin','pistol','rifle']:generate(name)

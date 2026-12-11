import re, json, struct, math, io, sys
from PIL import Image
SRC=sys.argv[1]; DST=sys.argv[2]; ANG=float(sys.argv[3])  # degrees, clockwise on screen
d=open(SRC,'rb').read()
assert d[:4]==b'ampf' and d[24:28]==b'ptch' and d[32:36]==b'mx@c'
mx=d[32:]
hdr,dlst_off=struct.unpack('>I',mx[4:8])[0],struct.unpack('>I',mx[12:16])[0]
dl=mx[dlst_off:]; assert dl[:4]==b'dlst'
# parse directory
entries=[]; pos=8
while pos<len(dl):
    tag,sz=dl[pos:pos+4],struct.unpack('>I',dl[pos+4:pos+8])[0]; assert tag==b'dire'
    body=dl[pos+8:pos+sz]; f={}; q=0
    while q<len(body):
        t,l=body[q:q+4].decode(),struct.unpack('>I',body[q+4:q+8])[0]; f[t]=body[q+8:q+l]; q+=l
    entries.append(f); pos+=sz
blobs=[]
for f in entries:
    of,sz=struct.unpack('>I',f['of32'])[0],struct.unpack('>I',f['sz32'])[0]
    blobs.append(mx[of:of+sz])
names=[f['fnam'].rstrip(b'\0').decode() for f in entries]
print(names)
# --- patch JSON
js=blobs[0].rstrip(b'\0').decode('utf-8')
p=json.loads(js); pt=p['patcher']
boxes={b['box']['id']:b['box'] for b in pt['boxes']}
circ=boxes['obj-16']['presentation_rect']; cx,cy=circ[0]+circ[2]/2,circ[1]+circ[3]/2
th=math.radians(ANG); c,s=math.cos(th),math.sin(th)
moved=0
for bx in pt['boxes']:
    bx=bx['box']
    if not bx.get('presentation') or bx['id']=='obj-16': continue
    if bx['maxclass']=='textbutton' or (bx['maxclass']=='pictctrl'):
        x,y,w,h=bx['presentation_rect']; mx_,my_=x+w/2-cx,y+h/2-cy
        nx,ny=cx+mx_*c-my_*s, cy+mx_*s+my_*c
        if ANG: bx['presentation_rect']=[round(nx-w/2,3),round(ny-h/2,3),w,h]; moved+=1
print('moved',moved,'center',cx,cy)
orig=json.loads(js)['patcher']['boxes']; ob={b['box']['id']:b['box'] for b in orig}
newtxt=js
pat=re.compile(r'"presentation_rect"\s*:\s*\[[^\]]*\]')
# box text spans: split on '"box" :' occurrences in order
for m in list(pat.finditer(js)):
    vals=json.loads(m.group().split(':',1)[1])
    hits=[k for k,v in ob.items() if v.get('presentation_rect')==vals]
    assert len(hits)==1,(vals,hits)
    nb=boxes[hits[0]]['presentation_rect']
    if nb!=vals:
        assert newtxt.count(m.group())==1
        newtxt=newtxt.replace(m.group(),'"presentation_rect" : [ '+', '.join(repr(float(x)) for x in nb)+' ]')
newjs=newtxt.encode('utf-8')+b'\0'
assert json.loads(newtxt)==p
blobs[0]=newjs
# --- rotate background frames
k=names.index('NegHarCircle.png')
im=Image.open(io.BytesIO(blobs[k])).convert('RGBA')
n=boxes['obj-16']['frames']; fw=im.width//n
out=Image.new('RGBA',im.size,(0,0,0,0))
for i in (range(n) if ANG else []):
    fr=im.crop((i*fw,0,(i+1)*fw,im.height))
    big=fr.resize((fw*4,im.height*4),Image.LANCZOS).convert('RGBa')
    big=big.rotate(-ANG,resample=Image.BICUBIC,center=(big.width/2,big.height/2))
    fr2=big.convert('RGBA').resize((fw,im.height),Image.LANCZOS)
    out.paste(fr2,(i*fw,0))
if ANG: b=io.BytesIO(); out.save(b,'PNG',optimize=True)
if ANG: blobs[k]=b.getvalue(); out.save("NegHarCircle_rotated.png")
# --- rebuild
data=b''; off=hdr; newdl=b''
for f,bl in zip(entries,blobs):
    f['of32']=struct.pack('>I',off); f['sz32']=struct.pack('>I',len(bl))
    data+=bl; off+=len(bl)
    body=b''.join(t.encode()+struct.pack('>I',len(v)+8)+v for t,v in f.items())
    newdl+=b'dire'+struct.pack('>I',len(body)+8)+body
newdl=b'dlst'+struct.pack('>I',len(newdl)+8)+newdl
newmx=mx[:12]+struct.pack('>I',hdr+len(data))+data+newdl
open(DST,'wb').write(d[:28]+struct.pack('<I',len(newmx))+newmx)
print('wrote',len(d),'->',hdr and len(newmx)+32)

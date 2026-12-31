# Makes the light Quest versions of the PC mod's models and pictures. Run on the PC mod's art folder:
#   python3 assets.py <art folder> <folder with f_*.png, g_*.png, p_*.png> <folder with the pictures of wear.py>
#   python3 assets.py <art folder> -      only the models, not the pictures
import sys,struct,math,os,re
import numpy as np
from PIL import Image
ART,PNG=sys.argv[1],sys.argv[2]; OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','src')
def parse(p):
    L=[];cur=None
    for l in open(p,encoding='utf8'):
        l=l.strip()
        if not l or l[0]=='#': continue
        a=l.split()
        if a[0]=='pet':
            f=l[4:].split('|'); cur=dict(id=f[0],name=f[1],moves=f[2],price=int(f[3]),need=int(f[4]),piv={},parts=[]); L.append(cur)
        elif a[0]=='p': cur['piv'][a[1]]=[float(x) for x in a[2:5]]
        elif a[0]=='like':
            m={int(x.split('>')[0],16):int(x.split('>')[1],16) for x in a[2:]}; b=next(x for x in L if x['id']==a[1])
            cur['piv']=b['piv']; cur['parts']=[q[:-1]+(m.get(q[-1],q[-1]),) for q in b['parts']]
        else:
            v=[float(x) for x in a[2:11]]; c=int(a[11],16); cur['parts'].append((a[0][0],a[1][0],v,c))
            if len(a[0])>1:
                w=v[:]; w[0]=-w[0]; w[7]=-w[7]; w[8]=-w[8]; cur['parts'].append((a[0][0],{'r':'l','1':'2','2':'1'}.get(a[1][0],a[1][0]),w,c))
    return L
def cols(p):
    l=[]
    for q in p['parts']:
        if q[-1] not in l: l.append(q[-1])
    return l
pets=parse(ART+'/pets.txt'); frost=parse(ART+'/frost.txt')[0]; mountain=parse(ART+'/mountain.txt')[0]; beasts=parse(ART+'/beasts.txt'); rebels=parse(ART+'/rebels.txt')
def simple(i,parts): return dict(id=i,name=i,moves='walk',price=0,need=0,piv={},parts=parts)
extra=[simple('spike',[('c','b',[0,2.1,0,.75,2.4,.75,0,0,0],0xC6E8F8),('c','b',[.8,1.1,.3,.45,1.4,.45,8,0,-20],0xF4FBFF),('c','b',[-.7,1,-.4,.45,1.3,.45,-10,0,22],0x35F2FF)]),
       simple('icicle',[('c','b',[0,0,0,.8,3,.8,0,0,0],0xC6E8F8)]),simple('snowball',[('s','b',[0,0,0,1.7,1.7,1.7,0,0,0],0xF4FBFF)]),simple('shard',[('b','b',[0,0,0,.5,.5,.5,0,0,0],0xC6E8F8)]),
       simple('fog',[('s','b',[0,0,0,.5,.5,.5,0,0,0],0xF4FBFF)]),simple('beam',[('b','b',[0,0,.5,.5,.5,.5,0,0,0],0x73F7FF)]),simple('mark',[('b','b',[0,0,0,1.8,.03,1.8,0,0,0],0x35F2FF)]),
       simple('barback',[('b','b',[0,0,0,5.2,.42,.05,0,0,0],0x141824)]),simple('barfill',[('b','b',[5,0,0,5,.26,.05,0,0,0],0x35F2FF)]),
       simple('root',[('c','b',[0,2.4,0,.6,2.8,.6,0,0,0],0x6B4A2E),('c','b',[.9,1.5,.3,.45,1.9,.45,8,0,-26],0x7D5836),('c','b',[-.8,1.3,-.4,.42,1.7,.42,-10,0,28],0x59391F),('c','b',[.1,1.2,-.9,.4,1.5,.4,-30,0,0],0x7D5836),('s','b',[.35,.4,.5,.5,.35,.5,0,0,0],0x4E8B3A)]),
       simple('boulder',[('b','b',[0,0,0,1.9,1.9,1.9,0,0,0],0x7D7F86),('b','b',[.3,.2,.1,1.7,1.7,1.7,20,30,40],0x6A6C74),('b','b',[-.2,-.3,.2,1.75,1.75,1.75,-30,10,50],0x90929A),('s','b',[0,-1.7,0,1.5,.5,1.4,0,0,0],0x4E8B3A)]),
       simple('bark',[('b','b',[0,0,0,.5,.5,.5,0,0,0],0x6B4A2E)]),simple('dust',[('s','b',[0,0,0,.5,.5,.5,0,0,0],0xB8A985)]),simple('sapmark',[('b','b',[0,0,0,2.8,.03,2.8,0,0,0],0xFFB52E)]),
       simple('greenfill',[('b','b',[5,0,0,5,.26,.05,0,0,0],0x6FB04E)]),simple('thorn',[('c','b',[0,3,0,.55,3.4,.55,0,0,0],0x7D5836)])]
PAINT=[0xD63C3A,0x306CD6,0xF2C230,0x3FB868,0xF28A2E,0xA85CE0,0x35C4D8,0xF06AA8]      # red, blue, and the colours without a team
B=lambda *v:('b','b',list(v[:9]) if len(v)>9 else list(v[:6])+[0,0,0],v[-1]); P_=lambda *v:('s','b',list(v[:6])+[0,0,0],v[-1])
for i,c in enumerate(PAINT):
    extra.append(simple('gun%d'%i,[B(0,.045,.06,.022,.032,.12,0x2B3142),B(0,.055,.29,.012,.012,.13,0x8A94A6),B(0,.055,.41,.016,.016,.02,c),B(0,-.03,.02,.016,.05,.022,0x1C2130),B(0,-.02,.14,.014,.04,.016,0x1C2130),
        B(0,.03,-.13,.028,.028,.085,0xC6CDD8),B(0,.125,.09,.036,.036,.06,c),B(0,.085,.09,.014,.012,.016,0x1C2130)]))
for i,c in enumerate(PAINT): extra.append(simple('pellet%d'%i,[P_(0,0,0,.0375,.0375,.0375,c)]))
for i,c in enumerate(PAINT): extra.append(simple('blot%d'%i,[P_(0,0,0,.24,.24,.012,c),P_(.2,.12,0,.11,.09,.01,c),P_(-.19,.08,0,.1,.13,.01,c),P_(.05,-.24,0,.08,.12,.01,c),P_(-.13,-.2,0,.09,.07,.01,c),P_(.3,-.1,0,.05,.05,.009,c)]))
for nm,c,k in(('flagred',0xD63C3A,0xB92F2E),('flagblue',0x306CD6,0x2659B5)):
    extra.append(simple(nm,[B(0,1.35,0,.035,1.35,.035,0xE8EAF0),P_(0,2.76,0,.08,.08,.08,0xFFC83D)]+[B(.17+.26*j,2.25-.01*j,.05*math.sin(j*1.3),.135,.42-.02*j,.012,0,math.cos(j*1.3)*-14,0,c if j%2==0 else k) for j in range(5)]))
extra.append(simple('ball',[P_(0,0,0,.13,.13,.13,0xE07A2C),P_(0,0,0,.132,.132,.006,0x2A1A12),P_(0,0,0,.006,.132,.132,0x2A1A12),P_(0,0,0,.132,.006,.132,0x2A1A12)]))
for nm,c in(('hoopgreen',0x35E05A),('hoopblue',0x4C8DFF),('hooporange',0xFF9A2E)):
    extra.append(simple(nm,[B(math.sin(a)*.95,math.cos(a)*.95,0,.27,.035,.035,0,0,-math.degrees(a),c) for a in [2*math.pi*j/12 for j in range(12)]]))
extra.append(simple('column',[B(0,20,0,.25,20,.25,0x35E05A)]))
extra.append(simple('lightred',[B(0,6,0,.12,6,.12,0xFF5A55)])); extra.append(simple('lightblue',[B(0,6,0,.12,6,.12,0x5A9BFF)]))
# the paint guns you can buy: the same boxes as in Paintball.cs
GUNS={'pistol':[(0,.04,.05,.016,.028,.07,0x2B3142),(0,.055,.15,.011,.011,.05,0x8A94A6),(0,-.03,0,.014,.045,.02,0x1C2130),(0,.075,.02,.012,.008,.04,0xC6CDD8)],
 'shotgun':[(0,.045,.08,.026,.034,.14,0x6B4A2E),(.012,.06,.36,.011,.011,.16,0x8A94A6),(-.012,.06,.36,.011,.011,.16,0x8A94A6),(0,.02,.26,.022,.018,.06,0x2B3142),(0,-.03,0,.016,.05,.022,0x1C2130),(0,.03,-.16,.024,.03,.09,0x59391F)],
 'rifle':[(0,.045,.08,.022,.032,.16,0x2B3142),(0,.055,.36,.01,.01,.14,0x8A94A6),(0,-.04,.12,.014,.055,.024,0x1C2130),(0,-.03,0,.016,.05,.022,0x1C2130),(0,.035,-.17,.02,.026,.1,0x2B3142),(0,.045,.27,.02,.022,.07,0x3A4254)],
 'sniper':[(0,.045,.1,.02,.03,.2,0x3A4254),(0,.055,.55,.008,.008,.28,0x8A94A6),(0,.1,.1,.013,.013,.09,0x1C2130),(0,.078,.04,.006,.012,.008,0x1C2130),(0,.078,.16,.006,.012,.008,0x1C2130),(0,-.03,0,.016,.05,.022,0x1C2130),(0,.03,-.2,.022,.032,.12,0x3A4254),(0,.055,.84,.014,.014,.03,0x1C2130)]}
for nm,boxes in GUNS.items(): extra.append(simple(nm,[B(*v) for v in boxes]))
extra+=beasts+rebels
with open(OUT+'/models.inc','w') as o:
    o.write('// Made by tools/assets.py\n')
    allm=pets+[frost,mountain]+extra
    def arr(v): return ', '.join('%gf'%x if '.' in '%g'%x or 'e' in '%g'%x else '%g.f'%x for x in v)
    for i,p in enumerate(allm):
        c=cols(p)
        o.write('static const Part parts_%d[] = {\n'%i+''.join("    { '%s', '%s', { %s }, %d },\n"%(q[0],q[1],arr(q[2]),c.index(q[3])) for q in p['parts'])+'};\n')
        o.write('static const uint32_t colours_%d[] = { %s };\n'%(i,', '.join('0x%06X'%x for x in c)))
        o.write('static const Pivot pivots_%d[] = { %s{ 0, { 0, 0, 0 } } };\n'%(i,''.join("{ '%s', { %s } }, "%(k,arr(v)) for k,v in p['piv'].items())))
    o.write('const Model models[] = {\n'+''.join('    { "%s", "%s", \'%s\', %d, %d, parts_%d, %d, colours_%d, %d, pivots_%d, %s },\n'%(p['id'],p['name'],p['moves'][0],p['price'],p['need'],i,len(p['parts']),i,len(cols(p)),i,'T_SKIN' if p is frost else '-1') for i,p in enumerate(allm))+'};\n')
open(OUT+'/models_list.h','w').write('// Made by tools/assets.py\nenum { PETS = %d, M_FROST = PETS, M_MOUNTAIN, '%len(pets)+', '.join('M_'+e['id'].upper() for e in extra)+' };\n')
if PNG=='-': print(len(allm),'models'); sys.exit()
# ---- the smooth body, with far fewer corners ----
d=open(ART+'/frost.mesh','rb').read(); n=struct.unpack_from('<i',d)[0]; o=4; body={}
for _ in range(n):
    g,v,t=struct.unpack_from('<iii',d,o); o+=12
    V=np.frombuffer(d,'<i2',v*3,o).reshape(-1,3)*(16/32767); o+=v*6; N=np.frombuffer(d,'i1',v*3,o).reshape(-1,3)/127; o+=v*3
    U=np.frombuffer(d,'<u2',v*2,o).reshape(-1,2)/65535; o+=v*4; T=np.frombuffer(d,'<u2',t*3,o).reshape(-1,3).astype(int); o+=t*6; body[chr(g)]=(V,N,U,T)
def lighter(g,V,N,U,T):
    cell=np.where((V[:,1]>.9)&(V[:,2]>.6),.14,.3)[:,None] if g=='h' else np.full((len(V),1),.3)
    k=np.concatenate([np.floor(V/cell+.5),np.round(cell*100)],1).astype(int); u,inv=np.unique(k,axis=0,return_inverse=True); inv=inv.ravel()
    P=np.stack([np.bincount(inv,V[:,i],len(u))/np.bincount(inv,minlength=len(u)) for i in range(3)],1)
    # one corner for each side of a seam in the picture
    lab=np.zeros(len(V),int); order=np.argsort(inv,kind='stable'); start=np.searchsorted(inv[order],np.arange(len(u)+1)); out=[];outu=[];outn=[]
    for c in range(len(u)):
        ids=order[start[c]:start[c+1]]; groups=[]
        for i in ids:
            for q in groups:
                if np.abs(U[q[0]]-U[i]).max()<.06: q.append(i); break
            else: groups.append([i])
        for q in groups: lab[q]=len(out); out.append(P[c]); outu.append(U[q].mean(0)); outn.append(N[ids].mean(0))
    t=lab[T]; cl=inv[T]; keep=(cl[:,0]!=cl[:,1])&(cl[:,1]!=cl[:,2])&(cl[:,0]!=cl[:,2]); t=t[keep]; t=t[np.unique(np.sort(t,1),axis=0,return_index=True)[1]]
    out=np.array(out);outu=np.array(outu);outn=np.array(outn); outn/=np.linalg.norm(outn,axis=1)[:,None]+1e-9
    fn=np.cross(out[t[:,1]]-out[t[:,0]],out[t[:,2]]-out[t[:,0]]); bad=(fn*outn[t].sum(1)).sum(1)<0; t[bad]=t[bad][:,[0,2,1]]
    return out,outn,outu,t
light={g:lighter(g,*b) for g,b in body.items()}
with open(OUT+'/frost.bin','wb') as o:
    o.write(struct.pack('<i',len(light)))
    for g,(V,N,U,T) in light.items():
        o.write(struct.pack('<iii',ord(g),len(V),len(T))+(np.clip(V/16,-1,1)*32767).astype('<i2').tobytes()+(np.clip(N,-1,1)*127).astype('i1').tobytes()+(np.clip(U,0,1)*65535).astype('<u2').tobytes()+T.astype('<u2').tobytes())
        print(g,len(V),len(T))
# ---- pictures: 256 colours each, bottom row first ----
def pic(im,w,h):
    q=im.convert('RGB').resize((w,h),Image.LANCZOS).quantize(256,method=Image.MEDIANCUT,dither=Image.FLOYDSTEINBERG); p=(q.getpalette()+[0]*768)[:768]
    return struct.pack('<iii',w,h,1)+bytes(p)+np.flipud(np.array(q)).astype('u1').tobytes()
def glow(im,w,h):                                                # only how bright: white with this alpha
    return struct.pack('<iii',w,h,2)+b'\xff'*768+np.flipud(np.array(im.convert('RGBA').getchannel('A').resize((w,h),Image.LANCZOS))).astype('u1').tobytes()
I=lambda f:Image.open(f)
WEAR=sys.argv[3]; Wl=[l.split('|') for l in open(WEAR+'/wear.txt') if l[0]!='#' and '|' in l]
def glowpic(a,w,h):                                              # colours, and how much each of them glows, for the shop's blades
    q=I(a).convert('RGB').resize((w,h),Image.LANCZOS).quantize(256,method=Image.MEDIANCUT,dither=Image.FLOYDSTEINBERG); p=(q.getpalette()+[0]*768)[:768]
    return struct.pack('<iii',w,h,1)+bytes(p)+np.flipud(np.array(q)).astype('u1').tobytes()
P=[('SKIN',pic(I(PNG+'/f_skin.png'),512,128)),('SKINGLOW',glow(I(PNG+'/f_skin_glow.png'),128,32)),('FLESH',pic(I(PNG+'/f_flesh.png'),1024,1024)),('FLESHGLOW',glow(I(PNG+'/f_fleshglow.png'),256,256)),
   ('GYMFLOOR',pic(I(PNG+'/g_floor.png'),512,336)),('GYMWALL',pic(I(PNG+'/g_wall.png'),256,128)),('GRASS',pic(I(PNG+'/p_ground.png'),512,336)),('FENCE',pic(I(PNG+'/p_fence.png'),512,64)),('WOOD',pic(I(PNG+'/p_wood.png'),128,64)),('CRATE',pic(I(PNG+'/p_crate.png'),64,64)),
   ('FOXHANDLE',pic(I(ART+'/fox_both_handle.jpg'),512,512)),('FOXGRIP',pic(I(ART+'/fox_both_grip.jpg'),512,512))]
for a in Wl: P.append((('B_' if a[0]=='blade' else 'C_')+a[1].upper(),glowpic(WEAR+'/'+('b_' if a[0]=='blade' else 'c_')+a[1]+'.jpg',*((128,128) if a[0]=='blade' else (512,512)))))
# the reward capes came later: they have to stay at the very end
R_=[x for x in P if x[0] in('C_TM','C_SCOUT')]; P=[x for x in P if x not in R_]
P+=[('PHILHANDLE',pic(I(ART+'/philosopher_handle.jpg'),512,512)),('PHILGRIP',pic(I(ART+'/philosopher_grip.jpg'),512,512))]      # new ones at the end
P+=R_
P+=[('MILLIONHANDLE',pic(I(ART+'/million_handle.jpg'),512,512)),('MILLIONGRIP',pic(I(ART+'/million_grip.jpg'),512,512))]
open(OUT+'/wear.inc','w').write('// Made by tools/assets.py from wear.txt\n'+''.join('    { %d, "%s", "%s", %s, 0x%s, %sf, %sf, T_%s },\n'%(a[0]=='cape',a[1],a[2],a[3],a[4],float(a[5]),float(a[6]),('B_' if a[0]=='blade' else 'C_')+a[1].upper()) for a in Wl))
with open(OUT+'/pictures.bin','wb') as o:
    for _,b in P: o.write(b)
open(OUT+'/pictures.h','w').write('// Made by tools/assets.py\nenum { '+', '.join('T_'+k for k,_ in P)+', PICTURES };\n')
print(os.path.getsize(OUT+'/pictures.bin'),os.path.getsize(OUT+'/frost.bin'),len(pets),'pets',len(frost['parts']))

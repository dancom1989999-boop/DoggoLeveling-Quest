# The one picture of the menu: letters, icons, faces of the bosses, pets, blades, capes .. and where each is on it.
#   python3 boardart.py <folder with fonts (.ttf) and icons (svg)> <quest/src> <art folder of the PC mod>
# Fonts: Fira Sans and Grenze (SIL Open Font License). Icons: Font Awesome Free (CC BY 4.0). Pictures: the mod's own models, in tools/board.
import sys,os,io,struct,subprocess,re,json
import numpy as np
from PIL import Image,ImageDraw,ImageFont
from scipy import ndimage as nd
from rectpack import newPacker,PackingMode,MaxRectsBssf,SORT_AREA
import uharfbuzz as hb
SRC,QUEST,PC=sys.argv[1:4]; HERE=os.path.dirname(os.path.abspath(__file__)); W=2048; H=2304; PAD=3
L1=[c for c in list(range(32,127))+list(range(161,256)) if c not in(173,)]+[0x152,0x153,0x160,0x161,0x178,0x17D,0x17E,0x2013,0x2014,0x2018,0x2019,0x201C,0x201D,0x2022,0x2026,0x20AC,0xD7]
L1=sorted(set(L1)); ASCII=list(range(32,127))
FONTS=[('TEXT','fira-sans-latin-500.ttf',50,L1),('BOLD','fira-sans-latin-600.ttf',50,L1),('HEAD','grenze-latin-700.ttf',76,ASCII),('TINY','fira-sans-latin-500.ttf',36,ASCII)]
# name = the icon of Font Awesome
ICONS=dict(home='house-chimney',play='gamepad',boss='skull',maps='map-location-dot',shop='store',me='user',settings='gear',chat='comment-dots',close='xmark',check='check',lock='lock',star='star',paw='paw',clock='clock',people='user-group',crowd='users',trophy='trophy',heart='heart',again='rotate-right',get='cloud-arrow-down',warn='triangle-exclamation',info='circle-info',stop='stop',enter='door-open',leave='right-from-bracket',here='location-dot',bring='people-group',up='chevron-up',down='chevron-down',left='chevron-left',right='chevron-right',plus='plus',minus='minus',trash='trash',eye='eye',hide='eye-slash',bolt='bolt',fire='fire-flame-curved',ice='snowflake',gift='gift',rank='ranking-star',stats='chart-simple',tasks='list-check',scroll='scroll',fist='hand-fist',sack='sack-dollar',tags='tags',wind='wind',gas='gas-pump',hook='link',crown='crown',gem='gem',camp='campground',tree='tree',town='city',castle='chess-rook',night='cloud-moon',bird='dove',bug='bug',ball='basketball',football='futbol',volley='volleyball',bowling='bowling-ball',stairs='stairs',target='bullseye',flag='flag',finish='flag-checkered',splat='splotch',spray='spray-can',gun='gun',aim='crosshairs',bomb='bomb',volcano='volcano',ghost='ghost',dungeon='dungeon',run='person-running',sizes='up-right-and-down-left-from-center',watch='stopwatch',box='box-open',chute='parachute-box',village='house-chimney-window',arena='landmark-dome',shield='shield-halved',hat='hat-wizard',spark='wand-magic-sparkles',shirt='shirt',palette='palette',grip='grip',flask='flask',tools='screwdriver-wrench',message='message',keyboard='keyboard',delete='delete-left',send='paper-plane',bell='bell',screen='display',calendar='calendar-day',clover='clover',grad='graduation-cap',rocket='rocket',jump='angles-up',ruler='ruler-horizontal',hand='hand',swap='right-left',medal='medal',hammer='hammer',wrench='wrench',door='door-closed',car='gauge-high',book='book-open',mute='volume-xmark',sun='sun',cube='cubes',face='masks-theater',swords='hand-back-fist',ring='ring',potato='bomb',letters='font',id='id-card',skull2='skull-crossbones',feather='feather-pointed',dice='dice',arrow='arrow-right',pin='thumbtack',menu='bars',pc='desktop',vr='vr-cardboard')
OWN={'blade':'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 512 512"><path d="M448 32 480 64 192 372 140 320Z"/><path d="M128 332 180 384 160 404 108 352Z M96 364 148 416 70 494 18 442Z"/></svg>',
 'boomerang':'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 512 512"><path d="M60 40C90 30 130 40 160 60L300 190Q330 215 322 252L250 440C240 470 210 490 184 474 158 458 160 430 168 404L206 268 74 130C48 104 24 54 60 40Z" transform="translate(70,10)"/></svg>',
 'cape':'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 512 512"><path d="M176 40Q256 92 336 40L372 72Q440 250 470 430 420 470 372 446 316 486 256 456 196 486 140 446 92 470 42 430 72 250 140 72Z"/></svg>'}
def icon(svg,size=54,m=2):
    p=subprocess.run(['rsvg-convert','-a','-h',str((size-2*m)*4),'-w',str((size-2*m)*4)],input=svg.encode(),capture_output=True).stdout; im=Image.open(io.BytesIO(p)).convert('RGBA'); a=np.asarray(im)[...,3]; ys,xs=np.where(a>0); im=im.crop((xs.min(),ys.min(),xs.max()+1,ys.max()+1)); s=max(im.size); k=(size-2*m)/s; im=im.getchannel('A').resize((max(1,round(im.width*k)),max(1,round(im.height*k))),Image.LANCZOS)
    r=Image.new('L',(size,size)); r.paste(im,((size-im.width)//2,(size-im.height)//2)); return r
def pre(im,w,h):
    q=np.asarray(im.convert('RGBA')).astype(np.float32).copy(); q[...,:3]*=q[...,3:]/255; L=np.stack([np.asarray(Image.fromarray(q[...,k],'F').resize((w,h),Image.LANCZOS)) for k in range(4)],2); A=np.clip(L[...,3:],0,255); rgb=np.where(A>1,L[...,:3]*255/np.maximum(A,1),0); return np.dstack([np.clip(rgb,0,255),A]).astype(np.uint8)
def bleed(a):                                             # the colour goes on under what is see-through, or its edge turns dark
    al=a[...,3]>40
    if al.all() or not al.any(): return a
    i=nd.distance_transform_edt(~al,return_distances=False,return_indices=True); b=a.copy(); b[...,:3]=a[...,:3][tuple(i)]; return b
def white(l): l=np.asarray(l); return np.dstack([np.full(l.shape+(3,),255,np.uint8),l])
items={}; glyphs=[]                                       # name -> RGBA
for fi,(fname,file,em,chars) in enumerate(FONTS):
    f=ImageFont.truetype(os.path.join(SRC,'ttf',file),em,layout_engine=ImageFont.Layout.BASIC); big=ImageFont.truetype(os.path.join(SRC,'ttf',file),em*4,layout_engine=ImageFont.Layout.BASIC); cmap=set(hb.Face(open(os.path.join(SRC,'ttf',file),'rb').read()).unicodes); G=[]
    for c in chars:
        if c not in cmap: continue
        ch=chr(c); x0,y0,x1,y1=big.getbbox(ch,anchor='ls'); adv=big.getlength(ch)/4
        if x1<=x0 or y1<=y0: G.append((c,None,0,0,adv)); continue
        ax,ay=int(np.floor(x0/4))-1,int(np.floor(y0/4))-1; bx,by=int(np.ceil(x1/4))+1,int(np.ceil(y1/4))+1; im=Image.new('L',((bx-ax)*4,(by-ay)*4)); ImageDraw.Draw(im).text((-ax*4,-ay*4),ch,font=big,fill=255,anchor='ls'); im=im.resize((bx-ax,by-ay),Image.BOX); k='g%d_%d'%(fi,c); items[k]=white(im); G.append((c,k,ax,ay,adv))
    asc,desc=big.getmetrics(); glyphs.append((fname,em,asc/4,desc/4,G))
kern=[]
for fname,file,em,chars in FONTS:
    face=hb.Face(open(os.path.join(SRC,'ttf',file),'rb').read()); font=hb.Font(face); up=face.upem; single={}; T=np.zeros((95,95),np.int8)
    def adv(s): b=hb.Buffer(); b.add_str(s); b.guess_segment_properties(); hb.shape(font,b,{'liga':False,'kern':True,'calt':False}); return sum(p.x_advance for p in b.glyph_positions)
    one=[adv(chr(c)) for c in range(32,127)]
    for a in range(95):
        for b in range(95): T[a,b]=np.clip(round((adv(chr(a+32)+chr(b+32))-one[a]-one[b])/up*256),-127,127)
    kern.append(T)
# shapes: a disc for all round corners, a soft one for the shadow, and one full piece
def disc(n,soft): y,x=np.mgrid[0:n,0:n]+.5-n/2; r=np.hypot(x,y); return np.clip((n/2-2-r)/soft+.5,0,1)
items['disc']=white((disc(100,1)*255).astype(np.uint8)); y,x=np.mgrid[0:64,0:64]+.5-32; items['soft']=white((np.clip(1-np.hypot(x,y)/31,0,1)**1.7*255).astype(np.uint8)); items['full']=white(np.full((12,12),255,np.uint8))
for n,i in ICONS.items(): items['i_'+n]=white(icon(open(os.path.join(SRC,'svg',i+'.svg')).read()))
for n,s in OWN.items(): items['i_'+n]=white(icon(s))
# the coin: brass, with a paw
c=np.zeros((60,60,4),np.uint8); d=[(disc(60,1),(196,140,40)),(np.pad(disc(50,1),5),(240,190,84)),(np.pad(disc(42,1),9),(222,168,62))]; q=np.zeros((60,60,3)); al=np.zeros((60,60))
for m,col in d: q=q*(1-m[...,None])+np.array(col)*m[...,None]; al=np.maximum(al,m)
m=np.asarray(icon(open(os.path.join(SRC,'svg','paw.svg')).read(),30,1)).astype(float)/255; m=np.pad(m,15); q=q*(1-m[...,None])+np.array((120,78,16))*m[...,None]; items['coin']=np.dstack([q,al*255]).astype(np.uint8)
BOSS='frost mountain monkey roc wyrm spider kraken dragon golem samurai ripper jack rusk beast attack jaw colossal rod ymir founder'.split()
B=os.path.join(HERE,'board'); 
def pic(n,f,w,h): items[n]=bleed(pre(Image.open(f),w,h))
for n in BOSS: pic('boss_'+n,B+'/%s.png'%n,208,208)
for f in sorted(os.listdir(B)):
    n=f[:-4]
    if n in BOSS or not f.endswith('.png'): continue
    if n.startswith('skin_'): pic(n,B+'/'+f,40,40)
    elif n.startswith('map_'): pic(n,B+'/'+f,288,162)
    elif n.startswith('blade_'): im=Image.open(B+'/'+f); pic(n,B+'/'+f,184,max(8,round(im.height*184/im.width)))
    else: s=88 if n.startswith(('hat_','gun_','item_')) else 104; pic(n,B+'/'+f,s,s)
def pak(p):
    b=open(p,'rb').read(); n=struct.unpack_from('<i',b,0)[0]; o=4; R={}
    for i in range(n):
        l=s=0
        while 1:
            c=b[o]; o+=1; l|=(c&127)<<s; s+=7
            if c<128: break
        name=b[o:o+l].decode(); o+=l; k=struct.unpack_from('<i',b,o)[0]; o+=4; R[name]=b[o:o+k]; o+=k
    return R
A=pak(PC+'/menu.pak'); A.update(pak(PC+'/wear.pak'))
for n,b in A.items():
    if n.startswith('pet_'): items[n]=bleed(pre(Image.open(io.BytesIO(b)),104,104))
    elif n.startswith('c_'): im=Image.open(io.BytesIO(b)).convert('RGBA'); w,h=im.size; items['cape_'+n[2:]]=pre(im.crop([int(w*q) for q in((.15,.15,.85,.85) if n in('c_tm','c_scout','c_abb') else (.227,.227,.773,.773))]),88,88)
if os.path.exists(B+'/swatches.txt'):
    for l in open(B+'/swatches.txt'):
        t=l.split(' '); 
        if len(t)>7 and len(t[7])>100: items['skin_'+t[1]]=white(np.zeros((1,1)))*0+0 if 0 else np.dstack([np.frombuffer(bytes.fromhex(t[7].strip()),np.uint8).reshape(48,48,3)[::-1],np.full((48,48),255,np.uint8)])[4:44,4:44]
import collections; S_=collections.Counter()
for n in items: h,w=items[n].shape[:2]; S_[n.split('_')[0]]+=((w+2*PAD+3)//4*4)*((h+2*PAD+3)//4*4)
print({k:'%.1f%%'%(v*100/W/H) for k,v in S_.most_common(20)},sum(S_.values())/W/H)
P=newPacker(mode=PackingMode.Offline,pack_algo=MaxRectsBssf,sort_algo=SORT_AREA,rotation=False); names=list(items)
for i,n in enumerate(names): h,w=items[n].shape[:2]; P.add_rect((w+2*PAD+3)//4*4,(h+2*PAD+3)//4*4,i)
P.add_bin(W,H); P.pack(); at={}; atlas=np.zeros((H,W,4),np.uint8); atlas[...,:3]=255
for r in P[0]:
    n=names[r.rid]; im=items[n]; h,w=im.shape[:2]; x,y=r.x+PAD,r.y+PAD; at[n]=(x,y,w,h); e=np.pad(im,((PAD,r.height-h-PAD),(PAD,r.width-w-PAD),(0,0)),mode='edge')
    if n[0]=='g' and n[1].isdigit() or n.startswith('i_') or n in('disc','soft'): e=e.copy(); m=np.zeros(e.shape[:2],bool); m[PAD:PAD+h,PAD:PAD+w]=True; e[~m,3]=0
    atlas[r.y:r.y+r.height,r.x:r.x+r.width]=e
print('in it',len(at),'of',len(items),'full %.0f%%'%(100*sum((items[n].shape[0]+2*PAD)*(items[n].shape[1]+2*PAD) for n in at)/W/H))
if len(at)<len(items): sys.exit('no room for '+str([n for n in items if n not in at][:20]))
pics=sorted([n for n in items if not(n[0]=='g' and n[1].isdigit())],key=lambda n:n.startswith('skin_'))
head=struct.pack('<5i',0x44524231,W,H,len(glyphs),len(pics))
for (fname,em,asc,desc,G),K in zip(glyphs,kern):
    head+=struct.pack('<3fi',em,asc,desc,len(G))
    for c,k,ox,oy,adv in G: x,y,w,h=at[k] if k else (0,0,0,0); head+=struct.pack('<6H3f',c,x,y,w,h,0,ox,oy,adv)
    head+=K.tobytes()+b'\0'*3                             # 95 x 95, up to a multiple of 4
for n in pics: head+=n.encode()[:23].ljust(24,b'\0')+struct.pack('<4H',*at[n])
im=Image.fromarray(atlas,'RGBA'); im.save('/tmp/board.png'); b=io.BytesIO(); im.save(b,'PNG',optimize=True); open(PC+'/board.bin','wb').write(head+struct.pack('<2i',0,len(b.getvalue()))+b.getvalue())
# the headset: ASTC 4x4, the first line at the bottom. Only the full size and half of it: the graphics chip likes to take a copy that is too small, and then the letters are blurred.
LEVELS=2
def crisp(z): g=nd.gaussian_filter(z,(.8,.8,0)); return np.clip(z+.7*(z-g),0,255)
import astc_encoder.pil_codec as _
from astc_encoder import ASTCConfig,ASTCContext,ASTCImage,ASTCProfile,ASTCSwizzle,ASTCType
def astc(a):
    h,w=a.shape[:2]; c=ASTCContext(ASTCConfig(ASTCProfile.LDR,4,4,quality=60)); return c.compress(ASTCImage(ASTCType.U8,w,h,1,a.tobytes()),ASTCSwizzle.from_str('RGBA'))
q=atlas[::-1].astype(np.float32); data=b''; n=0
while True:
    e=q if n==0 else np.dstack([q[...,:3],crisp(q[...,3:])]); data+=astc(np.clip(e+.5,0,255).astype(np.uint8)); n+=1
    if n==LEVELS: break
    w=q[...,3:]/255; pm=q[...,:3]*w; box=lambda z:(z[0::2,0::2]+z[1::2,0::2]+z[0::2,1::2]+z[1::2,1::2])/4; A_=box(w); C_=box(pm); plain=box(q[...,:3]); q=np.dstack([np.where(A_>1e-4,C_/np.maximum(A_,1e-6),plain),A_*255])
open(QUEST+'/board.bin','wb').write(head+struct.pack('<2i',n,len(data))+data)
open(QUEST+'/board_pics.h','w').write('// Made by tools/boardart.py\nenum { '+', '.join('P_'+p.upper() for p in pics)+', BOARD_PICS };\n'+''.join('#define P_%s_FIRST P_%s\n#define P_%s_LAST P_%s\n'%(k.upper(),[p for p in pics if p.startswith(k+'_')][0].upper(),k.upper(),[p for p in pics if p.startswith(k+'_')][-1].upper()) for k in ('i','boss','blade','map','skin','cape','pet','cloak','hat','gun','arm')))
def cs(p): return p.upper()
kinds=('i','boss','blade','map','skin','cape','pet','cloak','hat','gun','arm')
body=', '.join('%s = %d'%(cs(p),i) for i,p in enumerate(pics)); first=', '.join('%s_FIRST = %s, %s_LAST = %s'%(k.upper(),cs([p for p in pics if p.startswith(k+'_')][0]),k.upper(),cs([p for p in pics if p.startswith(k+'_')][-1])) for k in kinds)
open(PC+'/../BoardPics.cs','w').write('// Made by tools/boardart.py of the Quest version: where each picture of art/board.bin is in its list.\nnamespace DoggoLeveling\n{\n    internal static class P\n    {\n        internal const int '+body+';\n        internal const int COUNT = %d, '%len(pics)+first+';\n    }\n}\n')
print('fonts',[ (g[0],len(g[4])) for g in glyphs],'pictures',len(pics),'quest',len(data)//1024,'KB in',n,'sizes, pc',len(b.getvalue())//1024,'KB')

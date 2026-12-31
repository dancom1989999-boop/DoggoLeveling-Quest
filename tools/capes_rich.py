# The capes of the shop and the reward capes, painted on the cloth of the game's cloak laid flat (cape_cloth.py), with the drawing tools of cape_paint.py.
#   python3 capes.py <out folder> [id,id..]        needs ../art/cape_shape.npz and ../art/in/{tm,scout,abb}.png
import sys,os,math,numpy as np,cv2
from cape_paint import *
OUT=sys.argv[1]; ONLY=sys.argv[2].split(',') if len(sys.argv)>2 else None; R={}; HERE=os.path.dirname(os.path.abspath(__file__))+'/'
def cape(f): R[f.__name__.strip('_')]=f; return f
rnd=np.random.default_rng
pol=lambda r,a:(r*math.sin(a),-r*math.cos(a))
def star4(x,y,l,w=.13,c='FFFFFF'): return p_(path([(x,y-l),(x+l*w,y-l*w),(x+l,y),(x+l*w,y+l*w),(x,y+l),(x-l*w,y+l*w),(x-l,y),(x-l*w,y-l*w)]),c)
def everywhere(r,n,top=-300,bottom=1040):                    # places all over the flat cloth
    return [(r.uniform(-640,1670),r.uniform(top,bottom)) for _ in range(n)]
def starry(r,n,big=14,c='FFFFFF'):
    o=''
    for x,y in everywhere(r,n): q=r.choice([1.7,2.5,3.6],p=[.6,.3,.1]); q=q if 0<x<1024 else q*1.7; o+=ring_(x,y,q,c)
    for x,y in everywhere(r,big): o+=star4(x,y,r.uniform(11,20),c=c)
    return o
@cape
def fire():
    c=cloth((0,'170505'),(.45,'3A0A06'),(1,'7A1A06')); r=rnd(5); b=''
    c=lay(c,.55*sm(.26,.0,D)*sm(-1.5,1.5,noise(150,3)+1.2),'B32A00')
    def lick(w,h,l,f): return p_(f'M{-w*.55:.1f} 40L{-w*.5:.1f} 0C{-w*.5:.1f} {-h*.34:.1f} {l-w*.20:.1f} {-h*.50:.1f} {l:.1f} {-h:.1f}C{l+w*.10:.1f} {-h*.66:.1f} {w*.62:.1f} {-h*.52:.1f} {w*.5:.1f} 0L{w*.55:.1f} 40Z',f)
    for col,h0,h1,w,st,sd in(('C42200',170,330,125,.044,1),('F25A00',120,240,105,.042,2),('FF9A12',75,165,90,.040,3),('FFD545',38,95,76,.037,4)):
        q=rnd(sd); b+=p_(strip(lambda s:np.full(len(s),h0*.34)),col)
        for s in np.arange(-END+.01,END,st): s+=q.uniform(-.010,.010); h=q.uniform(h0,h1); l=q.uniform(-.35,.35)*w; b+=g_(at(s),g_(f'scale({q.choice([-1,1])} 1)',lick(w*q.uniform(.85,1.2),h,l,col)))
    for _ in range(46): s=r.uniform(-.75,.75); d=r.uniform(190,430); z=r.uniform(3.5,8)*(1.3-d/520); p=hem(s,d); b+=g_(f'translate({p[0]:.0f} {p[1]:.0f}) rotate({r.uniform(-25,25):.0f})',p_(f'M0 {-z*2:.1f}Q{z:.1f} 0 0 {z:.1f}Q{-z:.1f} 0 0 {-z*2:.1f}Z',r.choice(['FF9A2A','FFD24A','FF5A10'])))
    c=c+rgb('FF4A00')*(.22*sm(.24,.02,D))[...,None]*(1-c); c=on(c,draw(b))
    f1='M0 215C-128 215 -188 128 -176 26C-168 -40 -132 -76 -128 -140C-98 -116 -84 -88 -80 -52C-62 -120 -42 -178 14 -240C8 -176 40 -142 62 -98C77 -122 80 -150 72 -184C132 -122 186 -42 180 45C174 142 120 215 0 215Z'
    f2='M0 212C-88 212 -126 146 -112 72C-104 30 -78 8 -72 -36C-52 -18 -44 4 -42 26C-26 -26 -8 -72 22 -112C24 -66 46 -38 60 -4C70 -20 72 -36 70 -56C108 -14 124 40 118 92C110 160 72 212 0 212Z'
    f3='M2 208C-48 208 -72 166 -60 118C-52 86 -30 70 -20 32C0 52 6 70 10 88C22 76 28 62 30 46C56 78 68 110 62 142C56 182 38 208 2 208Z'
    d=grad('a',(0,'FF8A14'),(.55,'F04400'),(1,'B81E00'))+grad('b',(0,'FFD23C'),(1,'FF7A00'))+grad('c',(0,'FFFFF0'),(1,'FFE27A'))
    return emblem(c,draw(mid(p_(f1,'2A0502',stroke='2A0502',stroke_width='16',stroke_linejoin='round'),p_(f1,'url(#a)'),p_(f2,'url(#b)'),p_(f3,'url(#c)'),dy=-14),d,True),.3,'FF5A00',34,.62)
def flake(k,w=1.):                                           # a snowflake: its arms as lines
    o=''
    for q in range(6):
        a=q*60; o+=f'<g transform="rotate({a})"><path d="M0 0V{-215*k:.0f}M0 {-70*k:.0f}L{-44*k:.0f} {-104*k:.0f}M0 {-70*k:.0f}L{44*k:.0f} {-104*k:.0f}M0 {-118*k:.0f}L{-60*k:.0f} {-164*k:.0f}M0 {-118*k:.0f}L{60*k:.0f} {-164*k:.0f}M0 {-168*k:.0f}L{-32*k:.0f} {-198*k:.0f}M0 {-168*k:.0f}L{32*k:.0f} {-198*k:.0f}"/></g>'
    return o
def shards(r,cols,h0,h1,w0,w1,step,edge='FFFFFF'):           # crystals that grow up from the hem: a light side, a dark side and a cut tip
    b=''
    for s in np.arange(-END+.01,END,step):
        s+=r.uniform(-.3,.3)*step; h=r.uniform(h0,h1); w=r.uniform(w0,w1); t=r.uniform(-24,24); a,m,d=cols[r.integers(len(cols))]; x=r.uniform(-.12,.12)*w; y=-h+w*.62
        b+=g_(at(s,-14,t),p_(path([(-w/2,0),(-w/2,y),(0,-h),(x,y+w*.30),(x,0)]),a),p_(path([(w/2,0),(w/2,y),(0,-h),(x,y+w*.30),(x,0)]),d),p_(path([(-w/2,y),(0,-h),(w/2,y),(x,y+w*.30)]),m),p_(path([(-w/2,0),(-w/2,y),(0,-h),(w/2,y),(w/2,0)],False),stroke=edge,stroke_width='3',stroke_opacity='.75'))
    return b
@cape
def ice():
    c=cloth((0,'DDF3FD'),(.35,'B4DEF5'),(.7,'6DB4E4'),(1,'3A86C6')); n=noise(260,11,5); c=lay(c,.35*sm(.2,1.6,n),'FFFFFF'); r=rnd(4)
    b=''.join(g_(f'translate({x:.0f} {y:.0f}) rotate({r.uniform(0,60):.0f})',f'<g fill="none" stroke="#FFFFFF" stroke-width="{4 if 0<x<1024 else 7}" stroke-linecap="round" stroke-opacity=".85">{flake(z)}</g>') for x,y,z in [(p[0],p[1],r.uniform(.13,.22)) for p in(hem(s,r.uniform(250,560)) for s in np.linspace(-.76,.76,17)) if abs(p[0]-CX)>250 or abs(p[1]-CY)>270])
    b+=shards(rnd(7),[('9BD4F2','D8F3FF','4E9FD6'),('7CC2EA','C4EBFF','3C8AC6')],150,290,56,84,.040)+shards(rnd(8),[('E4F8FF','FFFFFF','9AD6F4'),('CDEFFF','FFFFFF','7FC6EC')],60,150,46,70,.034); c=on(c,draw(b)); c=trim(c,'F6FDFF',.012)
    e=mid(f'<g fill="none" stroke-linecap="round" stroke-linejoin="round"><g stroke="#1E5E9E" stroke-width="42">{flake(1.)}</g><g stroke="#FFFFFF" stroke-width="24">{flake(1.)}</g><g stroke="#A9DDF6" stroke-width="7">{flake(1.)}</g></g>',p_(path([pol(40,q*math.pi/3) for q in range(6)]),'FFFFFF',stroke='1E5E9E',stroke_width='9'),p_(path([pol(22,q*math.pi/3) for q in range(6)]),'7CC6EE'),k=1.04)
    return emblem(c,draw(e,'',True),.35)
@cape
def galaxy():
    c=cloth((0,'080520'),(.5,'160A3C'),(1,'2A1158'))
    x=(X-CX); y=(F-CY)*1.35; t=-.32; x,y=x*math.cos(t)-y*math.sin(t),x*math.sin(t)+y*math.cos(t); rr=np.hypot(x,y)/300; th=np.arctan2(y,x); w=noise(46,23,4)
    a=noise(420,21,5); b=noise(330,22,5); c=c+rgb('5A1E9E')*(.55*sm(.1,2.2,a)*sm(.35,1.1,rr))[...,None]+rgb('1C4FB0')*(.38*sm(.3,2.3,b)*sm(.35,1.1,rr))[...,None]+rgb('B0308E')*(.30*sm(.9,2.8,a+.4*b)*sm(.4,1.2,rr))[...,None]
    ph=2*th-5.4*np.log(rr+.10); arm=(.5+.5*np.cos(ph+.30*w))**2.2; fall=np.exp(-(rr*1.05)**3); dust=(.5+.5*np.cos(ph+1.15+.3*w))**6
    c=c+(rgb('8A3CE8')*(fall*(.20+.12*w.clip(-1,1)))[...,None]+(rgb('D06CFF')*(1-rr.clip(0,1))[...,None]+rgb('58A8FF')*rr.clip(0,1)[...,None])*(arm*fall*1.0*(1+.20*w))[...,None]); c=c*(1-.6*dust*fall*sm(.12,.4,rr))[...,None]+rgb('FFE0C0')*(np.exp(-(rr*7.5)**2)*.85+.22*np.exp(-(rr*3.2)**2))[...,None]
    c=np.clip(c,0,1); r=rnd(9); st=starry(r,620,34)
    for _ in range(170): q=r.uniform(.25,1.)*300; z=(5.4*math.log(q/300+.1)+r.choice([0,2*math.pi])+r.normal(0,.35))/2; u,v=q*math.cos(z),q*math.sin(z); u,v=u*math.cos(-t)-v*math.sin(-t),u*math.sin(-t)+v*math.cos(-t); st+=ring_(CX+u,CY+v/1.35,r.choice([1.8,2.6,3.8],p=[.55,.35,.1]),r.choice(['FFFFFF','FFD9F6','CFE4FF']))
    c=on(c,draw(st)); return trim(c,'B58CFF',.014,'7A4AD0')
def ermine(c,edge,seed):                                     # white fur down from the neck: its edge in tufts
    r=rnd(seed); o=''; return o
@cape
def royal():
    c=cloth((0,'5C1C92'),(.5,'5A1A90'),(1,'3E0E66')); b='' # a pattern of lilies in the cloth, tone on tone
    lily='M0 -34C13 -24 13 -10 5 -5C10 -13 24 -13 34 0C24 13 10 13 5 5C13 10 13 24 0 34C-13 24 -13 10 -5 5C-10 13 -24 13 -34 0C-24 -13 -10 -13 -5 -5C-13 -10 -13 -24 0 -34Z'
    for k,d in enumerate(np.arange(92,900,84)):
        for j in range(-20,21): s=(j+.5*(k%2))*.0485; p=hem(s*1.0,d); q=1-d/1500; b+=g_(at(s,d,0,.80*q*1.05),p_(lily,'8B45C8'),ring_(0,-46,6,'8B45C8'),ring_(0,46,6,'8B45C8')) if abs(s)<END else ''
    c=on(c,draw(b),.55); c=trim(c,'F2C04A',.026,'F2C04A',.008,.007)
    b=''; r=rnd(3); cx,cy=512,-100                           # ermine: white fur, its edge in tufts, with dark tail tips
    for lay_,(rad_,col) in enumerate(((470,'CFC6B8'),(462,'E9E3D8'),(452,'FBF8F2'))):
        p=[]; n=300
        for i in range(n+1): a=-2.9+5.8*i/n; q=rad_-26*((i%2)*r.uniform(.35,1.))-10*math.sin(a*11)*.6; p.append((cx+math.sin(a)*q,cy+math.cos(a)*q))
        b+=p_(path(p+[(cx,cy)]),col)
    m=draw(b); c=c*(1-.4*(blur(np.roll(m[1],9,0),9)*(1-m[1])*PAN)[...,None]); c=on(c,m)
    b=''
    for k,q in enumerate((395,322,250)):
        for a in np.arange(-2.7,2.71,.30)+.15*(k%2): b+=g_(f'translate({cx+math.sin(a)*q:.1f} {cy+math.cos(a)*q:.1f}) rotate({-math.degrees(a):.1f}) scale({q/390:.2f})',p_('M0 -22C9 -12 12 6 5 22L2 14L0 26L-3 14L-6 22C-12 6 -9 -12 0 -22Z','221A1E'))
    c=on(c,draw(b)); hd=F1['hood']; c[hd]=rgb('F3EFE6')
    d=grad('g',(0,'FFEFA8'),(.45,'F3C044'),(1,'B9790F'))+grad('h',(0,'D89A22'),(.5,'FFE48A'),(1,'C5871A'))+rad('r',(0,'FF8A9A',1),(.5,'D8203E',1),(1,'7E0A1E',1),cx=.38,cy=.35)+rad('s',(0,'A8D4FF',1),(.5,'2F6FE0',1),(1,'123A8A',1),cx=.38,cy=.35)
    cr='M-196 78L-226 -92L-116 -8L0 -172L116 -8L226 -92L196 78Q0 118 -196 78Z'; ba='M-198 90Q0 132 198 90L192 146Q0 190 -192 146Z'
    e=mid(p_(cr+ba,'2B0748',stroke='2B0748',stroke_width='20',stroke_linejoin='round'),*[ring_(x,y,q+9,'2B0748') for x,y,q in((-226,-106,21),(0,-190,25),(226,-106,21))],p_(cr,'url(#g)'),p_('M0 -172L116 -8L226 -92L196 78Q98 98 0 98Z','9A5F06',fill_opacity='.22'),p_('M-180 62L-206 -62L-114 12L0 -140L114 12L206 -62L180 62Q0 98 -180 62Z',stroke='FFF6CC',stroke_width='5',stroke_opacity='.7'),p_(ba,'url(#h)',stroke='8F5B08',stroke_width='4'),
        *[ring_(x,y,q,'url(#g)') for x,y,q in((-226,-106,21),(0,-190,25),(226,-106,21))],p_('M0 -48L30 0L0 48L-30 0Z','url(#r)',stroke='8F5B08',stroke_width='5'),*[ring_(s*112,38,17,'url(#s)') for s in(-1,1)],*[ring_(x,y,13,'url(#r)') for x,y in((-140,122),(-70,134),(0,138),(70,134),(140,122))],dy=62,k=.90)
    return emblem(c,draw(e,d,True),.45,calm=False)
@cape
def gold():
    c=cloth((0,'8F5F0C'),(.5,'BE881E'),(1,'DCA62E')); r2=np.hypot(X-512,F+100); w=noise(500,31,3); c=c*(1+.10*w)[...,None]; b=''
    for k,d in enumerate(np.arange(92,880,62)):              # brocade: diamonds that get smaller to the neck, like the cloth
        q=1-d/1450
        for j in range(-24,25): s=(j+.5*(k%2))*.040; b+=(g_(at(s,d,0,q),p_('M0 -40L30 0L0 40L-30 0Z',stroke='FFE08A',stroke_width='4.5'),p_('M0 -14L10 0L0 14L-10 0Z','FFE08A')) if abs(s)<END else '')
    c=on(c,draw(b),.38); c=trim(c,'FFEBA0',.024,'FFEBA0',.008,.006); rays=''
    for q in range(16):
        a=q*math.pi/8; L=232 if q%2==0 else 182; w=.155 if q%2==0 else .12; rays+=p_(path([pol(104,a-w),pol(L,a),pol(104,a)]),'FFF6CC')+p_(path([pol(104,a+w),pol(L,a),pol(104,a)]),'D99A20')
    ol=''.join(p_(path([pol(100,q*math.pi/8-(.155 if q%2==0 else .12)),pol(232 if q%2==0 else 182,q*math.pi/8),pol(100,q*math.pi/8+(.155 if q%2==0 else .12))]),'6A3E04',stroke='6A3E04',stroke_width='18',stroke_linejoin='round') for q in range(16))
    d=rad('d',(0,'FFFBE4',1),(.55,'FFD860',1),(1,'D08E14',1),cx=.40,cy=.36,r=.70); return emblem(c,draw(mid(ol,rays,ring_(0,0,112,'6A3E04'),ring_(0,0,103,'url(#d)'),'<circle r="84" fill="none" stroke="#A8700E" stroke-width="5"/><circle r="70" fill="none" stroke="#FFF6CC" stroke-width="4"/>',*[p_(path([pol(18,q*math.pi/4-.39),pol(62,q*math.pi/4),pol(18,q*math.pi/4+.39)]),'B87A10') for q in range(8)]),d,True),.4,'FFE9A0',30,.35)
def crack(cells,seed,lo,hi,warp=10):                         # the lines between the stones: how far each spot is from one, in dots
    r=rnd(seed); from scipy.spatial import cKDTree
    t=cKDTree(cells); w1=noise(70,seed+1,3,True)*warp; w2=noise(70,seed+2,3,True)*warp; p=np.stack([F4['X']+w1,F4['F']+w2],-1).reshape(-1,2); o=np.empty(len(p),np.float32); i1=np.empty(len(p),np.int32)
    for k in range(0,len(p),1<<20): d,i=t.query(p[k:k+(1<<20)],k=2,workers=2); a=cells[i[:,0]]; b=cells[i[:,1]]; o[k:k+(1<<20)]=(d[:,1]**2-d[:,0]**2)/(2*np.linalg.norm(a-b,axis=1)+1e-6); i1[k:k+(1<<20)]=i[:,0]
    return o.reshape(M*Q,M*Q),i1.reshape(M*Q,M*Q)
@cape
def lava():
    r=rnd(12); cells=[]
    while len(cells)<430:
        x,y=r.uniform(-700,1720),r.uniform(-420,1080); g=46+.055*math.hypot(x-CX,y-CY)
        if all(math.hypot(x-a,y-b)>g for a,b in cells): cells.append((x,y))
        elif r.random()<.0008: break
    cells=np.array(cells); d,i=crack(cells,40,0,0); tone=rnd(1).random(len(cells))[i]; core=np.exp(-((F4['X']-CX)**2+((F4['F']-CY)*1.05)**2)/(2*150**2)); hm=np.clip(1-F4['D']/.17,0,1); heat=np.clip(core*1.0+hm*.9+.10,0,1).astype(np.float32); wide=(1.6+11*heat).astype(np.float32)
    c=cloth((0,'140B0A'),(1,'2C1714')); t=down(tone); edge=down(np.clip((d-wide)/12,0,1).astype(np.float32)); h=down(heat); c=c*(.62+.75*t+.35*(edge-.5))[...,None]*(1+.10*noise(30,44,3).clip(-1.5,1.5))[...,None]; del tone,core,hm
    gl=down(np.exp(-np.clip(d-wide,0,None)/(5+20*heat)).astype(np.float32)); c=c+rgb('FF3A00')*(gl*(.10+.62*h))[...,None]*(1-c)
    m=down(d<wide); c=lay(c,m*np.clip(.35+h,0,1),ramp(h,(0,'8A1C00'),(.35,'E84400'),(.75,'FF8A12'),(1,'FFB428'))); c=lay(c,down(d<wide*.42)*sm(.35,.8,h),'FFE57A'); return trim(c,'FF7A14',.014)
def bolt(r,x,y,a,n,w,l=38,b=0.):                                  # lightning, from a point downwards
    o=''; p=[(x,y)]
    for k in range(n):
        a+=r.normal(0,.42); a=b+max(-1.0,min(1.0,(a-b)*.80)); x+=math.sin(a)*l; y+=math.cos(a)*l; p.append((x,y))
        if w>3 and r.random()<.34: o+=bolt(r,x,y,a+r.choice([-1,1])*r.uniform(.5,.9),n//2,w*.55,l*.8,b)
    up=[];dn=[]
    for k,(u,v) in enumerate(p): q=w*(1-k/len(p))*.5+.6; up.append((u-q,v)); dn.append((u+q,v))
    return o+path(up+dn[::-1])
@cape
def thunder():
    c=cloth((0,'0A0E2E'),(.5,'182058'),(1,'2E3E9C')); n=noise(300,51,5); c=c*(1+.22*n.clip(-2,2))[...,None]; r=rnd(8); L=''.join(bolt(r,512+math.sin(t)*q,-100+math.cos(t)*q,t,k,w,42,t) for t,q,k,w in((-.42,330,20,13),(.42,330,20,13),(-1.0,300,19,15),(1.0,300,19,15),(-1.6,300,18,15),(1.6,300,18,15),(-2.2,300,17,14),(2.2,300,17,14)))
    a=draw(p_(L,'BFD0FF')); c=c+rgb('5C7CFF')*(soft(a[1],9)*.75)[...,None]; c=on(np.clip(c,0,1),a,.9); c=trim(c,'FFD92E',.022,'FFD92E',.008,.006)
    z='M70 -232L-138 34L-22 34L-78 232L142 -56L20 -56Z'; d=grad('a',(0,'FFFDE0'),(.5,'FFE23C'),(1,'FFAE10'))
    return emblem(c,draw(mid(p_(z,'0A0E2E',stroke='0A0E2E',stroke_width='24',stroke_linejoin='round'),p_(z,'url(#a)'),p_('M70 -232L-138 34L-22 34L20 -56Z','FFFFFF',fill_opacity='.45'),p_('M142 -56L-78 232L-22 34L-2 34L68 -56Z','C96A00',fill_opacity='.30')),d,True),0,'7FA0FF',34,.75)
@cape
def ocean():
    c=cloth((0,'063052'),(.5,'0B5C90'),(1,'0F86BC')); b='' ; r=rnd(6)
    q=86; rows=[(d,k) for k,d in enumerate(range(372,-60,-48))]
    for d,k in rows:
        t=min(1,k/7); bg=['0E6CA4','1180B8','1693C8','1FA6D6','35B9E0','55CCE9','7ADCF0','9CE8F6','B8F1FA'][min(k,8)]; ln='FFFFFF' if k<6 else 'F4FFFF'; low_='0B5C90' if k>4 else bg
        for s in np.arange(-END-.05,END+.051,.0800)+.040*(k%2):
            if abs(s)<=END+.01: b+=g_(at(np.clip(s,-END,END),d),ring_(0,0,q+5,ln),ring_(0,0,q-5,bg),ring_(0,0,q-24,ln),ring_(0,0,q-33,bg),ring_(0,0,q-52,ln),ring_(0,0,q-61,bg))
    c=on(c,draw(b)); b=''.join(ring_(*hem(r.uniform(-.75,.75),r.uniform(470,620)),r.uniform(3,8),'BFEFFA') for _ in range(60)); c=on(c,draw(b),.7); c=trim(c,'F2FFFF',.012)
    wv='M-250 118C-196 96 -178 26 -148 -44C-112 -128 -28 -186 66 -172C142 -160 190 -106 188 -48C186 -4 152 24 116 18C140 4 148 -22 134 -42C114 -70 70 -64 48 -34C16 10 36 78 98 104C146 124 200 120 250 104C214 158 118 186 0 186C-118 186 -210 164 -250 118Z'
    d=grad('a',(0,'EFFFFF'),(.25,'5AD2EE'),(1,'0C6AA6')); lines=''.join(p_(q,stroke='E8FDFF',stroke_width='9',stroke_linecap='round') for q in('M-176 112C-126 74 -116 6 -84 -46C-62 -84 -20 -114 28 -118','M-116 132C-70 92 -66 32 -38 -14C-24 -38 -4 -54 18 -62','M-52 146C-24 124 -26 82 -14 48'))
    drops=''.join(ring_(x,y,q,'F4FFFF') for x,y,q in((206,-128,13),(228,-84,9),(168,-184,10),(112,-214,8),(214,-168,6))); return emblem(c,draw(mid(p_(wv,'03233E',stroke='03233E',stroke_width='34',stroke_linejoin='round'),p_(wv,'url(#a)',stroke='F4FFFF',stroke_width='14',stroke_linejoin='round'),lines,drops,dy=-32,k=1.),d,True),.4)
@cape
def sunset():
    c=cloth((0,'25104C'),(.25,'5A1C6E'),(.45,'B4306E'),(.66,'EE6048'),(.85,'FF9A48'),(1,'FFC066')); b=''
    sun=mid('<clipPath id="k">'+''.join(f'<rect x="-300" y="{y0}" width="600" height="{h}"/>' for y0,h in((-300,282),(0,40),(56,34),(108,28),(156,24),(200,30)))+'</clipPath><circle r="212" fill="url(#s)" clip-path="url(#k)"/>',dy=-10)
    c=emblem(c,draw(sun,grad('s',(0,'FFFBD8'),(.5,'FFE070'),(1,'FF9A3C')),True),0,'FFB060',40,.55)
    r=rnd(3); c=on(c,draw(''.join(g_(f'translate({x} {y}) scale({k})',p_('M-44 -8C-28 -26 -10 -20 0 0C10 -20 28 -26 44 -8C28 -14 12 -8 0 12C-12 -8 -28 -14 -44 -8Z','3A1040')) for x,y,k in((300,330,.9),(238,382,.6),(742,322,.75),(806,368,.5)))))
    def palm(h,l):
        t=p_(f'M-10 10C-4 {-h*.4:.0f} {l*.3:.0f} {-h*.75:.0f} {l-5} {-h}L{l+5} {-h}C{l*.3+12:.0f} {-h*.7:.0f} 8 {-h*.35:.0f} 12 10Z','34103E')
        for a in(-168,-138,-105,-72,-40,-10,14): t+=g_(f'translate({l} {-h}) rotate({a})',p_(f'M0 0C{h*.16:.0f} {-h*.12:.0f} {h*.36:.0f} {-h*.08:.0f} {h*.48:.0f} {h*.10:.0f}C{h*.34:.0f} {h*.02:.0f} {h*.16:.0f} {h*.01:.0f} 0 0Z','34103E'))
        return t
    b=p_(strip(lambda s:62+16*np.sin(s*21)+9*np.sin(s*47+1)),'8E2A5E')+p_(strip(lambda s:30+12*np.sin(s*17+2)+6*np.sin(s*39)),'34103E')
    for s in np.arange(-.76,.77,.095): b+=g_(at(s+r.uniform(-.02,.02),20),palm(r.uniform(150,265),r.uniform(-50,50)))
    return on(c,draw(b))
def bloom(x,y,k,t=0,col=('FFFFFF','FFC4D8','E0457A')):
    o=g_(f'translate({x:.0f} {y:.0f}) rotate({t}) scale({k:.3f})',*[g_(f'rotate({q*72})',p_('M0 -8C-46 -30 -62 -86 -30 -122C-20 -130 -8 -124 0 -108C8 -124 20 -130 30 -122C62 -86 46 -30 0 -8Z','url(#p)',stroke='E77FA4',stroke_width='5'),p_('M0 -20L0 -74',stroke=col[1],stroke_width='5')) for q in range(5)],*[g_(f'rotate({q*36+18})',p_('M0 0L0 -44',stroke=col[2],stroke_width='4'),ring_(0,-48,6,'F2B030')) for q in range(10)],ring_(0,0,15,col[2])); return o
BL=grad('p',(0,'FFFFFF'),(.55,'FFEAF1'),(1,'F79CBC'))
@cape
def blossom():
    c=cloth((0,'EA8FB0'),(.5,'F4B4CA'),(1,'FBDCE6')); r=rnd(14); b=''
    for _ in range(120): x,y=everywhere(r,1)[0]; z=r.uniform(.7,1.5)*(1 if 0<x<1024 else 1.4); b+=g_(f'translate({x:.0f} {y:.0f}) rotate({r.uniform(0,360):.0f}) scale({z:.2f})',p_('M0 -15C-12 -10 -11 8 0 13C11 8 12 -10 0 -15Z',r.choice(['FFFFFF','FFD9E6','E880A4'])))
    c=on(c,draw(b),.85); c=trim(c,'FFFFFF',.018,'E0648E',.005,.006); W='6E3A34'
    br=smooth([(-318,196),(-250,168),(-160,132),(-70,78),(10,30),(84,-34),(150,-106),(226,-186),(232,-180),(166,-88),(106,-12),(34,58),(-52,108),(-146,162),(-240,196),(-314,212)]); tw=[((-90,92),(-118,10),(-108,-62),11),((40,14),(18,-70),(38,-158),11),((-170,142),(-222,92),(-262,86),9),((74,-16),(150,-2),(222,-34),10),((-20,60),(48,96),(100,146),10)]
    e=p_(br,W)+''.join(p_(f'M{a[0]} {a[1]}Q{m[0]} {m[1]} {z[0]} {z[1]}',stroke=W,stroke_width=str(w),stroke_linecap='round') for a,m,z,w in tw)+p_(smooth([(-300,200),(-160,146),(-60,92),(20,40),(100,-26),(220,-170)],False),stroke='9A5A4E',stroke_width='5')
    e+=''.join(bloom(*q) for q in((-104,-66,.66,10),(40,-150,.74,40),(226,-46,.60,5),(-262,84,.52,30),(104,150,.62,20),(-14,34,.98,-8),(212,-186,.44,0),(-190,176,.44,50)))+''.join(ring_(x,y,q,'E0457A')+ring_(x-3,y-4,q*.5,'F690B0') for x,y,q in((-60,-10,11),(110,-90,12),(160,20,10),(30,110,10),(-150,60,10)))
    return emblem(c,draw(mid(e,dy=0,k=.98),BL,True),.3)
def scales(a,b,cx=512,cy=-100,seed=0):                       # scales in rows round the neck, growing with the cloth: colour number, how far from the edge, how far down, over the edge of the one above
    x=F4['X']-cx; y=F4['F']-cy; lr=np.log(np.maximum(np.hypot(x,y),60)).astype(np.float32); th=np.arctan2(x,y).astype(np.float32); del x,y
    u=lr/b; best=np.zeros(u.shape,np.float32); down_=best.copy(); side=best.copy(); num=np.zeros(u.shape,np.int32); done=np.zeros(u.shape,bool)
    for back in(1,0,-1) if False else (2,1,0):
        k=np.floor(u)-back; h=u-k; v=th/a+.5*(np.mod(k,2)); j=np.round(v); q=(v-j)*2; t=h/2.0; w=np.where(t<.42,1.02,1.02*np.sqrt(np.clip(1-((t-.42)/.58)**1.7,0,1)))      # half as wide as at its foot
        m=(~done)&(t<=1)&(np.abs(q)<=w); best[m]=np.minimum((w-np.abs(q))*.5,(1-t)*1.3)[m]; down_[m]=t[m]; side[m]=q[m]; num[m]=(k*733+j*37).astype(np.int32)[m]; done|=m
    return best,down_,side,num
@cape
def dragon():
    e,t,q,n=scales(.0545,.052); tone=rnd(5).random(4096)[n%4096].astype(np.float32); c=cloth((0,'0B4024'),(.45,'15703C'),(1,'2E9C52')); T=down(tone); t1=down(t); q1=down(q); li=down(np.clip(e/.30,0,1)); ed=down((e<.055)); hi=down(((np.abs(q)<.09)&(t>.35)&(e>.10))); sh=down(np.exp(-np.clip(t-.30,0,1)*7).astype(np.float32)); del e,t,q,n,tone
    c=c*(.62+.40*T)[...,None]; c=c*(.55+.75*sm(.30,.95,t1))[...,None]+rgb('9BF0A0')*(.20*sm(.5,1,t1)*(q1<0)*li)[...,None]; c=lay(c,ed*.85,'05200F'); c=lay(c,hi*.35,'B8F5AC'); c=np.clip(c,0,1); c=trim(c,'E2B53A',.022,'E2B53A',.007,.006)
    d=rad('i',(0,'FFF6A0',1),(.35,'FFD52E',1),(.75,'F58A12',1),(1,'A83E04',1))+grad('l',(0,'1C7A40'),(1,'0A3A1E')); eye='M-232 12C-150 -92 -40 -122 40 -112C128 -100 198 -46 236 -14C176 62 96 104 0 104C-104 104 -178 66 -232 12Z'; lid='M-286 24C-190 -122 -50 -176 52 -160C160 -142 246 -66 300 -30C224 98 120 152 0 152C-124 152 -214 94 -286 24Z'
    ir=''.join(p_(f'M{pol(34,a)[0]:.0f} {pol(34,a)[1]:.0f}L{pol(98,a)[0]:.0f} {pol(98,a)[1]:.0f}',stroke='B04A06',stroke_width='4',stroke_opacity='.55') for a in np.arange(0,6.28,.262))
    e=mid(p_(lid,'url(#l)',stroke='04180B',stroke_width='12',stroke_linejoin='round'),*[p_(q,stroke='4FC070',stroke_width='8',stroke_linecap='round') for q in('M-222 -30C-140 -118 -30 -148 50 -138C130 -128 196 -86 240 -52','M-196 78C-130 118 -60 132 0 132C76 132 140 112 196 72')],p_(eye,'04180B',stroke='04180B',stroke_width='14'),'<clipPath id="e"><path d="'+eye+'"/></clipPath><g clip-path="url(#e)"><rect x="-260" y="-130" width="520" height="260" fill="#F08A10"/><circle cx="0" cy="-4" r="150" fill="url(#i)"/>'+g_('translate(0 -4) scale(1.3)',ir)+p_('M0 -118C40 -44 40 36 0 112C-40 36 -40 -44 0 -118Z','070A06')+p_('M-232 12C-150 -92 -40 -122 40 -112C128 -100 198 -46 236 -14L200 -10C130 -62 80 -78 10 -78C-70 -78 -150 -40 -200 16Z','04180B',fill_opacity='.45')+'</g>',ring_(-46,-44,15,'FFFFFF'),ring_(-24,-22,6,'FFFFFF'),k=.84)
    return emblem(c,draw(e,d,True),.55,calm=False)
@cape
def shadow():
    c=cloth((0,'050309'),(.5,'0E0818'),(1,'1E0E34')); w=noise(260,71,5); v=noise(90,72,4); u=D*1000+w*60+v*18; r=np.abs(np.sin(u/46+w*1.2))
    c=c+rgb('4A1A90')*(.55*sm(.30,.0,D+.03*w))[...,None]; b='';q=rnd(2)
    for s in np.arange(-.78,.79,.034):                       # smoke that climbs from the hem in curling tongues
        h=q.uniform(150,420); l=q.uniform(-60,60); z=q.uniform(30,56); f=q.choice([-1,1]); b+=g_(at(s+q.uniform(-.015,.015),-20),g_(f'scale({f} 1)',p_(f'M{-z:.0f} 0C{-z*1.1:.0f} {-h*.35:.0f} {l+z*.6:.0f} {-h*.45:.0f} {l:.0f} {-h:.0f}C{l+z*1.5:.0f} {-h*.62:.0f} {z*.2:.0f} {-h*.35:.0f} {z:.0f} 0Z',q.choice(['3A1670','5A26A8','2A1054']),fill_opacity='.62')))
    a=draw(b); c=on(np.clip(c,0,1),(blur(a[0],2.2)*PAN[...,None]+a[0]*(1-PAN[...,None]),blur(a[1],2.2)*PAN+a[1]*(1-PAN))); c=on(c,draw(starry(rnd(4),150,10,'C9A8FF')),.75); c=trim(c,'8A4FE0',.018,'8A4FE0',.007,.006)
    m='M62 -206A212 212 0 1 0 190 98A172 172 0 1 1 62 -206Z'; d=grad('m',(0,'F6ECFF'),(.5,'C79CFF'),(1,'7A3AE0')); cr=''.join(f'<circle cx="{x}" cy="{y}" r="{q}" fill="#7A3AE0" fill-opacity=".30"/>' for x,y,q in((-150,-40,20),(-128,50,30),(-78,128,20),(-116,-112,13),(10,178,14)))
    return emblem(c,draw(mid(p_(m,'12061F',stroke='12061F',stroke_width='20'),p_(m,'url(#m)'),cr,star4(88,-28,64,.16,'EFE2FF'),star4(152,-118,26,.16,'D6B8FF'),star4(30,58,24,.16,'D6B8FF'),dy=-4),d,True),0,'8A3FFF',40,.85)
@cape
def candy():
    c=cloth((0,'FF6C94'),(.5,'FF9DB8'),(1,'FFD0DC')); r=rnd(6); b=''
    for _ in range(330): x,y=everywhere(r,1)[0]; b+=g_(f'translate({x:.0f} {y:.0f}) rotate({r.uniform(0,180):.0f})'+('' if 0<x<1024 else ' scale(1.5)'),f'<rect x="-15" y="-4.5" width="30" height="9" rx="4.5" fill="#{r.choice(["FFFFFF","FF2E62","FFE066","7FE0D0","B58CFF"])}"/>')
    c=on(c,draw(b)); s=F4['S']*1.; m=(np.mod(s-F4['E']*1.0,.040)<.020); w=.040; c=c*(1-.25*(1-sm(w,w+.012,E))*(E>w*.5))[...,None]; k=(1-np.abs(E/w-.45)*.35)[...,None]; c=lay(c,down(F4['E']<w),rgb('FFFFFF')*k); c=lay(c,down((F4['E']<w)&m),rgb('FF2E5E')*k); c=lay(c,band('E',w,w+.006),'E02050')
    b=''
    for q in range(8):
        for f,o in(('FF2E62',0),('FFFFFF',22.5)):
            p=[];z=[]
            for t in np.linspace(0,1,24): a=math.radians(q*45+o)+t*1.5; p.append(pol(t*206,a)); z.append(pol(t*206,a+math.radians(22.9)*1.0))
            b+=p_(path(p+z[::-1]),f)
    d=rad('g',(0,'FFFFFF',.75),(.5,'FFFFFF',.12),(1,'FFFFFF',0),cx=.34,cy=.28,r=.55)+rad('h',(0,'A00030',0),(.78,'A00030',0),(1,'A00030',.42)); return emblem(c,draw(mid(ring_(0,0,226,'C41648'),ring_(0,0,214,'FFFFFF'),b,ring_(0,0,206,'url(#h)'),ring_(0,0,206,'url(#g)'),p_('M-140 -108A178 178 0 0 1 -46 -168',stroke='FFFFFF',stroke_width='20',stroke_linecap='round'),dy=-4),d,True),.4)
RAIN=('FF3B3B','FF9A2A','FFE23A','42D05A','3A8CFF','8A4AE8')
def cloud(x,y,k,flip=1): return g_(f'translate({x} {y}) scale({k*flip} {k})',p_('M-108 46C-150 46 -156 -8 -114 -16C-116 -62 -58 -78 -38 -48C-22 -100 58 -98 64 -40C104 -60 144 -18 118 16C122 40 106 46 88 46Z','url(#c)',stroke='7FB2E4',stroke_width='7',stroke_linejoin='round'))
@cape
def rainbow():
    c=cloth((0,'3C8AE0'),(.5,'7CBBF2'),(1,'CDE8FF')); d=grad('c',(0,'FFFFFF'),(1,'DCEBFA')); r=rnd(5); b=''
    for s,h,k in((-.70,300,.8),(-.52,470,.7),(-.44,250,.62),(.70,320,.8),(.50,490,.7),(.43,255,.62),(0,640,.0001)): b+=g_(at(s,h),cloud(0,0,k))
    c=on(c,draw(b,d),.95); w=.0155
    for k,col in enumerate(RAIN[::-1]): c=lay(c,band('E',k*w-(k==0),(k+1)*w),col)
    c=lay(c,band('E',6*w,6*w+.006),'FFFFFF')
    arcs=''.join(f'<path d="M{-q} 120A{q} {q} 0 0 1 {q} 120" fill="none" stroke="#{col}" stroke-width="32.6"/>' for q,col in zip(range(262,60,-32),RAIN)); ed='<path d="M-284 120A284 284 0 0 1 284 120" fill="none" stroke="#FFFFFF" stroke-width="13"/><path d="M-80 120A80 80 0 0 1 80 120" fill="none" stroke="#FFFFFF" stroke-width="9"/>'
    return emblem(c,draw(mid(arcs,ed,cloud(-178,122,1.02),cloud(178,122,1.02,-1),dy=28),d,True),.3)
def picture(f,w,y=0,dx=0,box=None,floor=.02,k=1.,gain=1.):   # a picture on black, laid on the back
    im=cv2.cvtColor(cv2.imread(HERE+'../art/in/'+f),cv2.COLOR_BGR2RGB)
    if box: im=im[box[1]:box[3],box[0]:box[2]]
    a=im.max(2)>40; yy_,xx_=np.nonzero(a); im=im[max(0,yy_.min()-8):yy_.max()+9,max(0,xx_.min()-8):xx_.max()+9]; h=int(w*im.shape[0]/im.shape[1]); im=cv2.resize(im,(w,h),interpolation=cv2.INTER_AREA).astype(np.float32)/255; im=np.clip(im*gain,0,1); o=np.zeros((M,M,3),np.float32); x0=int(CX+dx-w/2); y0=int(CY+y-h/2); o[y0:y0+h,x0:x0+w]=im; al=np.clip((o.max(2)-floor)*k,0,1)*PAN; return o*PAN[...,None],al
@cape
def tm():
    c=cloth((0,'0C0A0A'),(1,'1A1716')); c=trim(c,'D9A83A',.024,'D9A83A',.008,.006); o,a=picture('tm.png',730,2,8,(470,262,1970,1212),.03,5,1.30); c=c+rgb('7A4E10')*(blur(a,30)*.16*PAN)[...,None]; return c*(1-a[...,None])+o*np.maximum(a,.0)[...,None]
@cape
def scout():
    c=cloth((0,'FFFFFF'),(.6,'F7F9F7'),(1,'E6ECE7')); c=trim(c,'00D62C',.024,'00D62C',.008,.006)
    im=cv2.cvtColor(cv2.imread(HERE+'../art/in/scout.png'),cv2.COLOR_BGR2RGB).astype(int); m=((im[...,0]<140)&(im[...,1]>150)&(im[...,2]<150)).astype(np.uint8); n,l,st,_=cv2.connectedComponentsWithStats(m); m=np.isin(l,[i for i in range(1,n) if st[i,4]>60]); yy_,xx_=np.nonzero(m); m=m[yy_.min()-12:yy_.max()+13,xx_.min()-12:xx_.max()+13].astype(np.float32)
    w=715; k=w*Q/m.shape[1]; h=int(m.shape[0]*k); m=cv2.resize(m,(w*Q,h),interpolation=cv2.INTER_CUBIC); m=cv2.GaussianBlur(m,(0,0),15); big=(m>.40); out=cv2.dilate(big.astype(np.uint8),cv2.getStructuringElement(cv2.MORPH_ELLIPSE,(41,41)))>0
    def put(z): o=np.zeros((M*Q,M*Q),bool); y0=CY*Q-h//2+16; x0=CX*Q-w*Q//2; o[y0:y0+h,x0:x0+w*Q]=z; return down(o&PAN4)
    a,b=put(big),put(out); c=c*(1-(blur(np.roll(b,6,0),6)*.28*PAN)[...,None]); c=lay(c,b,'0A5A1E'); return lay(c,a,ramp(np.clip((F-300)/400,0,1),(0,'2CFF55'),(1,'00D42A')))
PAW='M0 -8C56 -8 88 44 116 82C146 124 124 172 78 170C46 168 28 156 0 156C-28 156 -46 168 -78 170C-124 172 -146 124 -116 82C-88 44 -56 -8 0 -8Z'
def paw_(f,hi=None): return p_(PAW,f)+''.join(f'<ellipse cx="{x}" cy="{y}" rx="{a}" ry="{b}" transform="rotate({t} {x} {y})" fill="{f if f.startswith("url") else "#"+f}"/>' for x,y,a,b,t in((-150,-14,42,60,-24),(-62,-104,46,68,-8),(62,-104,46,68,8),(150,-14,42,60,24)))
@cape
def paw():
    c=cloth((0,'5E3A22'),(.5,'8A5A34'),(1,'B8804A')); b=''; r=rnd(3)
    for k,d in enumerate((160,330,500)):
        for j,s in enumerate(np.arange(-.76,.77,.105)+.05*(k%2)):
            p=hem(s,d)
            if abs(s)<.78 and not(abs(p[0]-CX)<270 and abs(p[1]-CY)<255): b+=g_(at(s,d,(-1)**j*16,.20),paw_('E9C791'))
    c=on(c,draw(b),.55); c=trim(c,'FFF1D6',.022,'FFF1D6',.008,.006); d=grad('a',(0,'FFFDF4'),(1,'F0CF98')); ol=f'<g stroke="#3A2010" stroke-width="22" stroke-linejoin="round">{paw_("3A2010")}</g>'
    return emblem(c,draw(mid(ol,paw_('url(#a)'),p_('M-70 74C-50 38 -28 22 0 22C28 22 50 38 70 74',stroke='FFFFFF',stroke_width='10',stroke_linecap='round',stroke_opacity='.8'),dy=8,k=1.16),d,True),.4)
@cape
def toxic():
    c=cloth((0,'16260A'),(.5,'1E3A0E'),(1,'2E5A12')); b=''; r=rnd(17); cx,cy=512,-100       # slime that runs down from the shoulders
    def slime(R0,ph,add=0):
        p=[]; q=rnd(ph); t=-2.95; 
        while t<2.95:
            w=q.uniform(.10,.17); g=q.uniform(.07,.11); L=R0+q.choice([q.uniform(50,130),q.uniform(180,420)],p=[.45,.55])+add; w=w*(.75 if L>R0+150 else 1.); L=min(L,R0+q.uniform(25,60)) if abs(t+w/2)<.30 else L
            for f,z in((0,.0),(.10,.45),(.13,.8),(.22,.97),(.5,1.03),(.78,.97),(.87,.8),(.90,.45),(1,.0)): p.append((t+w*f,R0+(L-R0)*z))
            t+=w; p.append((t+g/2,R0-18)); t+=g
        return p
    P=slime(322,5); xy=lambda P,dr=0,da=0:[(cx+math.sin(a+da)*(q+dr),cy+math.cos(a+da)*(q+dr)) for a,q in P]
    dome=lambda p:smooth(p,False)+f'L{cx+900} -700L{cx-900} -700Z'
    m=draw(p_(dome(xy(P)),'8CF02A')); c=c*(1-.5*(blur(np.roll(m[1],10,0),8)*(1-m[1])*PAN)[...,None]); c=on(c,m); hi=draw(p_(dome(xy(P,-15,.012)),'B9FF5E'),panel=False); c=lay(c,hi[1]*m[1],ramp(np.clip(np.hypot(X-512,F+100)/700,0,1),(0,'86EA26'),(.55,'A8FA48'),(1,'D4FF86')))
    b=p_(strip(lambda s:58+20*np.sin(s*19)+12*np.sin(s*43+1)),'6CD41E')+p_(strip(lambda s:36+18*np.sin(s*23+2)+9*np.sin(s*51)),'A6F840')
    for _ in range(64): s=r.uniform(-.78,.78); p=hem(s,r.uniform(20,300)**1.0); z=r.uniform(9,24); b+=ring_(p[0],p[1],z,'5CC41A')+ring_(p[0],p[1],z*.78,'9CF23C')+ring_(p[0]-z*.28,p[1]-z*.3,z*.24,'F2FFD0')
    c=on(c,draw(b)); dr='M0 -214C26 -146 142 -48 142 66C142 156 78 214 0 214C-78 214 -142 156 -142 66C-142 -48 -26 -146 0 -214Z'; d=grad('a',(0,'E6FF9A'),(.5,'9CF23A'),(1,'4FB010')); K_='10260A'
    e=mid(p_(dr,K_,stroke=K_,stroke_width='26',stroke_linejoin='round'),p_(dr,'url(#a)'),p_('M-66 -36C-96 -2 -110 34 -108 74',stroke='F6FFD8',stroke_width='15',stroke_linecap='round'),p_('M0 -34C62 -34 94 8 94 58C94 90 78 104 62 110L58 150L-58 150L-62 110C-78 104 -94 90 -94 58C-94 8 -62 -34 0 -34Z',K_),*[f'<ellipse cx="{s*40}" cy="58" rx="25" ry="29" fill="#C8FF6A"/>' for s in(-1,1)],p_('M0 84L13 108L-13 108Z','C8FF6A'),*[p_(f'M{x} 124V150',stroke='C8FF6A',stroke_width='8') for x in(-30,0,30)],dy=12)
    return emblem(c,draw(e,d,True),0,'7CFF20',30,.75,False)
@cape
def crystal():
    c=cloth((0,'34135A'),(.5,'5A2A94'),(1,'8E50C4')); n=noise(240,81,4); c=c*(1+.12*n.clip(-2,2))[...,None]; b=shards(rnd(17),[('A05CE0','C890F8','6A2EB0'),('8E4AD4','B87CF0','5C24A0')],130,250,64,96,.037,'E8C4FF')+shards(rnd(18),[('E4B8FF','FBEEFF','A464E0'),('D49CFA','F4DEFF','9450D4')],60,150,52,82,.032); r=rnd(4)
    b+=''.join(star4(*hem(r.uniform(-.75,.75),r.uniform(260,560)),r.uniform(9,20),.14,'F6E4FF') for _ in range(50)); c=on(c,draw(b)); c=trim(c,'F8E6FF',.012); e='' ;ol=''
    for x,h,w,t,a,m,k in((-150,250,56,-34,'C98CF6','EBCBFF','7A38C0'),(150,250,56,34,'B876EE','DDB4FF','6A2EB0'),(-88,350,66,-17,'E0B0FF','F8E8FF','9450D8'),(90,336,66,18,'CF98FA','EFD6FF','8440CA'),(0,428,82,0,'F2D8FF','FFFFFF','AE6CEC')):
        y=-h+w*.95; f=w*.30; T=f'translate({x*.50} 206) rotate({t})'; o_=path([(-w*.55,0),(-w,y+34),(0,-h),(w,y+34),(w*.55,0)])
        ol+=g_(T,p_(o_,'220840',stroke='220840',stroke_width='24',stroke_linejoin='round')); e+=g_(T,p_(path([(-w*.55,0),(-w,y+34),(-f,y+58),(-f*.7,0)]),m),p_(path([(-f*.7,0),(-f,y+58),(f,y+58),(f*.7,0)]),a),p_(path([(w*.55,0),(w,y+34),(f,y+58),(f*.7,0)]),k),p_(path([(-w,y+34),(0,-h),(-f,y+58)]),'FFFFFF'),p_(path([(-f,y+58),(0,-h),(f,y+58)]),m),p_(path([(f,y+58),(0,-h),(w,y+34)]),a),p_(o_,stroke='3A1066',stroke_width='5',stroke_linejoin='round'))
    return emblem(c,draw(mid(ol,e,dy=6),'',True),0,'C070FF',34,.55)
@cape
def rose():
    c=cloth((0,'34080F'),(.5,'5C0D1C'),(1,'8E1428')); b=''; r=rnd(7)          # a hedge of thorns along the hem, in the cloth
    L='M0 0C-26 -14 -30 -48 0 -80C30 -48 26 -14 0 0Z'
    for f,o in((1,0),(-1,math.pi)):
        s=np.linspace(-END,END,900); y=112+34*np.sin(s*24+o); b+=p_(path(list(hem(s,y)),False),stroke='C08A3A',stroke_width='9')
    for j,s in enumerate(np.arange(-.77,.78,.0655)): b+=g_(at(s,112+34*math.sin(s*24),70*(-1)**j,.72),p_(L,'C08A3A'))+g_(at(s,112-34*math.sin(s*24),110*(-1)**j,.72),p_(L,'C08A3A'))
    c=on(c,draw(b),.85); c=trim(c,'E4BE62',.022,'E4BE62',.008,.006); O='2A0308'; e=''; st=lambda f:dict(stroke=f,stroke_linejoin='round')
    stem='M-8 60C-14 120 2 170 -16 232L8 236C22 176 10 120 14 60Z'; le='M0 0C30 -52 96 -66 160 -44C132 16 70 40 0 0Z'
    lv=lambda t,f: g_(t,p_(le,'2F8A40',stroke=O,stroke_width='9',stroke_linejoin='round'),p_('M0 0C30 -52 96 -66 160 -44C110 -34 50 -18 0 0Z','56B85E'),p_('M6 -2C60 -18 110 -32 150 -42',stroke='1C5A28',stroke_width='5'))
    e+=p_(stem,'3A9448',stroke=O,stroke_width='9')+lv('translate(4 176) rotate(4)',1)+lv('translate(-6 196) scale(-1 1) rotate(10)',1)
    e+=p_('M-22 104L-48 92L-14 84Z','3A9448')+p_('M12 140L38 126L10 118Z','3A9448')
    # the flower: big petals outside, then smaller ones, and the bud in the middle
    pet=lambda t,k,f,g='4A0410':g_(f'{t} scale({k})',p_('M0 34C-88 30 -126 -34 -92 -84C-70 -112 -34 -112 -8 -122C30 -112 70 -112 92 -84C126 -34 88 30 0 34Z',f,stroke=g,stroke_width=f'{8/k:.1f}',stroke_linejoin='round'))
    F_='translate(0 -56)'; e+=g_(F_,*[pet(f'rotate({a}) translate(0 -62)',1.0,f'url(#p{i%2})') for i,a in enumerate((0,72,144,216,288))],*[pet(f'rotate({a}) translate(0 -38)',.80,f'url(#q{i%2})') for i,a in enumerate((36,108,180,252,324))],*[pet(f'rotate({a}) translate(0 -20)',.56,'url(#p1)') for a in(10,130,250)],ring_(0,0,44,'B0142E'),p_('M-40 -6C-34 -44 28 -50 40 -12C48 24 8 46 -16 30C-34 16 -22 -14 2 -16C20 -16 24 4 10 12',stroke='4A0410',stroke_width='8',stroke_linecap='round'),p_('M-30 -22C-14 -40 16 -40 28 -20',stroke='FF8A98',stroke_width='6',stroke_linecap='round'))
    d=grad('p0',(0,'EE3350'),(.55,'B81230'),(1,'5E0414'))+grad('p1',(0,'DA2440'),(.55,'A40E28'),(1,'520310'))+grad('q0',(0,'FF4C66'),(.6,'C01634'),(1,'64051A'))+grad('q1',(0,'F03A56'),(.6,'AE1029'),(1,'5A0414')); return emblem(c,draw(mid(e,dy=0,k=1.),d,True),.5)
def feather(l,w,f,edge='B07A1E',sw=4): return p_(f'M0 0C{l*.25:.0f} {-w*.75:.0f} {l*.80:.0f} {-w*.70:.0f} {l:.0f} {w*.10:.0f}C{l*.82:.0f} {w*.62:.0f} {l*.30:.0f} {w*.55:.0f} 0 0Z',f,stroke=edge,stroke_width=str(sw),stroke_linejoin='round')+p_(f'M{l*.08:.0f} 0Q{l*.5:.0f} {-w*.10:.0f} {l*.90:.0f} {w*.08:.0f}',stroke=edge,stroke_width=str(sw*.6),stroke_opacity='.6')
@cape
def angel():
    c=cloth((0,'F2F5FB'),(.5,'E6ECF7'),(1,'CDD9EC')); b=''; r=rnd(3)            # rows of feathers at the hem, white on white
    for k,d in enumerate((235,165,95,25)):
        for s in np.arange(-.79,.78,.029)+.0145*(k%2): b+=g_(at(s,d+62,90),feather(112,54,'F6F9FF','A3B5D4',5))
    c=on(c,draw(b)); c=trim(c,'E6BE58',.018,'E6BE58',.007,.006); e=''; d=grad('a',(0,'FFF3C4'),(1,'E0A93C'),x2=1,y2=0)+grad('b',(0,'FFFFFF'),(1,'F7DC93'),x2=1,y2=0)
    for sd in(-1,1):
        w=''
        for q in range(9): t=q/8; w+=g_(f'translate({14+76*(1-t)**1.2:.0f} {-62+t*104:.0f}) rotate({-66+t*122:.0f})',feather(236-104*t,52-10*t,'url(#a)','8E5E10',5))
        for q in range(7): t=q/6; w+=g_(f'translate({12+62*(1-t)**1.2:.0f} {-54+t*80:.0f}) rotate({-62+t*116:.0f})',feather(158-66*t,44-8*t,'url(#b)','A87420',4.5))
        for q in range(5): t=q/4; w+=g_(f'translate({12+46*(1-t):.0f} {-48+t*56:.0f}) rotate({-56+t*104:.0f})',feather(92-30*t,36,'FFFFFF','B88430',4))
        e+=g_(f'scale({sd} 1)',w)
    halo='<ellipse cx="0" cy="-176" rx="82" ry="24" fill="none" stroke="#9A6812" stroke-width="28"/><ellipse cx="0" cy="-176" rx="82" ry="24" fill="none" stroke="#FFD866" stroke-width="17"/><path d="M-70 -187A82 24 0 0 1 40 -197" fill="none" stroke="#FFF8D8" stroke-width="6" stroke-linecap="round"/>'
    return emblem(c,draw(mid(e,halo,dy=24,k=1.06),d,True),.38)
@cape
def skull():
    c=cloth((0,'141416'),(.5,'1E1E22'),(1,'303038')); b=''
    for j,s in enumerate(np.arange(-.75,.76,.125)):          # small crossed bones all round, quiet
        b+=g_(at(s,122),*[g_(f'rotate({t}) scale(.62)',p_('M-62 -9C-66 -28 -92 -26 -90 -8C-104 -2 -104 12 -90 14C-90 30 -68 32 -62 15L62 15C68 32 90 30 90 14C104 12 104 -2 90 -8C92 -26 66 -28 62 -9Z','8A8A96')) for t in(-32,32)])
    c=on(c,draw(b),.60); c=trim(c,'D8D8E0',.022,'D8D8E0',.008,.006); K_='0B0B0D'; d=grad('a',(0,'FFFFFF'),(.6,'E6E6EC'),(1,'A9AAB8'))
    cr='M0 -214C108 -214 176 -142 172 -44C170 0 150 22 146 48C142 72 122 78 96 82L88 116L-88 116L-96 82C-122 78 -142 72 -146 48C-150 22 -170 0 -172 -44C-176 -142 -108 -214 0 -214Z'; jaw='M-92 132L92 132C96 170 84 204 60 220C24 236 -24 236 -60 220C-84 204 -96 170 -92 132Z'
    eye='M-128 -14C-124 -58 -76 -66 -46 -44C-24 -26 -30 22 -58 38C-92 52 -130 30 -128 -14Z'; e=mid(p_(cr+jaw,K_,stroke=K_,stroke_width='26',stroke_linejoin='round'),p_(cr,'url(#a)'),p_(jaw,'url(#a)'),p_('M0 -214C108 -214 176 -142 172 -44C170 0 150 22 146 48C142 72 122 78 96 82L92 104C100 20 150 -60 60 -196Z','8486A0',fill_opacity='.35'),p_(eye,K_),g_('scale(-1 1)',p_(eye,K_)),p_('M0 22C18 40 28 62 22 74C14 80 6 74 0 66C-6 74 -14 80 -22 74C-28 62 -18 40 0 22Z',K_),*[p_(f'M{x} 90V116M{x} 132V{162-abs(x)*.12:.0f}',stroke=K_,stroke_width='8',stroke_linecap='round') for x in(-66,-40,-13,13,40,66)],p_('M52 -210L36 -168L62 -146L44 -108L58 -84',stroke=K_,stroke_width='7',stroke_linejoin='round'),p_('M-120 -120C-104 -156 -74 -176 -44 -184',stroke='FFFFFF',stroke_width='14',stroke_linecap='round'),dy=-6)
    return emblem(c,draw(e,d,True),.55)
@cape
def web():
    c=cloth((0,'101018'),(.5,'191922'),(1,'2A2A36')); n=16; b=''; r=rnd(5); A_=[q*2*math.pi/n+r.uniform(-.05,.05) for q in range(n)]; x0,y0=CX,CY; pt=lambda q,a:(x0+math.sin(a)*q,y0-math.cos(a)*q)
    for a in A_: b+=p_(path([pt(20,a),pt(300,a)],False),stroke='DDE4F4',stroke_width='4.5')+p_(path([pt(300,a),pt(1500,a)],False),stroke='DDE4F4',stroke_width='9')
    for k,q in enumerate((62,100,142,190,244,306,378,462,560,675,810,965,1140)):
        for i in range(n): a,z=A_[i],A_[(i+1)%n]+(2*math.pi if i==n-1 else 0); u,v=pt(q*r.uniform(.98,1.02),a),pt(q*r.uniform(.98,1.02),z); m=pt(q*.84,(a+z)/2); b+=p_(f'M{u[0]:.1f} {u[1]:.1f}Q{m[0]:.1f} {m[1]:.1f} {v[0]:.1f} {v[1]:.1f}',stroke='DDE4F4',stroke_width='4.5' if q<330 else '9')
    w=draw(b); c=on(c,w,.80); c=c*(1-.0*LOW[...,None]); c=trim(c,'B8C0D8',.020); d=rad('b',(0,'FF5064',1),(.55,'C8102E',1),(1,'5E0412',1),cx=.38,cy=.32,r=.72); K_='08080C'; L=''
    for s in(-1,1):
        for q in((26,-52,96,-150,60,-222),(34,-36,140,-104,176,-176),(34,-10,144,8,196,74),(26,10,104,70,118,184)): L+=f'M{s*q[0]} {q[1]}L{s*q[2]} {q[3]}L{s*q[4]} {q[5]}'
    e=mid(p_(L,stroke=K_,stroke_width='34',stroke_linejoin='round',stroke_linecap='round'),'<ellipse cx="0" cy="66" rx="80" ry="102" fill="#08080C"/><circle cx="0" cy="-48" r="58" fill="#08080C"/>',p_(L,stroke='D21835',stroke_width='15',stroke_linejoin='round',stroke_linecap='round'),'<ellipse cx="0" cy="66" rx="68" ry="90" fill="url(#b)"/><circle cx="0" cy="-48" r="46" fill="url(#b)"/>',p_('M-26 14L26 14L0 62L26 114L-26 114L0 62Z',K_),*[ring_(s*15,-74,9,'FFFFFF') for s in(-1,1)],*[ring_(s*32,-62,5,'FFFFFF') for s in(-1,1)],k=.98)
    return emblem(c,draw(e,d,True),.55)
def fir(h,w,f,lit=None,n=5):                                   # a fir tree: its branches in steps
    p=[(0,-h)]; 
    for k in range(n): y=-h+h*.90*(k+1)/n; x=w*.5*(k+1)/n; p+=[(x,y),(x*.52,y-h*.022)]
    p=p[:-1]+[(w*.06,-h*.10),(w*.06,20)]; m=[(-x,y) for x,y in p[::-1]]; o=p_(path(p+m[:-1]),f)
    if lit: o+=p_(path([(x,y) for x,y in m[2:]]+[(0,-h*.10)]),lit)
    return o
@cape
def forest():
    c=cloth((0,'8FC0AE'),(.3,'B4D8C6'),(.62,'E2F0DC'),(1,'C4E0CC')); r=rnd(8); mist='E6F2E0'
    c=emblem(c,draw(f'<circle cx="{CX}" cy="{CY-62}" r="128" fill="#FFFBE2"/>','',True),0,'FFFFFF',44,.6)
    c=on(c,draw(''.join(g_(f'translate({x} {y}) scale({k})',p_('M-44 -8C-28 -26 -10 -20 0 0C10 -20 28 -26 44 -8C28 -14 12 -8 0 12C-12 -8 -28 -14 -44 -8Z','2E5A4A')) for x,y,k in((548,392,.62),(470,420,.42),(610,430,.36),(300,330,.5)))))
    for k,(d,h0,h1,wd,st,col,lit) in enumerate(((330,130,215,120,.052,'8DBBA8','8DBBA8'),(220,150,250,140,.060,'5B9880','66A289'),(110,160,260,150,.066,'2F6B51','3A785D'),(-10,150,250,160,.072,'133D2E','1B4B39'))):
        b=p_(strip(lambda s,d=d,k=k:d+62+14*np.sin(s*17+k*2)+8*np.sin(s*41+k)),col)
        for j_,s in enumerate(np.arange(-END,END+.01,st)): h=(h0+(h1-h0)*(.5+.5*math.sin(j_*2.4+k)))*r.uniform(.92,1.08); b+=g_(at(np.clip(s+r.uniform(-.2,.2)*st,-END,END),d),fir(h+40,wd*(.72+.28*h/h1),col,lit))
        c=on(c,draw(b))
        if k<3: c=lay(c,.34*sm(d/2015+.085,d/2015+.005,D),mist)
    return c
@cape
def racing():
    c=cloth((0,'C8121F'),(.5,'E01E2C'),(1,'C41420')); x=np.abs(F4['X']-CX); c=lay(c,down((x<74)),'0E0E12'); c=lay(c,down((x>14)&(x<62)),'FFFFFF'); del x; q=.0245; m=(np.floor(F4['S']/q)+np.floor(F4['D']/q))%2<.5; z=F4['D']<3*q; c=c*(1-.3*(1-sm(3*q,3*q+.014,D))*(D>q))[...,None]; c=lay(c,down(z),'F8F8F8'); c=lay(c,down(z&m),'121216'); c=lay(c,band('D',3*q,3*q+.008),'121216')
    d=grad('n',(0,'2A2A32'),(1,'08080A')); w=''.join(p_(f'M{s*204} {y}L{s*(330+k*0)} {y-34}L{s*330} {y-4}L{s*198} {y+30}Z',f) for s in(-1,1) for k,(y,f) in enumerate(((-40,'FFFFFF'),(10,'FFD21E'),(60,'FFFFFF'))))
    return emblem(c,draw(mid(w,ring_(0,0,198,'121216'),ring_(0,0,184,'FFFFFF'),'<circle r="164" fill="none" stroke="#D8141F" stroke-width="13"/>',p_('M44 -118L44 78L82 78L82 118L-72 118L-72 78L-14 78L-14 -52L-66 -30L-66 -76L4 -118Z','url(#n)'),dy=0),d,True),.4)
HE='M0 186C-70 126 -196 44 -196 -62C-196 -134 -146 -178 -92 -178C-50 -178 -16 -154 0 -116C16 -154 50 -178 92 -178C146 -178 196 -134 196 -62C196 44 70 126 0 186Z'
@cape
def heart():
    c=cloth((0,'8E1848'),(.5,'C23A6C'),(1,'EE7CA2')); b='' 
    for k,d in enumerate(np.arange(150,760,96)):
        for j in range(-14,15):
            s=(j+.5*(k%2))*.060; p=hem(s,d)
            if abs(s)<.79 and not(abs(p[0]-CX)<250 and abs(p[1]-CY)<250): b+=g_(at(s,d,0,.125*(1-d/1900)),p_(HE,'FFB4CC'))
    c=on(c,draw(b),.62); lace=''.join(g_(at(s,0),ring_(0,34,44,'FFF2F6'),ring_(0,50,9,'E46A94')) for s in np.arange(-END,END+.01,.030)); lace=p_(strip(lambda s:np.full(len(s),52.)),'FFF2F6')+''.join(g_(at(s,50),ring_(0,0,31,'FFF2F6')) for s in np.arange(-END,END+.01,.0293))+''.join(g_(at(s,54),ring_(0,0,11,'E2668F')) for s in np.arange(-END,END+.01,.0293))
    m=draw(lace); c=c*(1-.3*(blur(np.roll(m[1],-4,0),6)*(1-m[1]))[...,None]); c=on(c,m); c=lay(c,down((F4['E']<.012)&(F4['D']>.03)),'FFF2F6'); d=grad('h',(0,'FF7A9C'),(.45,'F02C58'),(1,'A80A34'))
    return emblem(c,draw(mid(p_(HE,'FFF2F6',stroke='FFF2F6',stroke_width='40',stroke_linejoin='round'),p_(HE,'5A0420',stroke='5A0420',stroke_width='16',stroke_linejoin='round'),p_(HE,'url(#h)'),p_('M-150 -62C-152 -108 -122 -140 -88 -140',stroke='FFFFFF',stroke_width='26',stroke_linecap='round',stroke_opacity='.9'),p_('M170 -40C164 38 70 108 0 164',stroke='6E0424',stroke_width='16',stroke_linecap='round',stroke_opacity='.35'),dy=4,k=1.06),d,True),.4)
@cape
def camo():
    f=lambda s,z,q=2:noise(z,s,q,True); c=cloth((0,'76804E'),(1,'6E7A48')); c=lay(c,down(f(91,150,3)+.35*f(95,60,2)>.42),'435230'); c=lay(c,down(f(92,140,3)+.35*f(96,56,2)>.95),'937F50'); c=lay(c,down(f(93,120,3)+.35*f(97,52,2)>1.22),'1F2719'); c=lay(c,down(f(94,120,3)+.3*f(98,50,2)>1.65),'B3A674')
    c=trim(c,'2C3620',.022,None); return lay(c,band('E',.0095,.0135),'8A9460')
@cape
def night():
    c=cloth((0,'060A22'),(.4,'13204E'),(.75,'2C4488'),(1,'3A5AA0')); r=rnd(21); c=on(c,draw(starry(r,420,24)),1.)
    d=rad('m',(0,'F2F5FF',1),(.7,'DDE5FC',1),(1,'AFC0EC',1),cx=.4,cy=.38,r=.68); mo=g_(f'translate({CX} {CY-82})',ring_(0,0,132,'url(#m)'),*[f'<circle cx="{x}" cy="{y}" r="{q}" fill="#8FA2D6" fill-opacity=".6"/>' for x,y,q in((-46,-34,24),(34,-62,13),(52,14,30),(-20,46,17),(-74,30,11),(12,-8,9))]); c=emblem(c,draw(mo,d,True),0,'9DB8FF',46,.75)
    for k,(d0,h0,h1,wd,st,col,lit) in enumerate(((150,230,390,400,.165,'46649F','6E90CC'),(20,190,320,360,.150,'22366E','4560A6'))):
        b=p_(strip(lambda s:np.full(len(s),d0+70.)),col)
        S_=np.arange(-END+.02*k,END+.02,st)+.075*k; O=r.permutation(len(S_))
        for i in O:
            s=np.clip(S_[i],-END,END); h=h0+(h1-h0)*(.5+.5*math.sin(i*2.2+k*1.3)); h=min(h,265 if abs(s)<.13 and k==0 else 999); w=wd*(.55+.45*h/h1); T=at(s,d0); x=(-1)**i*.05*w; zz=(0,9,-7,8,-6,7,0)
            side=lambda sg:[(sg*w*.5*t+x*(1-t)+zz[q]*(0<t<1),-h*(1-t)) for q,t in enumerate(np.linspace(0,1,7))]
            l,rr=side(-1),side(1); ridge=[(x,-h),(x+w*.035,-h*.78),(x-w*.03,-h*.58),(x+w*.04,-h*.36),(x-w*.05,0)]
            b+=g_(T,p_(path(l+[(-w*.5,80),(w*.5,80)]+rr[::-1]),col),p_(path(l+[(-w*.5,0)]+ridge[::-1]),lit))
            t=.36; a=(x-(w*.5+x)*t,-h*(1-t)); z=(x+(w*.5-x)*t,-h*(1-t)); u=(x+w*.035,-h*.78)
            b+=g_(T,p_(path([(x,-h),u,(x-w*.03,-h*.62),(x-w*.075,-h*.72),(x-w*.12,-h*.57),a]),'FFFFFF'),p_(path([(x,-h),z,(x+w*.13,-h*.72),(x+w*.075,-h*.56),(x-w*.03,-h*.62),u]),'B6C7EC'))
        c=on(c,draw(b))
        if k<1: c=lay(c,.30*sm(d0/2015+.06,d0/2015-.02,D),'7C9ADA')
    b=''.join(g_(at(s,-20),fir(r.uniform(70,130),58,'050B1E',None,4)) for s in np.arange(-END,END+.01,.021)); return on(c,draw(b))
@cape
def abb():
    c=cloth((0,'08080E'),(.5,'0B0E22'),(1,'131A42')); c=trim(c,'D9A83A',.024,'D9A83A',.008,.006); o,a=picture('abb.png',725,4,0,None,.045,7,1.12); c=c+rgb('3A4AB0')*(blur(a,34)*.20*PAN)[...,None]; return c*(1-a[...,None])+o*a[...,None]
FLATLY=dict(tm=.5,abb=.5,galaxy=.7,shadow=.8,candy=.9,scout=.55,angel=.7)
if __name__=='__main__':
    os.makedirs(OUT,exist_ok=True)
    for k,f in R.items():
        if ONLY and k not in ONLY: continue
        c=finish(np.clip(f().astype(np.float32),0,1),.6 if k in('camo','lava','galaxy') else 1.,FLATLY.get(k,1.),False if k in('royal','toxic','dragon') else 2 if k in('lava','galaxy') else True); np.save(f'{OUT}/c_{k}.npy',np.uint8(c*255+.5)); from PIL import Image; Image.fromarray(np.uint8(c*255+.5)).save(f'{OUT}/c_{k}.jpg',quality=92,subsampling=0,optimize=True); print(k,os.path.getsize(f'{OUT}/c_{k}.jpg')//1024,'KB',flush=True)

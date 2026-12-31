# The capes of the shop: one flat colour over the whole picture and one emblem exactly in the middle, 38% wide and up to 46% high, solid colours, a thin dark line round every shape and a light rim round it all.
#   python3 capes.py <out folder> [id,id..]        the reward capes need art/in/{tm,scout,abb}.png
import sys,os,math,subprocess,numpy as np,cv2
from PIL import Image
OUT=sys.argv[1]; ONLY=sys.argv[2].split(',') if len(sys.argv)>2 else None; IN=os.path.dirname(os.path.abspath(__file__))+'/../art/in/'
M,Q,BOXW,BOXH,RIM,LINE=1024,4,390,478,11,3; R={}; K_='0C0C10'
rgb=lambda h:np.array([int(h[i:i+2],16) for i in(0,2,4)],np.float32)
def cape(base,rim='FFFFFF',dark=K_): return lambda f:R.__setitem__(f.__name__.strip('_'),(base,rim,dark,f)) or f
def svg(body,x,y,w,h,W,H):
    s=f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{x} {y} {w} {h}" width="{W}" height="{H}"><g fill="none" stroke-linejoin="round" stroke-linecap="round">{body}</g></svg>'
    p=subprocess.run(['rsvg-convert','--unlimited'],input=s.encode(),capture_output=True); assert p.returncode==0,p.stderr[:400]; return cv2.cvtColor(cv2.imdecode(np.frombuffer(p.stdout,np.uint8),-1),cv2.COLOR_BGRA2RGBA)
def P(d,f,s=K_,w=4.5,e=''): return f'<path d="{d}" '+(f'fill="#{f}" ' if f else '')+(f'stroke="#{s}" stroke-width="{w}" ' if s else '')+e+'/>'
def O(x,y,r,f,s=K_,w=4.5,ry=None,t=0): return f'<ellipse cx="{x:.1f}" cy="{y:.1f}" rx="{r}" ry="{ry or r}" transform="rotate({t} {x} {y})" '+(f'fill="#{f}" ' if f else '')+(f'stroke="#{s}" stroke-width="{w}"' if s else '')+'/>'
def G(t,*b): return f'<g transform="{t}">'+''.join(b)+'</g>'
def L(p,close=True): return 'M'+'L'.join(f'{x:.1f} {y:.1f}' for x,y in p)+('Z' if close else '')
def clip(i,shape,*b): return f'<clipPath id="{i}">{shape}</clipPath><g clip-path="url(#{i})">'+''.join(b)+'</g>'
pol=lambda r,a:(r*math.sin(a),-r*math.cos(a))
def star(x,y,l,f='FFFFFF',w=.16,s=K_): return P(L([(x,y-l),(x+l*w,y-l*w),(x+l*.7,y),(x+l*w,y+l*w),(x,y+l),(x-l*w,y+l*w),(x-l*.7,y),(x-l*w,y-l*w)]),f,s,3.5)
def paint(base,rim,dark,f):
    b=f(); a=svg(b,-500,-500,1000,1000,1000,1000)[...,3]; y,x=np.nonzero(a>100); x0,x1,y0,y1=x.min()-500,x.max()-499,y.min()-500,y.max()-499; e=2*(RIM+LINE); k=min((BOXW-e)/(x1-x0),(BOXH-e)/(y1-y0)); w=M/k
    p=svg(b,(x0+x1)/2-w/2,(y0+y1)/2-w/2,w,w,M*Q,M*Q); al=p[...,3:].astype(np.float32)/255; d=cv2.distanceTransform((p[...,3]<128).astype(np.uint8),cv2.DIST_L2,5); o=np.empty((M*Q,M*Q,3),np.float32); o[:]=rgb(base); o[d<(RIM+LINE)*Q]=rgb(dark); o[d<RIM*Q]=rgb(rim)
    o=o*(1-al)+p[...,:3].astype(np.float32)*al; return np.uint8(cv2.resize(o,(M,M),interpolation=cv2.INTER_AREA)+.5)
@cape('4A1008','FFF1C4')
def fire(): return P('M0 215C-128 215 -188 128 -176 26C-168 -40 -132 -76 -128 -140C-98 -116 -84 -88 -80 -52C-62 -120 -42 -178 14 -240C8 -176 40 -142 62 -98C77 -122 80 -150 72 -184C132 -122 186 -42 180 45C174 142 120 215 0 215Z','E8380C')+P('M0 212C-88 212 -126 146 -112 72C-104 30 -78 8 -72 -36C-52 -18 -44 4 -42 26C-26 -26 -8 -72 22 -112C24 -66 46 -38 60 -4C70 -20 72 -36 70 -56C108 -14 124 40 118 92C110 160 72 212 0 212Z','FF9416')+P('M2 208C-48 208 -72 166 -60 118C-52 86 -30 70 -20 32C0 52 6 70 10 88C22 76 28 62 30 46C56 78 68 110 62 142C56 182 38 208 2 208Z','FFE679')
@cape('86C2E8','FFFFFF','143C66')
def ice():
    arm='M0 0V-215M0 -70L-44 -104M0 -70L44 -104M0 -118L-60 -164M0 -118L60 -164M0 -168L-32 -198M0 -168L32 -198'; g=lambda c,w:''.join(G(f'rotate({q*60})',P(arm,None,c,w)) for q in range(6))
    return g('143C66',37)+g('4FA8E0',28)+g('D4F1FF',9)+P(L([pol(40,q*math.pi/3) for q in range(6)]),'4FA8E0','143C66')+P(L([pol(21,q*math.pi/3) for q in range(6)]),'FFFFFF','143C66',3.5)
@cape('1A1040','E6D8FF')
def galaxy():
    def arm(t0,w0,c,s=None):
        a=[];b=[]
        for t in np.linspace(0,1,60): r=30+185*t; th=t0+t*4.3; w=w0*math.sin(math.pi*min(1,.12+t*.88))**.8; a.append(pol(r+w,th)); b.append(pol(r-w,th))
        return P(L(a+b[::-1]),c,s)
    return G('scale(.90 1.12) rotate(18)',O(0,0,222,'2B1A66'),*[arm(q*math.pi,33,'7A3FD8',K_)+arm(q*math.pi+.10,18,'C77BFF')+arm(q*math.pi+.16,6,'FFE3FF') for q in(0,1)],O(0,0,46,'FFB8E8'),O(0,0,24,'FFF6E0',None),*[O(*pol(r,a),q,'FFFFFF',None) for r,a,q in((150,.5,5),(185,1.9,6),(120,2.6,4),(196,3.6,5),(160,4.4,5),(196,5.5,6),(105,5.3,4),(196,.05,4),(170,2.75,4))])
@cape('5A1C92','FFF3CF')
def royal():
    cr='M-172 60L-200 -110L-104 -20L0 -190L104 -20L200 -110L172 60Q0 100 -172 60Z'
    return P(cr,'F2BE3A')+P('M0 -190L104 -20L200 -110L172 60Q88 80 0 80Z','D69A22',None)+P(cr,None)+P('M-176 78Q0 120 176 78L170 168Q0 212 -170 168Z','F7D56A')+''.join(O(x,y,q,'F7D56A') for x,y,q in((-200,-126,20),(0,-208,24),(200,-126,20)))+P('M0 -70L32 -14L0 42L-32 -14Z','D8203E')+P('M0 -70L32 -14L0 -14Z','FF7A8C',None)+''.join(O(s*104,16,16,'3A7BE8') for s in(-1,1))+''.join(O(x,y,14,'D8203E') for x,y in((-122,125),(-62,137),(0,141),(62,137),(122,125)))
@cape('C08A1E','FFF6D2','3E2604')
def gold():
    D='3E2604'; o=''
    for q in range(12):
        a=q*math.pi/6; r=(238,190)[q%2]; o+=P(L([pol(98,a-.235),pol(r,a),pol(98,a+.235)]),'FFD23E',D)+P(L([pol(98,a+.235),pol(r,a),pol(98,a)]),'E09A14',D,3)
    return o+O(0,0,112,'FFE27A',D)+O(0,0,86,'F2AE22',D)+''.join(P(L([pol(20,q*math.pi/4-.39),pol(76,q*math.pi/4),pol(20,q*math.pi/4+.39)]),'FFF3B8',D,3.5) for q in range(8))+O(0,0,20,'FFE27A',D)
@cape('2E1712','FFD9A8')
def lava():
    m='M-190 220L-62 -70L-34 -52L0 -74L34 -52L62 -70L190 220Z'
    return P('M-46 -60C-70 -130 -40 -170 -52 -228C-14 -206 -8 -176 -6 -150C6 -186 22 -206 50 -226C38 -170 72 -130 46 -60Z','FF7A14')+P('M-22 -62C-34 -106 -12 -124 -14 -160C10 -134 30 -112 22 -62Z','FFD84A')+''.join(O(x,y,q,'FF9A24') for x,y,q in((-98,-150,13),(96,-168,15),(-74,-206,9),(112,-104,9)))+P(m,'5A3A34')+P('M62 -70L190 220L60 220L34 -52Z','432824',None)+P(m,None)+P('M-34 -52L0 -74L34 -52C40 10 22 40 48 90C62 124 58 170 72 220L10 220C20 170 -2 150 -6 100C-16 130 -34 140 -36 220L-96 220C-84 150 -52 120 -48 70C-44 30 -40 0 -34 -52Z','FF5A10')+P('M-14 -40L6 -52C14 10 0 40 14 96C24 140 28 170 32 216',None,'FFD84A',11)+P('M-30 40C-34 100 -60 130 -66 214',None,'FFD84A',9)+P('M100 90L122 150L106 176M-118 130L-134 176L-124 206',None,K_,5)
@cape('1C2766','FFFBD6')
def thunder(): return P('M66 -232L-150 34L-26 34L-82 232L154 -58L22 -58Z','FFD21E')+P('M154 -58L-82 232L-26 34L6 34L72 -58Z','F09A10',None)+P('M66 -232L-150 34L-116 34L34 -166Z','FFF3A0',None)+P('M66 -232L-150 34L-26 34L-82 232L154 -58L22 -58Z',None)
@cape('0F5F94','F2FFFF')
def ocean():
    D='062A44'; return P('M-196 214C-206 90 -190 -70 -92 -154C10 -240 160 -216 190 -106C212 -26 164 40 100 38C132 14 138 -32 104 -52C62 -76 12 -44 12 12C12 78 78 122 196 128L196 214Z','2FA8DC',D,5)+P('M-196 214C-206 90 -190 -70 -92 -154C-30 -206 60 -216 120 -190C20 -190 -74 -130 -110 -30C-140 60 -132 150 -116 214Z','7FDDF4',None)+P('M-60 214C-92 90 -70 -40 10 -104M-6 214C-46 120 -44 20 14 -40',None,D,5)+P('M100 38C132 14 138 -32 104 -52C150 -56 170 -20 158 6C148 28 126 40 100 38Z','FFFFFF',D)+P('M-196 214L-196 176C-164 150 -132 150 -100 176C-68 202 -36 202 -4 176C28 150 60 150 92 176C124 202 160 202 196 176L196 214Z','FFFFFF',D)+P('M-196 214C-206 90 -190 -70 -92 -154C10 -240 160 -216 190 -106',None,D,5)+''.join(O(x,y,q,'FFFFFF',D) for x,y,q in((60,86,11),(98,84,7)))
def palm(x,y,h,l,D='3A1048'):
    o=P(f'M{x-9} {y}C{x-6} {y-h*.4:.0f} {x+l*.3:.0f} {y-h*.7:.0f} {x+l-5} {y-h}L{x+l+5} {y-h}C{x+l*.3+13:.0f} {y-h*.7:.0f} {x+10} {y-h*.4:.0f} {x+11} {y}Z',D,None)
    for a in(-170,-136,-100,-62,-24,8): o+=G(f'translate({x+l} {y-h}) rotate({a})',P('M0 0C30 -24 74 -20 100 16C70 4 34 6 0 0Z',D,None))
    return o
@cape('A83058','FFF3CC','2A0C34')
def sunset():
    e='<ellipse rx="190" ry="236"/>'; cols=('5A1C72','96286E','D8445C','F57A48','FFB04E'); return clip('u',e,*[f'<rect x="-200" y="{-240+k*66}" width="400" height="240" fill="#{c}"/>' for k,c in enumerate(cols)],O(0,20,112,'FFE98A','2A0C34'),*[f'<rect x="-120" y="{y}" width="240" height="{h}" fill="#F57A48"/>' for y,h in((36,7),(62,10),(90,13))],'<rect x="-200" y="112" width="400" height="140" fill="#7A2468"/>',*[f'<rect x="{-w}" y="{y}" width="{2*w}" height="8" rx="4" fill="#FFE98A"/>' for y,w in((128,84),(150,58),(172,72),(196,36))],palm(-122,236,270,38),palm(126,240,210,-30),P('M-200 200C-120 176 -60 196 0 226C60 200 130 184 200 200V260H-200Z','3A1048',None),P('M30 -150C40 -164 52 -162 60 -150C68 -162 80 -164 90 -150M-40 -178C-32 -190 -22 -188 -16 -178C-10 -188 0 -190 8 -178',None,'3A1048',6))+'<ellipse rx="190" ry="236" stroke="#2A0C34" stroke-width="5"/>'
def bloom(x,y,k,t=0,D='6A1636'): return G(f'translate({x} {y}) rotate({t}) scale({k})',*[G(f'rotate({q*72})',P('M0 -8C-50 -30 -66 -86 -32 -122C-20 -132 -8 -124 0 -106C8 -124 20 -132 32 -122C66 -86 50 -30 0 -8Z','FFF4F8',D,4.5/k),P('M0 -14C-20 -26 -24 -48 0 -70C24 -48 20 -26 0 -14Z','F7A3C0',None)) for q in range(5)],*[G(f'rotate({q*72+36})',P('M0 0V-42',None,D,3.5/k),O(0,-48,8,'FFC93C',D,2.5/k)) for q in range(5)],O(0,0,17,'E0457A',D,3.5/k))
@cape('F2A9C3','FFFFFF','6A1636')
def blossom():
    D='6A1636'; br='M-120 234C-96 150 -60 110 -30 50C6 -20 40 -80 92 -150'; tw='M-60 106C-110 70 -130 40 -140 -10M-16 24C40 40 80 60 120 100M30 -62C0 -110 -20 -140 -30 -186'; return P(br+tw,None,D,25)+P(br+tw,None,'8E5240',16)+bloom(-112,-26,.62,12)+bloom(106,116,.66,30)+bloom(100,-146,.62,0)+bloom(-42,-170,.56,20)+bloom(6,-10,.86,-8)+bloom(-76,136,.46,40)
@cape('17653A','E9F7C8')
def dragon():
    D='06200F'; o=''
    for y,n,s in((-150,1,1),(-112,2,1),(150,1,-1),(112,2,-1)):
        for j in range(n): x=(j-(n-1)/2)*118; o+=G(f'translate({x} {y}) scale(1 {s})',P('M-62 66C-62 0 -30 -48 0 -90C30 -48 62 0 62 66Z','2E9A56',D)+P('M0 -90C30 -48 62 0 62 66H0Z','1E7A42',None)+P('M-62 66C-62 0 -30 -48 0 -90C30 -48 62 0 62 66Z',None,D))
    eye='M-190 0C-116 -92 -40 -112 0 -112C40 -112 116 -92 190 0C116 92 40 112 0 112C-40 112 -116 92 -190 0Z'
    return o+P(eye,'FFC21F',D,6)+clip('e',f'<path d="{eye}"/>',O(0,0,104,'F58A12',D),O(0,0,72,'FFE36A',None),P('M-200 6C-116 -92 -40 -92 0 -92C40 -92 116 -92 200 6V-130H-200Z','0B3A1E',None))+P('M0 -100C34 -40 34 40 0 100C-34 40 -34 -40 0 -100Z',D,None)+O(-38,-36,13,'FFFFFF',None)+P(eye,None,D,6)
@cape('1B1030','E4CCFF')
def shadow(): return P('M70 -226A226 226 0 1 0 176 132A178 186 0 1 1 70 -226Z','A566F2')+clip('u','<path d="M70 -226A226 226 0 1 0 176 132A178 186 0 1 1 70 -226Z"/>',O(-168,-10,130,'C99BFF',None,0,210))+''.join(O(x,y,q,'7A3FD0',None) for x,y,q in((-126,-40,18),(-112,60,24),(-50,150,16),(-70,-124,12)))+P('M70 -226A226 226 0 1 0 176 132A178 186 0 1 1 70 -226Z',None)+star(100,-34,74,'F2E6FF')+star(160,-140,34,'F2E6FF')+star(66,74,30,'F2E6FF')
@cape('F47C9E','FFFFFF','6E0A2A')
def candy():
    D='6E0A2A'; o=P('M-10 100L10 100L16 330L-16 330Z','FFFFFF',D)+P('M-13 200L14 176L15 206L-14 230ZM-14 268L15 244L16 274L-15 298Z','F0325E',None)+P('M-10 100L10 100L16 330L-16 330Z',None,D)+O(0,-60,196,'FFFFFF',D)
    for q in range(8):
        p=[];z=[]
        for t in np.linspace(0,1,24): a=q*math.pi/4+t*1.5; p.append(pol(t*194,a)); z.append(pol(t*194,a+.39))
        o+=G('translate(0 -60)',P(L(p+z[::-1]),'F0325E',D,3))
    return o+O(0,-60,196,None,D,5.5)+P('M-150 -106A160 160 0 0 1 -70 -194',None,'FFFFFF',16)+P('M0 146C-30 110 -96 104 -100 150C-98 190 -30 186 0 156C30 186 98 190 100 150C96 104 30 110 0 146Z','FFD84A',D)+O(0,151,15,'FFB02E',D)
@cape('5AA6EC','FFFFFF','123C6E')
def rainbow():
    D='123C6E'; o=''
    for k,c in enumerate(('F0383C','FF9428','FFE03A','3CC858','3478F0','8A48E0')): q=196-k*24; o+=P(f'M{-q} 60V0A{q} {q} 0 0 1 {q} 0V60Z',c,D,4)
    o+=P('M-52 60V0A52 52 0 0 1 52 0V60Z','FFFFFF',D,4); cl='M-108 46C-150 46 -156 -8 -114 -16C-116 -62 -58 -78 -38 -48C-22 -100 58 -98 64 -40C104 -60 144 -18 118 16C122 40 106 46 88 46Z'
    dr=lambda x,y:P(f'M{x} {y}C{x+20} {y+30} {x+22} {y+54} {x} {y+56}C{x-22} {y+54} {x-20} {y+30} {x} {y}Z','7CC8FF',D)
    return o+''.join(dr(x,y) for x,y in((-140,116),(-92,150),(140,116),(92,150),(0,96),(-46,196),(46,196)))+G('translate(-112 70) scale(.80)',P(cl,'FFFFFF',D,5.5))+G('translate(112 70) scale(-.80 .80)',P(cl,'FFFFFF',D,5.5))
@cape('7A4C2A','FFF6E0','2C1608')
def paw():
    D='2C1608'; return ''.join(O(x,y,a,'F0C88C',D,5,b,t)+O(x-s*4,y+8,a*.62,'FFE9C4',None,0,b*.62,t) for x,y,a,b,t,s in((-150,-24,45,68,-22,-1),(-60,-140,48,78,-7,-1),(60,-140,48,78,7,1),(150,-24,45,68,22,1)))+P('M0 -36C66 -36 96 36 128 86C160 140 132 204 82 200C46 196 30 182 0 182C-30 182 -46 196 -82 200C-132 204 -160 140 -128 86C-96 36 -66 -36 0 -36Z','F0C88C',D,5)+P('M0 6C40 6 60 56 84 94C100 126 90 152 62 150C40 148 26 138 0 138C-26 138 -40 148 -62 150C-90 152 -100 126 -84 94C-60 56 -40 6 0 6Z','FFE9C4',None)
@cape('24480F','F0FFC4')
def toxic():
    D='0E2406'; dr='M0 -238C26 -158 158 -44 158 72C158 170 88 232 0 232C-88 232 -158 170 -158 72C-158 -44 -26 -158 0 -238Z'
    return P(dr,'8CE82A',D,5.5)+P('M0 -238C26 -158 158 -44 158 72C158 170 88 232 0 232C70 180 100 130 96 60C92 -40 20 -150 0 -238Z','5FB81A',None)+P(dr,None,D,5.5)+P('M-78 -40C-112 0 -124 40 -120 84',None,'E8FFB0',14)+P('M0 -36C66 -36 100 8 100 62C100 98 82 112 66 118L62 166H-62L-66 118C-82 112 -100 98 -100 62C-100 8 -66 -36 0 -36Z','F4FFDC',D,5)+''.join(O(s*42,64,27,D,None,0,31) for s in(-1,1))+P('M0 90L15 116H-15Z',D,None)+P('M-32 138V164M0 138V164M32 138V164',None,D,6)
@cape('4E2288','F6E4FF','22083C')
def crystal():
    D='22083C'; e=''
    for x,h,w,t,a,m,k in((-150,250,52,-32,'B06CEC','DDB0FF','7A38C0'),(150,250,52,32,'B06CEC','DDB0FF','7A38C0'),(-86,356,62,-16,'BE80F4','E8C4FF','8A44D0'),(88,340,62,17,'BE80F4','E8C4FF','8A44D0'),(0,440,78,0,'D09AFA','F6E4FF','9C56E0')):
        y=-h+w*.95; f=w*.30; e+=G(f'translate({x*.50} 206) rotate({t})',P(L([(-w*.55,0),(-w,y+34),(-f,y+58),(-f*.7,0)]),m,D),P(L([(-f*.7,0),(-f,y+58),(f,y+58),(f*.7,0)]),a,D),P(L([(w*.55,0),(w,y+34),(f,y+58),(f*.7,0)]),k,D),P(L([(-w,y+34),(0,-h),(-f,y+58)]),'FFFFFF',D),P(L([(-f,y+58),(0,-h),(f,y+58)]),m,D),P(L([(f,y+58),(0,-h),(w,y+34)]),a,D))
    return e
@cape('5C1020','FFE9D2','24040A')
def rose():
    D='24040A'; le='M0 0C30 -56 96 -70 150 -44C124 20 66 44 0 0Z'; lv=lambda t:G(t,P(le,'2E8C40',D,4.5),P('M0 0C30 -56 96 -70 150 -44Z','58B85E',None),P(le,None,D,4.5),P('M4 -1L138 -41',None,D,3.5))
    pet=lambda t,k,f:G(f'{t} scale({k})',P('M0 34C-88 30 -126 -34 -92 -84C-70 -112 -34 -112 -8 -122C30 -112 70 -112 92 -84C126 -34 88 30 0 34Z',f,D,4.5/k))
    return P('M-9 40C-12 120 0 180 -10 252L10 254C20 180 8 120 11 40Z','2E8C40',D)+lv('translate(4 196)')+lv('translate(-2 220) scale(-1 1)')+G('translate(0 -70) scale(.98)',*[pet(f'rotate({a}) translate(0 -62)',1,'B8162F') for a in(0,72,144,216,288)],*[pet(f'rotate({a}) translate(0 -38)',.80,'D82440') for a in(36,108,180,252,324)],*[pet(f'rotate({a}) translate(0 -20)',.56,'F04A60') for a in(10,130,250)],O(0,0,42,'D82440',D),P('M-24 14C-34 -20 8 -36 24 -10C34 14 4 28 -4 8',None,D,5))
def feather(l,w,f,D): return P(f'M0 0C{l*.25:.0f} {-w*.75:.0f} {l*.80:.0f} {-w*.70:.0f} {l:.0f} {w*.10:.0f}C{l*.82:.0f} {w*.62:.0f} {l*.30:.0f} {w*.55:.0f} 0 0Z',f,D,4)
@cape('DDE6F2','FFFFFF','4A3208')
def angel():
    D='4A3208'; w=''
    for q in range(8): t=q/7; w+=G(f'translate({10+40*(1-t):.0f} {-40+t*110:.0f}) rotate({-76+t*140:.0f})',feather(236-104*t,56-10*t,'F0B836',D))
    for q in range(6): t=q/5; w+=G(f'translate({8+32*(1-t):.0f} {-32+t*84:.0f}) rotate({-72+t*132:.0f})',feather(156-66*t,48-8*t,'FFDC74',D))
    for q in range(4): t=q/3; w+=G(f'translate({8+22*(1-t):.0f} {-24+t*56:.0f}) rotate({-66+t*118:.0f})',feather(88-28*t,38,'FFF8DC',D))
    return G('scale(.94 1.18)',w,G('scale(-1 1)',w))+O(0,-226,74,None,D,30,22)+O(0,-226,74,None,'FFD23E',20,22)
@cape('232328','F4F4F8')
def skull():
    e='M-128 -14C-124 -58 -76 -66 -46 -44C-24 -26 -30 22 -58 38C-92 52 -130 30 -128 -14Z'; cr='M0 -214C108 -214 176 -142 172 -44C170 0 150 22 146 48C142 72 122 78 96 82L88 116L-88 116L-96 82C-122 78 -142 72 -146 48C-150 22 -170 0 -172 -44C-176 -142 -108 -214 0 -214Z'
    bone=lambda t:G(f'translate(0 172) rotate({t})',P('M-178 -14C-186 -46 -230 -40 -224 -8C-246 4 -240 36 -212 34C-206 58 -176 48 -176 16L176 16C176 48 206 58 212 34C240 36 246 4 224 -8C230 -40 186 -46 178 -14Z','D4D4DE'))
    return bone(24)+bone(-24)+P('M-92 126L92 126C96 166 84 200 60 216C24 232 -24 232 -60 216C-84 200 -96 166 -92 126Z','E4E4EC')+P(cr,'F2F2F6')+P('M0 -214C108 -214 176 -142 172 -44C170 0 150 22 146 48C142 72 122 78 96 82L88 116H60C80 20 140 -80 40 -210Z','C4C4D2',None)+P(cr,None)+P(e,K_,None)+G('scale(-1 1)',P(e,K_,None))+P('M0 22C18 40 28 62 22 74C14 80 6 74 0 66C-6 74 -14 80 -22 74C-28 62 -18 40 0 22Z',K_,None)+P('M-60 92V116M-30 92V116M0 92V116M30 92V116M60 92V116M-60 128V158M-30 128V164M0 128V166M30 128V164M60 128V158',None,K_,7)+P('M52 -210L36 -168L62 -146L44 -108L58 -84',None,K_,6)
@cape('1C1C26','DDE4F4')
def web():
    n=8; pt=lambda q,k:(math.sin(k*2*math.pi/n)*q*.80,-math.cos(k*2*math.pi/n)*q); rg=lambda q:'M'+'%.1f %.1f'%pt(q,0)+''.join('Q%.1f %.1f %.1f %.1f'%(*pt(q*.78,k+.5),*pt(q,k+1)) for k in range(n))+'Z'; o=P(rg(240),'343446')+P(''.join('M0 0L%.1f %.1f'%pt(240,k) for k in range(n)),None,'C8D0E4',5)+''.join(P(rg(q),None,'C8D0E4',5) for q in(196,150,104,58)); l=''
    for s in(-1,1):
        for q in((22,-46,74,-110,52,-168),(30,-34,108,-80,132,-140),(30,-8,112,6,146,64),(24,10,84,66,96,150)): l+=f'M{s*q[0]} {q[1]}L{s*q[2]} {q[3]}L{s*q[4]} {q[5]}'
    return o+P(l,None,K_,22)+P(l,None,'E02440',12)+O(0,62,56,'D01832',K_,5,78)+O(0,-38,40,'D01832',K_,5)+P('M-24 20H24L0 62L24 104H-24L0 62Z',K_,None)+''.join(O(s*14,-58,7,'FFFFFF',None) for s in(-1,1))
def fir(x,y,h,w,f,lit,D):
    p=[(0,-h)]
    for k in range(4): v=-h+h*.88*(k+1)/4; q=w*.5*(k+1.2)/4.2; p+=[(q,v),(q*.5,v-h*.02)]
    p[-1]=(9,-h*.12); p+=[(9,0)]; m=[(-a,b) for a,b in p[:0:-1]]; return G(f'translate({x} {y})',P(L(p+m),f,D),P(L([(0,-h)]+[(a,b) for a,b in p[1:-1]]+[(0,-h*.12)]),lit,None),P(L(p+m),None,D))
@cape('3F7D66','F0FADF','0A2A1E')
def forest():
    D='0A2A1E'; e='<ellipse rx="190" ry="236"/>'; return clip('u',e,'<rect x="-200" y="-240" width="400" height="480" fill="#CFE9D6"/>',O(38,-96,74,'FFF6C8',D),P('M-200 40L-120 -50L-60 20L20 -60L110 30L200 -40V240H-200Z','86BFA6',D),P('M-200 110C-100 70 60 80 200 120V240H-200Z','4F9276',D),fir(-128,190,220,120,'2F7A58','246449',D),fir(134,196,250,130,'2F7A58','246449',D),fir(0,216,310,170,'1F5C42','174834',D),P('M-200 200C-100 176 100 176 200 206V250H-200Z','123C2C',D),P('M-110 -140C-100 -154 -88 -152 -80 -140C-72 -152 -60 -154 -50 -140M-150 -96C-142 -108 -132 -106 -126 -96C-120 -106 -110 -108 -102 -96',None,D,6))+f'<ellipse rx="190" ry="236" stroke="#{D}" stroke-width="5"/>'
@cape('CC1824','FFFFFF')
def racing():
    o=''; sh='M0 -236A190 236 0 0 1 0 236A190 236 0 0 1 0 -236Z'; ch=''.join(f'<rect x="{-200+50*i}" y="{-250+50*j}" width="50" height="50" fill="#{K_ if (i+j)%2 else "FFFFFF"}"/>' for i in range(8) for j in range(11))
    return clip('u',f'<path d="{sh}"/>',ch)+P(sh,None,K_,6)+O(0,0,140,'E02430',K_,6)+O(0,0,112,'FFFFFF',K_,5)+G('translate(0 6)',P('M34 -90L34 48L62 48L62 78L-52 78L-52 48L-12 48L-12 -42L-48 -26L-48 -62L4 -90Z',K_,None))
HE='M0 206C-76 134 -196 50 -196 -66C-196 -146 -146 -196 -92 -196C-50 -196 -16 -168 0 -126C16 -168 50 -196 92 -196C146 -196 196 -146 196 -66C196 50 76 134 0 206Z'
@cape('B63468','FFE8F0','4A0420')
def heart(): D='4A0420'; return G('scale(1 1.12)',P(HE,'F0305A',D,5.5),P('M92 -196C146 -196 196 -146 196 -66C196 50 76 134 0 206C60 100 150 20 140 -70C136 -130 120 -170 92 -196Z','BE1444',None),P(HE,None,D,5.5),P('M-150 -64C-152 -112 -124 -146 -88 -146',None,'FFD0DC',22),O(-146,-22,11,'FFD0DC',None))
@cape('6A7646','EFEBCB')
def camo():
    s=L([pol((244,112)[q%2],q*math.pi/5) for q in range(10)]); return clip('u',f'<path d="{s}"/>','<rect x="-260" y="-260" width="520" height="520" fill="#93A05A"/>',P('M-240 -90C-150 -120 -110 -60 -60 -70C-20 -78 -10 -130 40 -120C60 -80 20 -40 -30 -20C-90 0 -120 40 -240 10Z','45552E',None),P('M60 40C110 10 140 50 200 30L240 220H60C90 160 30 130 60 40Z','45552E',None),P('M-160 90C-110 60 -70 90 -40 60C0 40 30 70 10 110C-20 150 -80 130 -100 190L-220 200Z','A88A54',None),P('M60 -110C100 -100 120 -60 260 -90V-20C200 0 150 -30 110 -10C80 0 40 -50 60 -110Z','A88A54',None),P('M-40 -250C0 -200 -30 -170 30 -160C60 -170 50 -220 90 -260Z','1F2A18',None),P('M-30 -10C10 -30 60 -20 60 10C50 40 0 20 -20 40C-60 50 -60 10 -30 -10Z','1F2A18',None),P('M90 110C120 100 150 130 130 170C100 190 80 150 90 110ZM-190 -40C-160 -60 -130 -40 -140 -20C-160 0 -190 -10 -190 -40ZM-120 130C-90 120 -80 150 -100 170C-130 180 -140 150 -120 130Z','1F2A18',None))+P(s,None,K_,6)
@cape('1E2F66','EEF3FF','080F28')
def night():
    D='080F28'; e='<ellipse rx="190" ry="236"/>'; return clip('u',e,'<rect x="-200" y="-240" width="400" height="480" fill="#24407E"/>',O(48,-108,66,'FFF6D0',D),O(28,-124,13,'E2D49C',None),O(66,-88,18,'E2D49C',None),O(74,-134,8,'E2D49C',None),*[star(x,y,q,'FFFFFF',.2,None) for x,y,q in((-110,-120,20),(-50,-176,14),(-140,-50,13),(146,-34,15),(-40,-100,10))],P('M-250 200L-90 -50L70 200Z','5F80C2',D),P('M-90 -50L70 200H-60Z','4A68A8',None),P('M-90 -50L-138 26L-112 14L-94 40L-70 12L-42 26Z','FFFFFF',D),P('M-60 220L96 -20L260 220Z','6F92D4',D),P('M96 -20L260 220H120Z','5474B8',None),P('M96 -20L44 60L74 46L96 78L118 44L150 58Z','FFFFFF',D),P('M-200 150C-100 120 80 130 200 156V250H-200Z','16244E',D),*[fir(x,226,h,58,'0F1A3C','0B1430',D) for x,h in((-140,120),(-84,100),(-20,128),(40,96),(96,122),(146,104))])+f'<ellipse rx="190" ry="236" stroke="#{D}" stroke-width="5"/>'
# ---- the reward capes: their lettering stays as it was made, on one flat colour, in the middle
def picture(base,f,w,box=None,floor=.03,k=6,gain=1.2):
    im=cv2.cvtColor(cv2.imread(IN+f),cv2.COLOR_BGR2RGB); im=im[box[1]:box[3],box[0]:box[2]] if box else im; m=cv2.morphologyEx((im.max(2)>40).astype(np.uint8),cv2.MORPH_OPEN,np.ones((3,3),np.uint8)); y,x=np.nonzero(m); im=im[y.min():y.max()+1,x.min():x.max()+1]; h=round(w*im.shape[0]/im.shape[1]); im=np.clip(cv2.resize(im,(w,h),interpolation=cv2.INTER_AREA).astype(np.float32)/255*gain,0,1)
    o=np.empty((M,M,3),np.float32); o[:]=rgb(base)/255; a=np.clip((im.max(2)-floor)*k,0,1)[...,None]; y0,x0=(M-h)//2,(M-w)//2; o[y0:y0+h,x0:x0+w]=o[y0:y0+h,x0:x0+w]*(1-a)+im*a; return np.uint8(o*255+.5)
def scout():
    im=cv2.cvtColor(cv2.imread(IN+'scout.png'),cv2.COLOR_BGR2RGB).astype(int); m=((im[...,0]<140)&(im[...,1]>150)&(im[...,2]<150)).astype(np.uint8); n,l,st,_=cv2.connectedComponentsWithStats(m); m=np.isin(l,[i for i in range(1,n) if st[i,4]>60]); y,x=np.nonzero(m); m=np.pad(m[y.min():y.max()+1,x.min():x.max()+1],12).astype(np.float32)
    w=700*Q; h=round(w*m.shape[0]/m.shape[1]); m=cv2.GaussianBlur(cv2.resize(m,(w,h),interpolation=cv2.INTER_CUBIC),(0,0),13)>.42; z=np.zeros((M*Q,M*Q),bool); z[(M*Q-h)//2:(M*Q-h)//2+h,(M*Q-w)//2:(M*Q-w)//2+w]=m; d=cv2.distanceTransform((~z).astype(np.uint8),cv2.DIST_L2,5); o=np.empty((M*Q,M*Q,3),np.float32); o[:]=rgb('F6F8F6'); o[d<4*Q]=rgb('064A16'); o[z]=rgb('00E83A'); return np.uint8(cv2.resize(o,(M,M),interpolation=cv2.INTER_AREA)+.5)
LETTERS=dict(tm=lambda:picture('0E0C0C','tm.png',640,(470,262,1970,1212),gain=1.3),scout=scout,abb=lambda:picture('0B1030','abb.png',660,None,.05,7,1.12))
if __name__=='__main__':
    os.makedirs(OUT,exist_ok=True)
    for k in [*R,*LETTERS]:
        if ONLY and k not in ONLY: continue
        a=paint(*R[k]) if k in R else LETTERS[k](); np.save(f'{OUT}/c_{k}.npy',a); Image.fromarray(a).save(f'{OUT}/c_{k}.png'); d=np.abs(a.astype(int)-a[3,3]).max(2)>12; y,x=np.nonzero(d); print(f'{k}: emblem {x.max()-x.min()+1} x {y.max()-y.min()+1}, middle {(x.max()+x.min()+1)/2:.1f} {(y.max()+y.min()+1)/2:.1f}',flush=True)

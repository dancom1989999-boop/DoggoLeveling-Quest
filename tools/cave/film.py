# The film of the secret cinema: a shadow play drawn by us. 112 frames of 256 x 144 on one sheet of 2048 x 2016, 7 a second.
import cairosvg,io,math,numpy as np,sys
from PIL import Image
N=112; W,H=256,144; K=3
def lerp(a,b,t): return a+(b-a)*max(0,min(1,t))
def ease(t): t=max(0,min(1,t)); return t*t*(3-2*t)
def limb(x,y,a,l,w): return f'<line x1="{x:.1f}" y1="{y:.1f}" x2="{x+math.sin(a)*l:.1f}" y2="{y+math.cos(a)*l:.1f}" stroke="#0b0705" stroke-width="{w}" stroke-linecap="round"/>',(x+math.sin(a)*l,y+math.cos(a)*l)
def titan(x,g,ph,fall=0.,turn=0.,look=0.,jaw=0.):          # a giant that walks; fall: 0 stands .. 1 lies
    o='';bob=abs(math.sin(ph))*2
    hx,hy=x,g-46+bob; T=f'<g transform="rotate({fall*84:.1f} {x-10} {g})">'
    for s in(1,-1):
        a=math.sin(ph+(0 if s>0 else math.pi))*.5; k=max(0,-math.cos(ph+(0 if s>0 else math.pi)))*.7
        l,(kx,ky)=limb(hx,hy,a,23,10); o+=l; l,(fx,fy)=limb(kx,ky,a-k,22,8); o+=l; o+=f'<ellipse cx="{fx+4:.1f}" cy="{fy:.1f}" rx="7" ry="3" fill="#0b0705"/>'
    o+=f'<path d="M{hx-9} {hy+3} Q{hx-13} {hy-22} {hx-11} {hy-40} L{hx+12} {hy-40} Q{hx+13} {hy-18} {hx+8} {hy+3}Z" fill="#0b0705"/>'
    for s in(1,-1): a=math.sin(ph+(math.pi if s>0 else 0))*.55+(.3*look if s>0 else 0); l,(ex,ey)=limb(hx+1+s*8,hy-37,a+turn*1.7*(s>0),20,7); o+=l; l,_=limb(ex,ey,a+.35+turn*1.4*(s>0),20,6); o+=l
    X,Y=hx+4,hy-52; o+=f'<circle cx="{X:.1f}" cy="{Y:.1f}" r="11" fill="#0b0705"/><path d="M{X+2} {Y+3} l12 {2-jaw*2} l-1 3 l-10 {1+jaw*5}Z" fill="#0b0705"/><path d="M{X+4} {Y+4} l9 {1-jaw} l-8 {2+jaw*3}Z" fill="#E9B36A" opacity="{.25+jaw*.75}"/><circle cx="{X+5}" cy="{Y-2}" r="1.5" fill="#F6D28F"/><path d="M{X-11} {Y-3} q3 -12 15 -9 q-8 2 -10 7 q-3 6 -2 9Z" fill="#0b0705"/>'
    return T+o+'</g>'
def scout(x,y,r,cape=0.,blade=1,s=1.):
    return f'<g transform="translate({x:.1f} {y:.1f}) rotate({r:.1f}) scale({s})"><circle cx="0" cy="-6.5" r="2.4" fill="#0b0705"/><path d="M-2 -4 L2 -4 L2 3 L-2 3Z" fill="#0b0705"/><path d="M-1.5 -4 Q-9 {-2+cape} -13 {1+cape*2} Q-8 4 -1.5 3Z" fill="#0b0705"/><path d="M-1 3 L-5 9 M1 3 L-1 10" stroke="#0b0705" stroke-width="1.9" stroke-linecap="round"/>'+('<path d="M1 -2 L12 -8 M1 -1 L13 -3" stroke="#0b0705" stroke-width="1.1"/>' if blade else '')+'</g>'
def dog(x,y,ph,s=1.):
    w=math.sin(ph)*2.5; return f'<g transform="translate({x:.1f} {y:.1f}) scale({s})"><path d="M-12 -12 Q0 -16 9 -13 L10 -19 L13 -15 L18 -15 Q20 -12 16 -10 L11 -7 Q10 -3 8 -3 L-10 -4 Q-14 -6 -12 -12Z" fill="#0b0705"/><path d="M-11 -11 Q-18 -14 -19 {-20+w:.1f}" stroke="#0b0705" stroke-width="2.4" fill="none" stroke-linecap="round"/><path d="M-9 -5 L{-10+w:.1f} 0 M-5 -5 L{-5-w:.1f} 0 M5 -5 L{5+w:.1f} 0 M8 -5 L{9-w:.1f} 0" stroke="#0b0705" stroke-width="2.6" stroke-linecap="round"/></g>'
def houses(sh,far):
    r=np.random.default_rng(3+far); o=''; x=-40-sh%400
    c='#8A5A2C' if far else '#3A2110'
    while x<320: w=r.uniform(20,38); h=r.uniform(18,34)+far*16; o+=f'<path d="M{x:.1f} 128 V{128-h:.1f} L{x+w/2:.1f} {128-h-14:.1f} L{x+w:.1f} {128-h:.1f} V128Z" fill="{c}"/>'+(f'<rect x="{x+w*.3:.1f}" y="{134-h:.1f}" width="4" height="5" fill="#F3C577"/>' if not far else ''); x+=w+r.uniform(2,12)
    return o
def frame(i):
    t=i/7.; b=''; sky=('#F3CE8C','#C8833B')
    def card(a,sub='',k=1.): return f'<rect width="{W}" height="{H}" fill="#120B07"/><rect x="10" y="10" width="{W-20}" height="{H-20}" fill="none" stroke="#C79A55" stroke-width="1.2"/><rect x="13" y="13" width="{W-26}" height="{H-26}" fill="none" stroke="#C79A55" stroke-width=".5"/><g opacity="{k:.2f}"><text x="{W/2}" y="{72 if sub else 78}" font-family="DejaVu Serif" font-size="17" font-weight="bold" text-anchor="middle" fill="#F0D6A2">{a}</text><text x="{W/2}" y="92" font-family="DejaVu Serif" font-size="9" text-anchor="middle" fill="#C79A55">{sub}</text></g>'
    def back(sh=0.): return f'<rect width="{W}" height="{H}" fill="url(#s)"/><circle cx="190" cy="44" r="20" fill="#FBE7B9"/>'+houses(sh*.3,1)+houses(sh,0)+f'<rect y="127" width="{W}" height="20" fill="#0b0705"/>'
    if i<21:                                               # 3, 2, 1
        n=3-i//7; a=(i%7)/7*360; x,y=W/2+90*math.sin(math.radians(a)),H/2-90*math.cos(math.radians(a)); b=f'<rect width="{W}" height="{H}" fill="#D9B883"/><path d="M{W/2} {H/2} L{W/2} {H/2-90} A90 90 0 {1 if a>180 else 0} 1 {x:.1f} {y:.1f}Z" fill="#B98F56"/><circle cx="{W/2}" cy="{H/2}" r="50" fill="none" stroke="#3a2413" stroke-width="2"/><circle cx="{W/2}" cy="{H/2}" r="44" fill="none" stroke="#3a2413" stroke-width="1.2"/><path d="M0 {H/2}H{W}M{W/2} 0V{H}" stroke="#3a2413" stroke-width="1"/><text x="{W/2}" y="{H/2+20}" font-family="DejaVu Sans" font-size="56" font-weight="bold" text-anchor="middle" fill="#1d1108">{n}</text>'
    elif i<33: b=card('The Giant and the Dog','a shadow play',ease((i-21)/3)*ease((33-i)/3))
    elif i<56:                                             # he walks through the town
        u=(i-33)/23; b=back(u*60)+titan(lerp(-20,112,u),128,u*13,jaw=max(0,math.sin(u*20))*.6)+dog(lerp(40,196,u),127,i*2.2,1.)
    elif i<70:                                             # the dog barks, he bends to it
        u=(i-56)/14; b=back(60)+titan(112,128,0,fall=.18*ease(u*1.5),turn=ease(u*1.6),look=1,jaw=ease(u*2))+dog(196+math.sin(i*3)*1.5,127-abs(math.sin(i*2.4))*4,0,1.)+''.join(f'<path d="M{217+k*6} {106-k*3} q4 6 0 12" stroke="#0b0705" stroke-width="1.6" fill="none"/>' for k in range(3) if i%3>=k)
    elif i<86:                                             # a scout on her cords, round behind him
        u=(i-70)/16; a=ease(u); x=lerp(262,100,a); y=20+46*math.sin(a*2.6); hx,hy=118+4,62
        b=back(60)+titan(112,128,0,fall=.18,turn=1,look=1,jaw=1)+dog(196,127,0)+f'<path d="M{x:.1f} {y:.1f} L{lerp(150,96,a):.1f} {lerp(2,40,a):.1f}" stroke="#0b0705" stroke-width=".8"/>'+scout(x,y,-30+a*-60,math.sin(i)*2)
        if u>.86: b+=f'<path d="M84 74 Q104 56 128 58" stroke="#FFF6DC" stroke-width="{3.5-(u-.86)*10:.1f}" fill="none"/>'
    elif i<99:                                             # he falls
        u=(i-86)/13; f=ease(u*1.15)**1.6; b=back(60)+(f'<g transform="translate({math.sin(i*3)*2*(u>.8):.1f} 0)">' )+titan(112,128,0,fall=.18+.82*f*-1.-.18*f if False else lerp(.18,-1.02,f),jaw=.4)+'</g>'+dog(196,127,i*1.3)+scout(lerp(96,188,ease(u)),lerp(60,116,ease(u))-20*math.sin(u*3.14),0,math.sin(i)*2)
        if u>.75: b+=''.join(f'<circle cx="{20+k*17}" cy="{126-abs(math.sin(k*2.1))*10*(u-.7)*4:.1f}" r="{5+k%3*2}" fill="#C79A55" opacity=".7"/>' for k in range(7))
    else: u=(i-99)/13; b=card('The End','good dog',ease(u*4)*ease((1-u)*5)) if i>103 else back(60)+titan(112,128,0,fall=-1.02)+dog(196,127,i*2)+scout(183,117,0,0,0)+f'<path d="M205 104 q-3 -5 -6 -1 q0 4 6 7 q6 -3 6 -7 q-3 -4 -6 1" fill="#A32018"/>'
    return f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" width="{W*K}" height="{H*K}"><defs><linearGradient id="s" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="{sky[1]}"/><stop offset="1" stop-color="{sky[0]}"/></linearGradient></defs>{b}</svg>'
r=np.random.default_rng(1); yy,xx=np.mgrid[0:H,0:W]; vig=1-.45*np.clip(np.hypot((xx-W/2)/(W/2),(yy-H/2)/(H/2))-.55,0,1); O=Image.new('RGB',(2048,2048))
for i in range(N):
    a=np.array(Image.open(io.BytesIO(cairosvg.svg2png(frame(i).encode()))).convert('RGB').resize((W,H),Image.LANCZOS)).astype(float); j=int(r.integers(-1,2)); a=np.roll(a,j,0); a*=(vig*(1+r.normal()*.035))[...,None]; a+=r.normal(size=(H,W,1))*5
    for _ in range(int(r.integers(0,3))): x=int(r.integers(0,W)); a[:,x]=a[:,x]*.75+50
    for _ in range(int(r.integers(0,4))): x,y=int(r.integers(2,W-3)),int(r.integers(2,H-3)); a[y:y+2,x:x+2]*=.25
    O.paste(Image.fromarray(np.uint8(np.clip(a,0,255))),(i%8*W,i//8*H))
O.save(sys.argv[1],quality=86); print(O.size)

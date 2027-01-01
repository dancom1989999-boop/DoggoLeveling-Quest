# The start house of Fight for Shiganshina: a plain timber house of our own. Its door looks along +x, to the main road. Same lines as village.txt
L=["# the house where Fight for Shiganshina begins. Made by quest/tools/shigan.py. b x y z  half sizes  turn  colour  1 = solid  name"]
def b(x,y,z,hx,hy,hz,c,s=0,rx=0,ry=0,rz=0): L.append('b '+' '.join('%g'%round(v,3) for v in (x,y,z,hx,hy,hz,rx,ry,rz))+f' {c} {s} -')
W,D,H=6.0,5.0,3.3; T=.15; STONE,PLA,OAK,DARK,FLOOR,ROOF='77736A','B3A98F','5B4430','43311F','8A6A46','6E4B3B'
b(0,-.14,0,W+.2,.24,D+.2,STONE,1); b(0,.105,0,W-T,.02,D-T,FLOOR)
for i in range(-5,6): b(0,.127,i*.86,W-T,.004,.02,DARK)
def wall(ax,at,lo,hi,holes):                      # ax 0: runs along x at z=at; 1: runs along z at x=at. holes: (from,to,low,high)
    def piece(a,c,y0,y1):
        if c-a<.02 or y1-y0<.02: return
        m,h=(a+c)/2,(c-a)/2; y,hy=(y0+y1)/2,(y1-y0)/2
        b(*((m,y,at,h,hy,T) if ax==0 else (at,y,m,T,hy,h)),PLA,1)
    x=lo
    for a,c,y0,y1 in sorted(holes): piece(x,a,0,H); piece(a,c,0,y0); piece(a,c,y1,H); x=c
    piece(x,hi,0,H)
    for a,c,y0,y1 in holes:                       # frames, and a cross in the windows
        for e in (a,c): b(*((e,(y0+y1)/2,at,.07,(y1-y0)/2+.07,T+.05) if ax==0 else (at,(y0+y1)/2,e,T+.05,(y1-y0)/2+.07,.07)),OAK)
        for e in (y1,)+((y0,) if y0>.3 else ()): b(*(((a+c)/2,e,at,(c-a)/2+.14,.07,T+.07) if ax==0 else (at,e,(a+c)/2,T+.07,.07,(c-a)/2+.14)),OAK)
        if y0>.3:
            b(*(((a+c)/2,(y0+y1)/2,at,.03,(y1-y0)/2,.03) if ax==0 else (at,(y0+y1)/2,(a+c)/2,.03,(y1-y0)/2,.03)),OAK); b(*(((a+c)/2,(y0+y1)/2,at,(c-a)/2,.03,.03) if ax==0 else (at,(y0+y1)/2,(a+c)/2,.03,.03,(c-a)/2)),OAK)
wall(1,W,-D,D,[(-1.1,1.1,.1,2.6),(-3.9,-2.4,1.1,2.3),(2.4,3.9,1.1,2.3)]); wall(1,-W,-D,D,[(-.8,.8,1.1,2.3)])
wall(0,D,-W,W,[(-3.2,-1.6,1.1,2.3),(1.6,3.2,1.1,2.3)]); wall(0,-D,-W,W,[(1.4,3,1.1,2.3)])
for x in (-W,W):
    for z in (-D,D): b(x,H/2,z,.2,H/2,.2,OAK)
for z in (-D,D): b(0,H,z,W+.2,.13,.2,OAK)
for x in (-W,W): b(x,H,0,.2,.13,D+.2,OAK)
import math
R=3.4; an=math.degrees(math.atan2(R,D+.5)); ln=math.hypot(R,D+.5)/2+.1
for s in (-1,1): b(0,H+R/2+.05,s*(D+.5)/2,W+.6,.09,ln,ROOF,1,rx=s*an)
for s in (-1,1):                                  # the gables, in steps behind the roof
    for i in range(26): y=H+.13+i*.125; b(s*W,y+.0625,0,T-.02,.0625,max(.1,(D+.5)*(1-(y+.125-H)/R)-.02),PLA,0)
    b(s*(W+.03),H+R/2,0,T,R/2-.05,.1,OAK)
for x in (-3,0,3): b(x,H-.02,0,.13,.13,D,DARK)      # beams under the ceiling
b(0,H+.14,0,W-T,.03,D-T,FLOOR)
b(6.75,.0,1.45,.03,1.25,.5,OAK,0) if 0 else None
b(W+.62,1.35,1.28,.55,1.2,.05,OAK,0,ry=-8); b(7.0,-.1,0,.8,.12,1.3,STONE,1)      # the open door, and a step
b(-.4,.86,.2,1.15,.05,.6,OAK,1); [b(-.4+x,.45,.2+z,.06,.4,.06,DARK) for x in(-1,1) for z in(-.45,.45)]
for z in(-.75,1.15): b(-.4,.5,z,1.05,.04,.2,OAK,1); b(-1.2,.28,z,.05,.2,.16,DARK); b(.4,.28,z,.05,.2,.16,DARK)
b(-.7,.97,.1,.14,.06,.14,'A65B3A'); b(.05,.99,.35,.06,.08,.06,'C9C2B4'); b(.3,.93,.0,.16,.02,.12,'C79A5B')
for z in(-3.6,3.6): b(-4.7,.42,z,1,.28,.62,OAK,1); b(-4.65,.76,z,.95,.07,.58,'C8BFA8'); b(-5.4,.88,z,.22,.08,.45,'EDE6D6'); b(-4.35,.84,z,.62,.04,.6,'5F6F58'); b(-5.72,.75,z,.05,.55,.65,DARK)
b(-1.2,1.0,-4.55,.7,.9,.28,DARK,1); [b(-1.2,y,-4.24,.66,.02,.03,OAK) for y in(.5,1.0,1.5)]
b(4.2,.6,-4.3,.75,.5,.5,STONE,1); b(4.2,.62,-3.78,.35,.3,.03,'2A2522'); b(4.2,.45,-3.74,.25,.08,.02,'D9762B'); b(4.2,2.4,-4.6,.4,1.3,.28,STONE,1)
b(3.2,.16,2.9,.75,.035,.75,DARK); [b(3.2+x,.2,2.9,.1,.015,.72,OAK) for x in(-.5,-.17,.17,.5)]; b(3.2,.235,2.35,.12,.02,.04,'8F9299')      # a hatch in the floor
b(.1,2.55,.2,.02,.6,.02,DARK); b(.1,1.95,.2,.12,.14,.12,'F2C46A')                                                                 # a lamp
open('/root/x/quest/src/shigan.txt','w').write('\n'.join(L)+'\n'); open('/root/x/DoggoMods-1.0.0/source/mods/DoggoGames/art/shigan.txt','w').write('\n'.join(L)+'\n'); print(len(L),'lines')

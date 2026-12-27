# What grows on the Mountain Titan: a forest, rocks, a waterfall and a hut on its back, moss on its head, and the roots that protect it.
# It is put on the game's own titan. 1 = one metre on a titan of size 1. Groups: b upper back, h head, u v upper arms, r a knot of roots around a knee, e one around an elbow, K the slab over its nape.
import random, math, sys
random.seed(11)
L=[]
def p(s,g,x,y,z,sx,sy,sz,c,rx=0,ry=0,rz=0): L.append(f"{s} {g} {x:.3f} {y:.3f} {z:.3f} {sx:.3f} {sy:.3f} {sz:.3f} {rx:.1f} {ry:.1f} {rz:.1f} {c}")
GR=['4E8B3A','5FA045','3F7431','6FB04E']; RO=['7D7F86','6A6C74','90929A','5B5D66']; BA='6B4A2E'; PI=['2F6B3A','3C7F45','275A31']; LE=['E08A2C','D9A53A','C4572B','7FB04A']
def rock(g,x,y,z,s,n=3):
    for i in range(n): f=lambda:random.uniform(-.3,.3)*s; p('b',g,x+f(),y+f(),z+f(),s*random.uniform(.55,1),s*random.uniform(.5,.9),s*random.uniform(.55,1),random.choice(RO),random.uniform(-35,35),random.uniform(0,90),random.uniform(-35,35))
def tilt(rx,rz,d):                                       # where "up by d" goes after turning by rx, rz
    a,b=math.radians(rx),math.radians(rz); x,y,z=-math.sin(b)*d,math.cos(b)*d,0; return x,y*math.cos(a)-z*math.sin(a),y*math.sin(a)
def pine(g,x,y,z,h,rx,rz=0):
    c=random.choice(PI); dx,dy,dz=tilt(rx,rz,1); at=lambda k:(x+dx*h*k,y+dy*h*k,z+dz*h*k)
    p('b',g,*at(.12),.035*h/.6,.16*h,.035*h/.6,BA,rx,0,rz)
    for k,w,q in((.36,.27,.2),(.58,.21,.18),(.8,.14,.17)): p('c',g,*at(k),w*h,q*h,w*h,c,rx,random.uniform(0,60),rz)
def tree(g,x,y,z,h,rx,rz=0):
    c=random.choice(LE); dx,dy,dz=tilt(rx,rz,1); p('b',g,x+dx*h*.25,y+dy*h*.25,z+dz*h*.25,.03,.27*h,.03,BA,rx,0,rz)
    for i in range(3): f=lambda:random.uniform(-.13,.13)*h; p('s',g,x+dx*h*.68+f(),y+dy*h*.68+f(),z+dz*h*.68+f(),.22*h,.2*h,.22*h,c)
# ---- the hill on its back ----
p('s','b',0,.12,-.42,.86,.72,.3,GR[0]); p('s','b',-.32,-.3,-.4,.5,.55,.26,GR[2]); p('s','b',.36,-.25,-.4,.5,.5,.27,GR[1]); p('s','b',0,.5,-.3,.72,.3,.34,GR[3]); p('s','b',0,-.75,-.34,.55,.45,.2,GR[0])
for x,y,z,s in((-.62,.2,-.45,.17),(.66,.05,-.46,.18),(.1,-.35,-.62,.14),(-.2,.62,-.36,.13),(.45,.62,-.3,.14),(-.45,-.62,-.5,.15),(.3,-.85,-.46,.14),(0,.02,-.7,.16)): rock('b',x,y,z,s)
for x,y,z,h,rx,rz in((-.42,.48,-.52,.72,-38,14),(-.12,.56,-.56,.9,-34,3),(.26,.5,-.55,.78,-36,-8),(.52,.36,-.55,.62,-42,-18),(-.6,.02,-.6,.6,-55,20),(-.3,.12,-.68,.74,-52,8),(.34,.04,-.68,.7,-54,-10),(.64,-.22,-.58,.52,-60,-20),(-.5,-.4,-.6,.52,-66,16),(.2,-.62,-.58,.5,-70,-6),(-.12,-.72,-.54,.46,-72,4)): pine('b',x,y,z,h,rx,rz)
for x,y,z,h,rx,rz in((.06,.3,-.68,.58,-45,-2),(-.72,.34,-.44,.5,-30,26),(.76,.24,-.44,.5,-32,-28),(-.02,-.2,-.72,.46,-60,0)): tree('b',x,y,z,h,rx,rz)
for k in range(9): p('s','b',.12+.05*math.sin(k*1.4),.36-.17*k,-.735+.018*abs(k-3)+(.02*k if k>5 else 0),.075,.11,.03,'9ED8F2' if k%3 else 'D8F3FF')     # a waterfall
p('s','b',.12,.44,-.66,.17,.05,.12,'5FB4E0')
# a hut with a light in its window
hx,hy,hz=-.28,.68,-.2; p('b','b',hx,hy,hz,.115,.085,.1,'B98A52'); p('b','b',hx-.055,hy+.12,hz,.1,.018,.125,'7A3B2A',0,0,38); p('b','b',hx+.055,hy+.12,hz,.1,.018,.125,'8A4430',0,0,-38); p('b','b',hx,hy+.01,hz-.1,.03,.03,.008,'FFD56A'); p('b','b',hx+.07,hy+.17,hz+.04,.02,.05,.02,'6A6C74')
# ---- head: moss for hair, a small tree, a beard of roots ----
for i in range(26):
    a=random.uniform(0,2*math.pi); r=random.uniform(.0,.36); p('s','h',math.cos(a)*r*.88,.76-1.9*r*r+random.uniform(-.02,.02),math.sin(a)*r-.04,random.uniform(.09,.14),random.uniform(.05,.09),random.uniform(.09,.14),random.choice(GR))
pine('h',.05,.82,-.05,.46,-4,3); tree('h',-.16,.78,.02,.32,6,14); rock('h',.22,.74,-.08,.08,2)
for i in range(13): x=-.24+.04*i; p('c','h',x,-.01-.05*math.cos((i-6)/4),.36-.5*x*x,.035,random.uniform(.1,.2),.03,random.choice(GR+[BA]),180,0,random.uniform(-6,6))
# ---- shoulders ----
for g,s in(('u',-1),('v',1)):
    rock(g,.02*s,.02,-.05,.27,4); rock(g,0,.4,-.02,.2,3)
    for i in range(6): p('s',g,random.uniform(-.2,.2),random.uniform(-.1,.5),random.uniform(-.28,.05),.12,.08,.12,random.choice(GR))
# ---- a knot of roots around a knee or an elbow, with sap that glows ----
for t,(r,y) in enumerate(((.36,-.17),(.4,0),(.36,.17))):
    for k in range(12):
        a=k/12*2*math.pi+t*.3; p('b','r',math.cos(a)*r,y+.07*math.sin(a*2+t),math.sin(a)*r,.075,.07,.115,random.choice(['6B4A2E','7D5836','59391F']),0,-math.degrees(a),20*math.cos(a*2+t))
for k in range(7): a=k/7*2*math.pi+.2; p('c','r',math.cos(a)*.42,.1+.16*math.sin(a*3),math.sin(a)*.42,.05,.2,.05,'7D5836',50*math.sin(a),0,-50*math.cos(a))
for k in range(5): a=k/5*2*math.pi; p('s','r',math.cos(a)*.45,.05*math.sin(a*2),math.sin(a)*.45,.085,.1,.085,'FFB52E')
for q in [l.split() for l in L if l[2]=='r']:            # the same around an elbow, thinner and longer
    x=[float(v) for v in q[2:11]]; p(q[0],'e',x[0]*.62,x[1]*.9,x[2]*.62,x[3]*.66,x[4]*.8,x[5]*.66,q[11],*x[6:9])
L=[l if l[2]!='r' else ' '.join([*l.split()[:2],*(f'{float(v)*k:.3f}' for v,k in zip(l.split()[2:8],(.8,1.1,.8,.8,1,.8))),*l.split()[8:]]) for l in L]
# ---- the stone slab over its nape ----
p('b','K',0,0,0,.27,.3,.07,RO[0]); p('b','K',.02,.02,-.03,.21,.24,.07,RO[2],0,0,8); p('b','K',-.03,-.04,-.05,.13,.15,.07,RO[1],0,0,-14)
for x,y in((-.18,.2),(.2,.12),(-.1,-.22),(.16,-.18)): p('s','K',x,y,-.08,.09,.07,.05,random.choice(GR))
open(sys.argv[1],'w').write("# What grows on the Mountain Titan, made by tools/mountain.py of the Quest version. The same way of writing as pets.txt.\npet mountain|Mountain Titan|walk|0|0\n"+'\n'.join(L)+'\n'); print(len(L),'parts')

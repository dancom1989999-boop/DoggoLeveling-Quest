# Porco again: a real gallop, a walk with weight in it, a bite as he lands, a bite in the air, and a swing around a trunk. The rest is as moves.py has it.
from moves import *
import moves as M_
# On all fours he stands on his fingers, not on flat hands: the palm is up, the fingers lie on the ground
for sd,s_,z in(('L',-1,1.05),('R',1,1.45)): GUARD.update({sd+'H':(s_*1.05,.62,z-.35),sd+'F':(s_*.08,-.62,1),sd+'c':-22,sd+'K':(s_*.55,.1,1),sd+'E':(s_*.8,.2,-1)})
G0=M_.G0=GUARD;GRIP=(-.62,-22)
RUNT,RUNG,RUND=.52,13.4,.22
def paw(d,sd,s,x,y,z,gone,h):
    """One hand of a runner: gone = how far through its time on the ground, h = through the air (one of them is None)."""
    if h is None: t=sst(gone,.45,1);d[sd+'H']=(s*x,.60+.42*t+.10*(1-sst(gone,0,.2)),z);d[sd+'F']=(s*.05,-.55-1.1*t-.0*gone,1);d[sd+'c']=-20-22*t;d[sd+'N']=(0,-1,-.55-1.1*t)
    else:
        b=S(np.pi*h);f=sst(h,.45,.95);dn=1.65+1.6*S(np.pi*min(1,h*1.6))*(1-f)-1.1*f;d[sd+'H']=(s*(x+.16*b),.60+.42*(1-sst(h,0,.3))+.10*sst(h,.8,1)+y,z);d[sd+'F']=(s*.05,-dn,1-1.3*S(np.pi*min(1,h*1.5))*(1-f));d[sd+'N']=(0,-1+1.0*S(np.pi*min(1,h*1.5))*(1-f),-dn);d[sd+'c']=-42+80*S(np.pi*min(1,h*1.35))*(1-sst(h,.7,1))+22*sst(h,.6,1)
def run(u):
    """The gallop of a big cat: hind left, hind right, stretched out in the air, hand right, hand left, gathered in the air."""
    d=but(GUARD);R=RUNG*RUND;w=lambda x:np.cos(TAU*(u-x));st_=w(.36);hop=np.cos(2*TAU*(u-.36))            # .36 stretched, .86 gathered
    d.update(hip=(.05*S(TAU*u),3.12+.09*hop-.08*w(.70),-1.35+.10*st_),turn=(83+5*S(TAU*(u-.42)),3*w(.15),2.5*w(.2)),back=(9-19*st_,-6*w(.6),-3*w(.6)),look=(5-2*st_,0,-1.5*w(.6)),jaw=9+4*w(.5))
    for sd,s,ph in(('L',-1,.0),('R',1,.11)):                        # the hind feet come down one after the other, outside of where his hands were
        z,y,k=cyc(u,ph,RUND,R,.42);h=max(k,0);b=S(np.pi*h);gone=((u-ph)%1)/RUND;back=S(np.pi*min(1,h/.62))*(h<.62)
        d[sd+'B']=(s*(.62+.26*b),.14+y,-1.30+z-.55*back)
        d[sd+'T']=(18+46*sst(gone,.35,1) if k<0 else 64+34*S(np.pi*min(1,h*1.3))-46*sst(h,.4,1),s*8,0);d[sd+'f']=1 if k<0 else 1-.9*b
        d[sd+'K']=(s*.62,-.25*b,1)
    for sd,s,ph in(('R',1,.47),('L',-1,.61)):                       # then his hands: he reaches far ahead and pulls the ground back under him
        z,y,k=cyc(u,ph,RUND,R,.80);h=max(k,0);paw(d,sd,s,.74,y,.85+z+.55*sst(h,.5,.82)*(1-sst(h,.82,1)),((u-ph)%1)/RUND,None if k<0 else h);d[sd+'E']=(s*(.55+.3*S(np.pi*h)),.1,-1)
    return d
WALKT,WALKG,WALKD=.9667,5.6,.62
def walk(u):
    """He prowls: long steps, his shoulders go up and down by turns, his head stays still."""
    d=but(GUARD);R=WALKG*WALKD;a=S(TAU*u);c=np.cos(TAU*u)
    d.update(hip=(.12*S(TAU*(u-.06)),2.98+.05*S(2*TAU*u+.6),-1.45),turn=(82,-6*c,4*a),back=(9,10*np.cos(TAU*(u-.08)),-8*S(TAU*(u-.08))),look=(5+1.2*S(2*TAU*u),-2*c,0),jaw=6+2*a)
    for sd,s,ph in(('L',-1,.0),('R',1,.5)):
        z,y,k=cyc(u,ph,WALKD,R,.42);h=max(k,0);gone=((u-ph)%1)/WALKD;tp=22+32*(k<0)*np.clip((gone-.55)/.45,0,1)**1.5
        if k>=0: tp=54+34*S(np.pi*min(1,h*1.35))-32*sst(h,.45,1)
        d[sd+'B']=(s*(.70+.10*S(np.pi*h)),.14+y,-1.75+z);d[sd+'T']=(tp,s*9,0);d[sd+'f']=1 if k<0 else 1-.6*S(np.pi*h);d[sd+'K']=(s*.5,0,1)
        z,y,k=cyc(u,(ph+.26)%1,WALKD,R*.92,.45);h=max(k,0);paw(d,sd,s,.86,y,.50+z,((u-ph-.26)%1)/WALKD,None if k<0 else h);d[sd+'E']=(s*(.6+.2*S(np.pi*h)),.1,-1)
    return d
HIT=.34                                                             # when his feet are down and his teeth shut
def pounce():
    """Out of the air right into the bite: his hands grab, his mouth is wide open, and it shuts just as he comes down. Then he tears at it once."""
    g=3.0;e=sh(G0,g);T=1.25;I=np.interp
    p=dict(hip=[(.14,(0,3.1,.75)),(.27,(0,2.75,1.6)),(HIT,(0,2.35,1.95)),(.42,(0,2.08,1.85)),(.60,(0,2.45,1.45)),(.74,(0,2.30,1.75)),(.92,(0,2.5,1.65)),(T,e['hip'])],
        turn=[(.14,(66,0,0)),(.27,(72,0,0)),(HIT,(86,0,0)),(.42,(92,0,0)),(.60,(76,0,0)),(.74,(84,0,0)),(T,G0['turn'])],back=[(.14,(-16,0,0)),(.27,(-4,0,0)),(HIT,(20,0,0)),(.42,(28,0,0)),(.60,(8,8,0)),(.74,(18,-8,0)),(T,G0['back'])],
        look=[(.14,(-14,0,0)),(.27,(-18,0,0)),(HIT,(20,0,0)),(.42,(30,0,10)),(.54,(22,0,-16)),(.66,(8,0,14)),(.78,(16,0,-10)),(.95,(8,0,0)),(T,G0['look'])],jaw=[(.10,34),(.24,46),(.29,44),(HIT,0),(.60,2),(.80,3),(T,7)])
    for sd,s in(('L',-1),('R',1)):
        h=(s*.9,.26,e[sd+'H'][2]+.45);f=e[sd+'B'];j=.03*(s>0)
        p[sd+'H']=[(.12,(s*1.5,4.2,4.2)),(.23+j,(s*1.3,2.4,5.0)),(HIT-.02+j,h),(.86,h),(.98+j,add(h,(s*.1,.35,-.3))),(1.12,e[sd+'H']),(T,e[sd+'H'])];p[sd+'g']=[(.12,.2),(HIT-.03,1),(T,1)];p[sd+'w']=[(.12,-30),(HIT-.03,0)];p[sd+'c']=[(.12,-4),(.26,6),(HIT+.02,16),(.86,14),(1.05,G0[sd+'c'])]
        p[sd+'F']=[(HIT-.03,(0,0,1)),(.86,(0,0,1)),(1.08,G0[sd+'F']),(T,G0[sd+'F'])];p[sd+'N']=[(HIT-.03,(0,-1,0)),(T,(0,-1,0))];p[sd+'E']=[(.3,G0[sd+'E']),(T,G0[sd+'E'])];p[sd+'o']=[(.3,1),(T,1)]
        p[sd+'B']=[(.14,(s*.9,1.7,-2.6)),(.27,(s*.9,.8,-.6)),(HIT+.03+j,f),(T,f)];p[sd+'T']=[(.14,(118,s*10,0)),(HIT+.03,(46,s*14,0)),(T,G0[sd+'T'])];p[sd+'f']=[(.2,.1),(HIT+.03,1),(T,1)];p[sd+'K']=[(.25,G0[sd+'K']),(T,G0[sd+'K'])]
    return keys(T,AIR,p,[(0,0),(HIT,2.2),(.66,2.4),(.80,g),(T,g)])
def airbite():
    """In the air: his arms open, he throws his head forward and bites."""
    A=AIR;T=.8;p=dict(hip=[(.2,(0,2.6,-.15)),(HIT,(0,2.6,.25)),(T,A['hip'])],turn=[(.2,(66,0,0)),(HIT,(88,0,0)),(T,A['turn'])],back=[(.2,(-28,0,0)),(HIT,(10,0,0)),(.46,(12,0,0)),(T,A['back'])],
        look=[(.2,(-20,0,0)),(HIT,(18,0,0)),(.44,(24,0,12)),(.54,(16,0,-12)),(T,A['look'])],jaw=[(.16,42),(.28,46),(HIT,0),(.56,1),(T,12)])
    for sd,s in(('L',-1),('R',1)):
        p[sd+'H']=[(.18,(s*2.7,4.0,3.3)),(HIT-.03,(s*.9,2.4,5.0)),(.5,(s*.5,2.0,4.2)),(T,A[sd+'H'])];p[sd+'g']=[(.15,0),(.5,0),(T,A[sd+'g'])];p[sd+'w']=[(.18,-28),(HIT,24),(T,A[sd+'w'])];p[sd+'c']=[(.18,-4),(HIT,34),(.5,34),(T,A[sd+'c'])]
        p[sd+'B']=[(.2,(s*.8,1.9,-5.2)),(HIT,(s*.9,.9,-2.6)),(.5,(s*.9,.8,-2.7)),(T,A[sd+'B'])];p[sd+'T']=[(.2,(150,s*8,0)),(HIT,(104,s*10,0)),(.5,(104,s*10,0)),(T,A[sd+'T'])];p[sd+'K']=[(HIT,(s*.8,-.2,1)),(T,A[sd+'K'])]
    return keys(T,A,p)
def swing(right):
    """Around a trunk: the hand on that side holds on to it, his legs fly out to the other side."""
    def f(u):
        a=S(TAU*u);d=but(AIR,hip=(-.3,2.7+.06*a,0),turn=(70,-14,-34),back=(-6,-16,-14+2*a),look=(0,24,14),jaw=16,RH=(3.1,3.9+.05*a,2.2),RE=(.2,.4,-1),RF=(.6,.3,.9),RN=(.5,-.2,.2),Rg=.8,Rc=38,Ro=.2,LH=(-1.5,2.2,3.2+.1*a),Lg=.2,Lc=22,
            LB=(-2.3,1.5+.1*a,-4.3),RB=(-.7,1.25,-3.9-.1*a),LT=(128,-20,0),RT=(120,-14,0),LK=(-.9,-.3,.8),RK=(.3,-.5,1));return d
    fr=loop(.8,f);return fr if right else mirror(fr)
M_.run,M_.walk=run,walk
ORDER2=ORDER+['SWING_L','SWING_R','AIRBITE']
def new(MV):
    # the numbers behind each are those that moves.py gives it: how much wind there is in his mane
    MV['WALK']=bake(loop(WALKT,walk),WALKT,1,1.5);MV['RUN']=bake(loop(RUNT,run),RUNT,1,8)
    MV['POUNCE']=bake(pounce(),1.25,0);MV['AIRBITE']=bake(airbite(),.8,0,7,None,False)
    MV['SWING_L']=bake(swing(False),.8,1,9,None,False);MV['SWING_R']=bake(swing(True),.8,1,9,None,False);return MV
if __name__=='__main__':
    import pack
    MV=new(all_moves());pack.ORDER=ORDER2
    for k in('WALK','RUN','POUNCE','AIRBITE','SWING_L'): print(k,'reach missed by up to %.2f'%MV[k]['miss'].max())
    for mesh,out in zip(('pc','q'),sys.argv[1:3]): pack.write(MV,mesh,out)

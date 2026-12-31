# The Eren Founding Titan's own sounds, made with maths: a roar as deep as the ground, bones that creak and crack, ribs that strike the ground, spikes that close.
#   python3 foundersounds.py <sounds.pak> [more copies] [-w folder for .wav files]
import os,sys
D=os.environ.get('SOUNDTOOLS') or os.path.dirname(os.path.abspath(__file__)); D=D if os.path.exists(D+'/bossounds.py') else '/root/x/quest/tools'
src=open(D+'/bossounds.py').read(); __file__=D+'/bossounds.py'; head=src[:src.index('# ---- the blade goes in')]; tail=src[src.index('LOUD={'):]
exec(head,globals()); rng=np.random.default_rng(1919)
D_=sc(AH,.44); B_=sc(OH,.46)
def cracks(s,n,lo,hi,late=1.):
    y=np.zeros(int(R*s))
    for a in np.sort(rng.uniform(0,1,n)**late)*(s-.09): i=int(a*R); x=norm(knock(.08,(rng.uniform(lo,hi),rng.uniform(lo,hi)*2.3),rng.uniform(38,90)))*rng.uniform(.25,1); x=x[:len(y)-i]; y[i:i+len(x)]+=x
    return norm(y)
def groan(s,f,shape):                                             # wood and bone under a great load: it sticks and slips
    t=T(s); p=sweep(f*env(t,*shape)*(1+.16*band(noise(s),2,14)*3)); saw=2*((p/(2*np.pi))%1)-1
    return norm(band(norm(saw)*.8+norm(np.sign(np.sin(p*.5))*band(noise(s),200,2400))*.4,90,2600))
def low(s,f,shape): t=T(s); return np.sin(sweep(f*env(t,*shape)))*.8+np.sin(sweep(f*1.5*env(t,*shape))+.7)*.4
S['founroar']=room(drive(norm(shout(2.5,44,((0,.7),(.5,1.2),(1.5,1.35),(2.5,.6)),D_,11,.6))+norm(shout(2.5,66.5,((0,.7),(.5,1.18),(1.5,1.4),(2.5,.6)),B_,17,.6))*.6+low(2.5,38,((0,.8),(.6,1.2),(2.5,.7)))*.6+groan(2.5,90,((0,.8),(1.,1.3),(2.5,.7)))*.25,1.9)*env(T(2.5),(0,0),(.25,.8),(.7,1),(1.7,.95),(2.5,0)),.7,.35,.5)
S['founhurt1']=room(drive(norm(shout(.95,56,((0,1.2),(.2,1.4),(.95,.6)),D_,19,.6))+cracks(.95,9,300,1400)*.45,1.7)*env(T(.95),(0,0),(.04,1),(.5,.8),(.95,0)),.4,.3,.3)
S['founhurt2']=room(drive(norm(shout(1.1,47,((0,.9),(.35,1.25),(1.1,.6)),B_,13,.6))+groan(1.1,130,((0,1.2),(1.1,.6)))*.4,1.7)*env(T(1.1),(0,0),(.1,1),(.6,.8),(1.1,0)),.4,.3,.3)
S['founkill']=room(drive(low(1.2,40,((0,1.3),(1.2,.6)))+norm(shout(1.2,40,((0,.8),(.4,1.1),(1.2,.6)),B_,9,.5))*.9,1.6)*env(T(1.2),(0,0),(.08,1),(.7,.8),(1.2,0)),.4,.3,.3)
S['founcreak1']=norm(groan(1.25,62,((0,.6),(.6,1.3),(1.25,1.9)))*env(T(1.25),(0,0),(.3,.8),(1.05,1),(1.25,0))*.8+cracks(1.25,16,260,1500,.6)*.6)
S['founcreak2']=norm(groan(1.3,48,((0,1.5),(.7,.9),(1.3,.6)))*env(T(1.3),(0,0),(.1,1),(.9,.8),(1.3,0))*.8+cracks(1.3,12,180,1000)*.55)
S['founstab']=room(drive(norm(boom(.95,82,24,1.1))*1.2+cracks(.95,26,280,2200,1.9)[::1]*.55+norm(band(noise(.95),40,700))*np.exp(-T(.95)*6)*.7,2.1)*env(T(.95),(0,1),(.6,.7),(.95,0)),.4,.3,.3)
t=T(.62); S['founspike']=norm(norm(band(noise(.62),900,6500))*np.exp(-((t-.07)/.05)**2)*.7+cracks(.62,22,700,3600,2.2)*.8*np.exp(-t*3)+norm(knock(.62,(150,390,820),9))*.5)
t=T(1.); S['founrain']=norm(norm(whoosh(1.,.35,120,2600))*.8+cracks(1.,24,600,3000,1.4)*.5*env(t,(0,1),(1.,0)))
S['founstep']=norm(drive(norm(boom(.5,70,26,.5))*1.1+cracks(.5,7,200,900,1.6)*.4+norm(band(noise(.5),40,380))*np.exp(-T(.5)*9)*.6,1.7)*env(T(.5),(0,1),(.35,.5),(.5,0)))
exec(tail.replace("LOUD={","LOUD={'founstep':.8,'founcreak1':.75,'founcreak2':.75,'founspike':.85,"),globals())

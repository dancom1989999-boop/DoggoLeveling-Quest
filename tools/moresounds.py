# Two more sounds of our own, made with maths: the scream of the Attack Titan (as long as his mouth is open: see SCREAM in AttackTitan.cs and eren.c), and a town bell.
#   python3 moresounds.py <sounds.pak> [more copies] [-w folder for .wav files]
import os,sys
src=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'bossounds.py')).read(); head=src[:src.index('# ---- the blade goes in')]; tail=src[src.index('LOUD={'):]
exec(head,globals()); rng=np.random.default_rng(4545)
E=((0,.0),(.05,.55),(.17,1),(1.0,1),(1.9,.92),(2.25,.6),(2.6,0)); L_=2.6; t=T(L_)
F0=((0,.62),(.10,1.25),(.22,1.95),(.55,2.2),(1.1,2.05),(1.7,1.75),(2.15,1.25),(2.6,.7)); MOUTH=((330,.5,0),(760,1.25,1),(1280,1.15,1),(2650,.85,1),(3500,.55,1),(4600,.25,1))
shake=lambda k:tuple((a,b*(1+.03*np.sin(a*31+k))) for a,b in F0)
high=shout(L_,152,shake(0),MOUTH,58,.95,.16)+.75*shout(L_,157,shake(2),MOUTH,71,.8,.16)                 # two throats that do not quite agree: that is what makes it raw
low=shout(L_,76,F0,((150,1,0),(420,1.1,0),(820,.8,1),(1500,.4,1)),29,.5); grit=norm(rasp(L_,900,6800,67)*env(t,*F0))
S['erenroar']=room(drive(norm(norm(high)*1.0+norm(low)*.62+grit*.42),2.6)*env(t,*E),1.5,.30,.5)
t=T(4.6); f=196.; S['townbell']=norm(sum(a*np.sin(2*np.pi*f*k*t+p)*np.exp(-t*d) for k,a,d,p in((.5,.7,.55,0),(1,.9,.8,1),(1.004,.5,.85,2),(1.19,.8,1.1,.4),(1.5,.35,1.5,2.2),(2,1,1.3,.9),(2.008,.45,1.4,.1),(2.51,.4,2.2,1.4),(3.01,.42,2.6,.6),(4.17,.3,3.6,2.),(5.43,.2,5.,1.1),(6.8,.13,7.,.2)))+norm(band(noise(4.6),1800,8200))*np.exp(-t*70)*.8)*env(t,(0,0),(.002,1),(4,1),(4.6,0))
exec(tail.replace("LOUD={","LOUD={'townbell':.85,"),globals())

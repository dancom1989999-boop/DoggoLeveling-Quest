# The sounds of the monsters of Deep Caverns and of the film in the secret cinema, all made here out of noise and sines.   python3 cavesounds.py <folder>
import numpy as np,wave,sys
from scipy.signal import butter,sosfilt,lfilter
R=22050; r=np.random.default_rng(5); T=lambda s: np.arange(int(R*s))/R; bp=lambda x,a,b,o=2: sosfilt(butter(o,[a,b],'band',fs=R,output='sos'),x); lp=lambda x,f: sosfilt(butter(2,f,fs=R,output='sos'),x); N=lambda s: r.normal(size=int(R*s))
def save(n,x,k=.9): x=x/np.abs(x).max()*k; x[:60]*=np.linspace(0,1,60); x[-200:]*=np.linspace(1,0,200); w=wave.open(f'{sys.argv[1]}/{n}.wav','wb'); w.setparams((1,2,R,0,'NONE','')); w.writeframes((x*32767).astype('<i2').tobytes()); w.close(); print(n,round(len(x)/R,2))
def put(o,x,at,k=1.): i=int(at*R); n=min(len(x),len(o)-i); o[i:i+n]+=x[:n]*k
def hall(x,s=1.2,k=.35): t=T(s); h=r.normal(size=len(t))*np.exp(-t*4.5/s)*(t>.012); y=np.convolve(x,lp(h,2600)); return np.r_[x,np.zeros(len(h)-1)]+y/np.abs(y).max()*np.abs(x).max()*k
def voice(f,rough,forms,s):                                # a throat: f how high at each moment, rough how broken
    n=len(f); ph=np.cumsum(f)/R; src=2*(ph%1)-1+rough*r.normal(size=n)*.8; src*=1+rough*np.sign(np.sin(2*np.pi*np.cumsum(f*.5)/R))*.6; o=0
    for a,b,g in forms: o=o+bp(src,a,b)*g
    return o
# claws on wet stone: three in a row
for j in(1,2,3):
    o=np.zeros(int(R*.34))
    for k in range(4): t=T(.05); put(o,(bp(N(.05),1800,7800)*np.exp(-t*110)+np.sin(2*np.pi*(2300+r.uniform(-500,700))*t)*np.exp(-t*170)*.35),.01+k*r.uniform(.018,.034),r.uniform(.5,1))
    t=T(.25); put(o,bp(N(.25),350,1500)*np.exp(-t*19)*np.clip(t*60,0,1),.03,.55); save('creepstep%d'%j,o,.8)
# it breathes in, rattling
t=T(2.3); e=np.clip(t/1.1,0,1)*np.clip((2.3-t)/.5,0,1); clicks=np.zeros(len(t)); q=.05
while q<2.1: put(clicks,np.sin(2*np.pi*r.uniform(500,900)*T(.02))*np.exp(-T(.02)*240),q); q+=.055-.030*min(q/2,1)+r.uniform(-.006,.006)
save('creepbreath',hall(bp(N(2.3),500,2600)*e*.5+clicks*1.3*e+voice(70-12*t,.9,[(200,700,.6)],0)*e*.25),.75)
# the scream: many throats at once
t=T(1.9); e=np.clip(t*26,0,1)*np.clip((1.9-t)/.5,0,1); o=0
for k,(a,b) in enumerate(((640,1180),(905,1510),(1210,830),(410,300))): f=a+(b-a)*np.clip(t/.25,0,1)+np.sin(2*np.pi*(6+k*1.7)*t+k)*55*np.clip(t*2,0,1)+np.cumsum(r.normal(size=len(t)))*.18; o=o+voice(f,.35+.2*k,[(900,1900,1.),(2300,3800,.9),(4800,8200,.45)],0)
save('creepscream',hall(np.tanh(o*e*2.2)),.98)
t=T(1.1); f=np.interp(t,[0,.2,1.1],[520,900,160]); save('creephurt',hall(np.tanh(voice(f,.6,[(500,1500,1.),(2200,4200,.7)],0)*np.clip(t*50,0,1)*np.exp(-t*2.4)*2)),.9)
# far away in the dark
t=T(4.5); e=np.sin(np.pi*t/4.5)**1.5; f=95+22*np.sin(2*np.pi*.37*t)+9*np.sin(2*np.pi*1.3*t); o=voice(f,.3,[(260,520,1.),(800,1250,.5)],0)*e+bp(N(4.5),300,900)*e*.25; save('cavemoan',lp(hall(o,2.4,.9),1900),.7)
t=T(3.4); o=np.zeros(len(t))
for k in range(9): a=r.uniform(0,2.6); d=r.uniform(.16,.4); x=T(d); put(o,bp(N(d),1700+r.uniform(-500,500),5200)*np.sin(np.pi*x/d)**2*(1+.8*np.sin(2*np.pi*r.uniform(7,13)*x)),a,r.uniform(.4,1))
save('cavewhisper',hall(o,1.8,.8),.55)
# the Angler: it sucks in air, then it snaps shut
t=T(.75); save('anglerdraw',bp(N(.75),200,1600+0)*(t/.75)**2+voice(60+90*t,.7,[(120,500,1.)],0)*(t/.75)**1.5*.6,.8)
o=np.zeros(int(R*1.0)); t=T(.4); put(o,np.sin(2*np.pi*np.cumsum(130*np.exp(-t*9)+34)/R)*np.exp(-t*8),0,1.3); put(o,bp(N(.14),900,6500)*np.exp(-T(.14)*40),0,1.1)
for k in range(6): put(o,bp(N(.03),2500,7000)*np.exp(-T(.03)*160),.01+k*.014,.8)
t=T(.5); put(o,bp(N(.5),200,800)*np.sin(np.pi*t/.5)*(1+.7*np.sin(2*np.pi*13*t)),.35,.5); save('anglersnap',o,.98)
# ---- the film: 16 seconds of a projector and an old piano that is a little out of tune. Our own little waltz ----
L=16.; o=np.zeros(int(R*L)); t=T(L); rat=np.zeros(len(o)); q=0
while q<L-.05: put(rat,bp(N(.02),1200,5000)*np.exp(-T(.02)*260),q,r.uniform(.7,1)); put(rat,bp(N(.02),500,1800)*np.exp(-T(.02)*200),q+.03,.5); q+=.0625
o+=rat*.16+lp(N(L),900)*.05; o+=bp(N(L),2500,7000)*.006
def key(m,d=.9,k=1.):
    f=440*2**((m-69)/12); x=T(d); y=0
    for det in(-.006,.005):
        for h,g in((1,1.),(2,.5),(3,.28),(4,.16),(5,.08),(6,.05)): y=y+g*np.sin(2*np.pi*f*(1+det)*h*(1+.0004*h*h)*x)*np.exp(-x*(2.6+h*1.1))
    return (y+bp(N(d),800,3000)*np.exp(-x*90)*.3)*k
def bar(at,root,third,mel,beat=.30,k=.5):
    put(o,key(root,.8),at,k*.9)
    for b in(1,2): put(o,key(root+12+third,.4),at+b*beat,k*.34); put(o,key(root+19,.4),at+b*beat,k*.34)
    for b,m in mel: put(o,key(m,.7),at+b*beat,k)
put(o,key(81,.3),0,.25); put(o,key(81,.3),1,.25); put(o,key(81,.3),2,.25)                       # three, two, one
A=[(45,3,[(0,69),(1,72),(2,76)]),(40,4,[(0,74),(1.5,71),(2,68)]),(45,3,[(0,69),(1,72),(2,69)]),(41,4,[(0,77),(1,76),(2,72)]),(38,3,[(0,74),(1,77),(2,81)]),(45,3,[(0,76),(2,72)]),(40,4,[(0,71),(1,74),(2,80)]),(45,3,[(0,81),(1,76),(2,69)])]
for i in range(6): bar(3.+i*.9,*A[i])
for i in range(3): bar(8.4+i*.72,A[i][0]-1*(i%2),3,A[i][2],.24,.55)                                   # he bends down: faster
for a in(8.25,8.75,9.15,9.55,10.05): x=T(.16); put(o,np.tanh(voice(np.interp(x,[0,.05,.16],[420,620,300]),.3,[(500,1500,1.),(1800,3000,.5)],0)*np.sin(np.pi*x/.16)*3),a,.32)      # the dog
for i in range(14): put(o,key(57+i,.3),10.3+i*.11,.20+.016*i)                                         # the scout comes
x=T(.25); put(o,bp(N(.25),3000,8000)*np.sin(np.pi*x/.25)**3,11.9,.5); [put(o,key(76-i*2,.4),12.3+i*.09,.35) for i in range(9)]
x=T(.7); put(o,np.sin(2*np.pi*np.cumsum(90*np.exp(-x*7)+32)/R)*np.exp(-x*5),13.25,1.5); put(o,lp(N(.7),700)*np.exp(-x*6),13.25,1.)
for m,a in((69,14.1),(73,14.25),(76,14.4),(81,14.55),(57,14.1),(64,14.1)): put(o,key(m,1.3),a,.5)                            # the end, in major
save('cavefilm',bp(o,140,5200),.8)

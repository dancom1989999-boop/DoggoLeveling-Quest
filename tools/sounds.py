# Makes every sound of the mod with maths (noise and waves), so nothing is borrowed. Writes sounds.pak: 22050 Hz, one 8 bit mu-law byte each.
#   python3 sounds.py <out file> [folder for .wav files to listen to]
import numpy as np, struct, sys, wave
R=22050; rng=np.random.default_rng(5)
def T(s): return np.arange(int(R*s))/R
def noise(s): return rng.normal(size=int(R*s))
def band(x,lo,hi,soft=.25):                                  # keeps lo..hi Hz, with soft edges
    f=np.fft.rfftfreq(len(x),1/R); g=1/(1+np.exp(-(np.log(f+1)-np.log(lo+1))/(soft*.4)))/(1+np.exp((np.log(f+1)-np.log(hi+1))/(soft*.4)))
    return np.fft.irfft(np.fft.rfft(x)*g,len(x))
def env(t,*p): return np.interp(t,[a for a,_ in p],[b for _,b in p])
def sweep(f): return np.cumsum(f)/R*2*np.pi
def norm(x,to=.9): return x/(np.abs(x).max()+1e-9)*to
def room(x,time=.7,wet=.35,s=.25):                             # an echo as in an open valley
    k=noise(time)*np.exp(-T(time)*5/time); k=band(k,150,4500); y=np.concatenate([x,np.zeros(int(R*s))]); n=len(y)+len(k)
    w=np.fft.irfft(np.fft.rfft(y,n)*np.fft.rfft(k,n),n)[:len(y)]; return y*(1-wet)+norm(w,np.abs(x).max())*wet
def drive(x,a): return np.tanh(x*a)/np.tanh(a)
def roar(s,f0,shape,rough=28,air=.5):                          # a big throat: a buzzing wave with a growl on it, through three resonances
    t=T(s); f=f0*env(t,*shape)*(1+.03*np.sin(2*np.pi*5.3*t)+.05*band(noise(s),1,14)*8); ph=sweep(f)
    buzz=sum(np.sin(ph*k+rng.uniform(0,6))/k**.75 for k in range(1,26)); growl=1+.75*np.sin(sweep(rough*(1+.25*band(noise(s),1,9)*8)))
    x=norm(buzz)*growl*.6+norm(band(noise(s),180,2600))*air*(.55+.45*growl/1.75)
    y=sum(band(x,c*.72,c*1.38,.15)*g for c,g in((95,1),(260,.95),(620,.8),(1450,.42),(2700,.16)))
    return drive(norm(y,1),2.2)
def end(x,b=.12): m=min(int(b*R),len(x)//3); x=x.copy(); x[-m:]*=np.cos(np.linspace(0,np.pi/2,m))**2; return x
def boom(s,f0,f1,hit=.5):
    t=T(s); x=np.sin(sweep(f1+(f0-f1)*np.exp(-t*9)))*np.exp(-t*4.2/s*1.1); return end(x+norm(band(noise(s),60,900))*np.exp(-t*13)*hit,.2)
def ice(s,n,lo=1800,hi=7500,spread=.35):                       # splinters: many short glassy pings and cracks
    t=T(s); y=np.zeros(len(t))
    for _ in range(n):
        a=rng.exponential(spread)*s*.6; i=int(a*R)
        if i>=len(t)-400: continue
        q=t[:len(t)-i]; f=rng.uniform(lo,hi); d=rng.uniform(14,70); y[i:]+=np.sin(2*np.pi*f*q*(1+rng.uniform(-.01,.01)))*np.exp(-q*d)*rng.uniform(.2,1)*np.exp(-a*1.5)
    c=noise(s)*np.exp(-t*20); return end(norm(y)*.7+norm(band(c,900,8000))*.8)
def whoosh(s,peak,lo,hi):
    t=T(s); x=noise(s); y=np.zeros(len(t)); k=8
    e=env(t,(0,0),(peak*.6,.35),(peak,1),(peak+.12*s,.6),(s,0))
    for i in range(k): c=lo*(hi/lo)**(i/(k-1)); y+=band(x,c*.7,c*1.4)*np.exp(-((e-(i+.5)/k)**2)*14)
    return norm(y)*e
def tone(f,s,k=(1,.4,.2,.1),d=4,a=.006): t=T(s); return end(sum(g*np.sin(2*np.pi*f*(i+1)*t) for i,g in enumerate(k))*np.exp(-t*d)*np.minimum(1,t/a),.05)
def seq(*p):                                                   # (when, sound)
    n=max(int(a*R)+len(x) for a,x in p); y=np.zeros(n)
    for a,x in p: i=int(a*R); y[i:i+len(x)]+=x
    return y
def fade(x,a=.004,b=.05): n,m=int(a*R),int(b*R); x=x.copy(); x[:n]*=np.linspace(0,1,n); x[-m:]*=np.linspace(1,0,m); return x
S={}
S['roar']=room(roar(2.3,58,((0,.75),(.25,1.5),(.7,1.65),(1.5,1.2),(2.3,.6)))*env(T(2.3),(0,0),(.12,.8),(.5,1),(1.5,.85),(2.3,0)),1,.3,.5)
S['growl']=room(roar(1.1,46,((0,1),(.4,1.25),(1.1,.7)),22,.35)*env(T(1.1),(0,0),(.15,1),(.7,.8),(1.1,0)),.7,.25)
S['pain']=room(roar(.95,84,((0,1.1),(.12,1.7),(.95,.65)),34,.6)*env(T(.95),(0,0),(.04,1),(.4,.75),(.95,0)),.7,.3)
S['death']=room(seq((0,roar(2.9,70,((0,1.2),(.2,1.75),(1,1.3),(2.9,.35)),26,.6)*env(T(2.9),(0,0),(.08,1),(1.1,.9),(2.9,0))),(1.7,boom(.8,90,30)*.7)),1.1,.35,.6)
S['step']=boom(.55,82,34,.55)+norm(ice(.55,14))*.13
S['slam']=room(boom(1.15,120,27,.9)+norm(band(noise(1.15),40,420))*np.exp(-T(1.15)*5)*.5,.9,.3,.35)
S['spikes']=norm(ice(1,60,1500,6800,.45))+norm(band(noise(1),500,3500))*env(T(1),(0,.2),(.15,1),(1,0))*.35
S['break']=room(ice(.9,75,1300,7600,.25)+boom(.9,150,48,.4)*.55,.6,.25)
S['tink']=norm(ice(.32,12,2600,7800,.2))
S['throw']=whoosh(.75,.3,180,2300)
S['launch']=whoosh(.9,.2,90,1200)+np.pad(boom(.6,95,35)*.7,(0,int(R*.9)-int(R*.6)))
b=noise(3.3); t=T(3.3); S['breath']=norm(band(b,260,2300)*(.8+.2*np.sin(2*np.pi*7*t))+band(b,3000,8000)*.55)*env(t,(0,0),(.35,1),(2.7,.95),(3.3,0))
hum=sum(np.sin(sweep(f*(1+.006*np.sin(2*np.pi*(3+i)*t)))) for i,f in enumerate((112,168.6,225,337.5,451))); S['beam']=drive(norm(norm(hum)*.8+norm(band(b,1800,6500))*.3*(1+.6*np.sin(2*np.pi*31*t))),1.6)*env(t,(0,0),(.12,1),(3,.95),(3.3,0))
t=T(1); S['charge']=(np.sin(sweep(120*np.exp(t*2.1)))*.5+norm(band(noise(1),700,5200))*.4)*env(t,(0,0),(.9,1),(1,0))
S['burst']=room(seq((0,boom(1,190,31,1)),(0,ice(.9,70,1200,7000,.3)*.7)),.9,.35,.4)
S['rumble']=norm(band(noise(2.2),24,130))*env(T(2.2),(0,0),(.4,.9),(1.6,1),(2.2,0))+norm(band(noise(2.2)*(rng.random(int(R*2.2))>.995),300,3500))*.35
S['blast']=room(boom(1.3,140,25,1.2)+norm(band(noise(1.3),50,1400))*np.exp(-T(1.3)*4.5)*.8,1,.35,.5)
S['sizzle']=norm(band(noise(1.4)*(1+3*(rng.random(int(R*1.4))>.985)),1800,8200))*env(T(1.4),(0,0),(.03,1),(1.4,0))
t=T(.13); S['pop']=np.sin(sweep(420*np.exp(-t*22)+130))*np.exp(-t*34)+norm(band(noise(.13),900,5200))*np.exp(-t*60)*.55
t=T(.3); S['splat']=norm(band(noise(.3),260,1500))*np.exp(-t*24)+np.sin(sweep(230*np.exp(-t*13)+70))*np.exp(-t*17)*.7
S['ko']=seq((0,S['splat']),(.02,tone(392,.3,d=9)*.35),(.13,tone(294,.35,d=8)*.35),(.26,tone(196,.6,d=6)*.45))
S['reload']=seq((0,norm(band(noise(.05),1500,6500))*np.exp(-T(.05)*80)*.8),(.12,norm(band(noise(.08),700,3800))*np.exp(-T(.08)*50)))
H=lambda f,s,g=.5: tone(f,s,(1,.75,.55,.4,.25,.15),d=3.2,a=.02)*g
S['flagtake']=seq((0,H(440,.25)),(.15,H(587,.5)),(.15,H(440,.5)*.5))
S['flaghome']=seq((0,tone(784,.4,d=8)*.5),(.12,tone(1047,.6,d=6)*.5))
S['flagdrop']=seq((0,tone(523,.3,d=8)*.5),(.14,tone(392,.5,d=6)*.5))
S['flagwin']=room(seq((0,H(392,.22)),(.15,H(523,.22)),(.3,H(659,.24)),(.45,H(784,.95)),(.45,H(523,.95)*.7),(.45,H(659,.95)*.6)),.8,.25,.4)
S['lose']=seq((0,H(392,.35)*.8),(.26,H(349,.35)*.8),(.52,H(294,.9)*.8))
S['beep']=tone(660,.18,(1,.3),d=12); S['go']=tone(1320,.5,(1,.35,.15),d=6)
S['buy']=seq((0,tone(988,.12,(1,.4),d=14)*.6),(.07,tone(1319,.5,(1,.4,.2),d=7)*.6))
# ---- the Wall Ripper, its titans, and the pots of the dungeon ----
def grind(s,lo=40,hi=900,grit=.99):                            # stone on stone: a low rumble that stutters, with cracks in it
    t=T(s); x=norm(band(noise(s),lo,hi))*(.55+.45*np.sign(np.sin(sweep(11+9*band(noise(s),1,6)*6))))+norm(band(noise(s)*(rng.random(int(R*s))>grit),500,5000))*.6
    return x
def pad(x,s): return np.pad(x,(0,max(0,int(R*s)-len(x))))[:int(R*s)]
big=roar(3.8,34,((0,.7),(.3,1.35),(1.2,1.55),(2.4,1.2),(3.8,.5)),19,.55)*env(T(3.8),(0,0),(.2,.9),(.8,1),(2.6,.9),(3.8,0))
high=roar(3.8,71,((0,.8),(.4,1.5),(1.5,1.7),(3.8,.6)),31,.4)*env(T(3.8),(0,0),(.4,.6),(1.4,.8),(3.8,0))
S['riproar']=room(norm(big)*1+norm(high)*.45+pad(boom(1.4,70,22,.3),3.8)*.5+norm(grind(3.8,30,160))*.35*env(T(3.8),(0,0),(.5,1),(3,1),(3.8,0)),1.4,.4,.8)
S['ripgrowl']=room(roar(1.9,29,((0,.9),(.6,1.2),(1.9,.7)),15,.3)*env(T(1.9),(0,0),(.3,1),(1.2,.8),(1.9,0)),.9,.3)
S['ripstep']=room(boom(1.1,60,21,.8)+norm(grind(1.1,60,700,.985))*np.exp(-T(1.1)*3.5)*.5,.8,.3,.4)
t=T(3.2); S['tear']=room(norm(grind(3.2,35,1100,.975))*env(t,(0,0),(.3,.8),(2.6,1),(3.2,0))+np.sin(sweep(38+30*t))*.25*env(t,(0,0),(1,.6),(3.2,0))+pad(norm(ice(3.2,90,700,5200,.9)),3.2)*.3,1,.3,.5)
t=T(1.6); S['strain']=norm(np.sin(sweep(70+60*t+25*np.sin(2*np.pi*23*t)))*.5+norm(band(noise(1.6),300,2400))*(.5+.5*np.sign(np.sin(sweep(17+20*t))))*.6)*env(t,(0,0),(.1,.7),(1.4,1),(1.6,0))
S['slabrip']=room(seq((0,norm(ice(.5,40,900,6000,.2))*.9),(.05,boom(1.5,110,24,1.1)),(.1,norm(grind(1.6,40,800,.97))*np.exp(-T(1.6)*2.2)*.8)),1.1,.35,.5)
t=T(4); S['quake']=norm(band(noise(4),18,110))*env(t,(0,0),(.5,1),(3,1),(4,0))*1+norm(grind(4,60,600,.985))*.45*env(t,(0,0),(.8,1),(4,0))+np.sin(sweep(27+4*np.sin(2*np.pi*.7*t)))*.35*env(t,(0,0),(.6,1),(4,0))
S['crash']=room(seq((0,boom(2,95,19,1.3)),(.02,norm(band(noise(2),40,1800))*np.exp(-T(2)*2.6)*.9),(.15,norm(ice(1.6,110,500,5000,.8))*.5),(.5,norm(grind(1.5,50,900,.97))*np.exp(-T(1.5)*2)*.5)),1.3,.4,.7)
S['stonespike']=room(seq((0,boom(.7,170,40,.9)),(0,norm(band(noise(.7),200,3000))*env(T(.7),(0,0),(.04,1),(.7,0))*.7),(.03,norm(ice(.6,45,700,4800,.25))*.6)),.5,.25)
S['hordegrowl']=room(roar(1.3,52,((0,.9),(.3,1.4),(1.3,.75)),24,.45)*env(T(1.3),(0,0),(.12,1),(.8,.8),(1.3,0)),.6,.25)
S['hordedie']=room(seq((0,roar(1.5,60,((0,1.3),(.2,1.6),(1.5,.4)),30,.6)*env(T(1.5),(0,0),(.05,1),(.7,.8),(1.5,0))),(.6,boom(.9,80,26,.8)*.8),(.7,norm(grind(.9,60,800,.97))*np.exp(-T(.9)*3)*.5)),.8,.3)
S['flame']=norm(band(noise(2.4),120,1500)*(.7+.3*np.sin(2*np.pi*9*T(2.4)))+band(noise(2.4),2000,7000)*.4+np.sin(sweep(46+6*band(noise(2.4),1,8)*8))*.5)*env(T(2.4),(0,0),(.25,1),(1.9,.95),(2.4,0))
t=T(.7); S['potbreak']=norm(seq((0,norm(band(noise(.06),500,6000))*np.exp(-T(.06)*50)),(0,sum(tone(f,.5,(1,.5,.3),d=rng.uniform(9,16))*.4 for f in (910,1370,1840,2460,3120))),(.03,norm(ice(.6,40,1400,6500,.3))*.8)))
# ---- the forest: crickets, birds, an owl ----
def cricket(s,f,rate,pulses,seed):                              # little wings that rub: short pulses in groups
    q=np.random.default_rng(seed); t=T(s); x=np.zeros(len(t)); at=q.uniform(0,.3)
    while at<s-.3:
        for k in range(pulses):
            i=int((at+k*.021)*R); n=int(.015*R); u=np.arange(n)/R; g=np.sin(np.pi*u/.015)**1.5; x[i:i+n]+=(np.sin(2*np.pi*f*u)+.25*np.sin(2*np.pi*f*1.98*u))*g*(.6+.4*k/pulses)
        at+=1/rate*q.uniform(.92,1.08)
    return x
t=T(6); S['crickets']=norm(cricket(6,4350,1.9,4,1)+.7*cricket(6,4710,1.5,5,2)+.45*cricket(6,3980,2.3,3,3)+.3*cricket(6,5050,1.2,6,4)+band(noise(6),3000,6000)*.006)*env(t,(0,0),(.4,1),(5.6,1),(6,0))
def song(notes,air=.02):                                        # (start, length, from Hz, to Hz, how much it trembles)
    s=max(a+l for a,l,*_ in notes)+.15; x=np.zeros(int(R*s)+9)
    for a,l,f0,f1,w in notes:
        u=T(l); f=f0+(f1-f0)*(u/l)+w*np.sin(2*np.pi*38*u); y=(np.sin(sweep(f))+.18*np.sin(sweep(2*f)))*np.sin(np.pi*np.minimum(1,u/l))**.7; i=int(a*R); x[i:i+len(y)]+=y
    return x
S['bird1']=room(song([(0,.09,3900,4700,0),(.13,.09,3900,4800,0),(.27,.22,5000,3300,180),(.56,.07,4200,4200,0),(.65,.07,4200,4200,0),(.74,.07,4300,4300,0),(.86,.2,3500,4600,240)]),.9,.4,.6)
S['bird2']=room(song([(.0,.3,2600,2900,60),(.38,.28,3100,2500,90),(.8,.13,3600,3900,0),(.96,.13,3600,3900,0),(1.12,.34,2900,2300,120)]),1,.42,.6)
S['bird3']=room(song([(k*.085,.055,5200-k*90,4300-k*60,0) for k in range(11)]),.8,.35,.5)
S['crow']=room(seq(*[(k*.52,roar(.34,430,((0,.8),(.1,1.1),(.34,.7)),70,.9)*env(T(.34),(0,0),(.03,1),(.22,.9),(.34,0))) for k in range(3)]),1.1,.4,.7)
S['owl']=room(seq(*[(a,(np.sin(sweep(np.interp(T(l),[0,l*.3,l],[330,392,352])))+.12*np.sin(sweep(2*np.interp(T(l),[0,l*.3,l],[330,392,352])))+band(noise(l),300,900)*.05)*env(T(l),(0,0),(l*.25,1),(l*.75,.9),(l,0))*g) for a,l,g in((0,.42,.9),(.62,.2,.6),(.9,.2,.6),(1.2,.6,1))]),1.6,.5,1)
S['wings']=norm(seq(*[(k*.085,norm(band(noise(.07),250,2600))*np.sin(np.pi*np.minimum(1,T(.07)/.07))*(1-k*.07)) for k in range(10)]))
S['thud']=room(seq((0,boom(.8,74,24,.7)),(.05,norm(ice(.7,46,350,2600,.5))*.35)),.6,.25)
LOUD={'crickets':.42,'bird1':.5,'bird2':.5,'bird3':.42,'crow':.6,'owl':.6,'wings':.5,'step':.75,'ripgrowl':.75,'strain':.6,'hordegrowl':.7,'flame':.6,'potbreak':.6,'growl':.7,'breath':.6,'beam':.55,'charge':.6,'tink':.4,'throw':.7,'spikes':.7,'sizzle':.5,'beep':.45,'go':.5,'buy':.5,'pop':.6,'reload':.4,'rumble':.85}
out=struct.pack('<i',len(S)); total=0
for k,x in S.items():
    x=fade(norm(x-np.mean(x),LOUD.get(k,.92))); u=np.sign(x)*np.log1p(255*np.abs(x))/np.log(256); u=np.round((u+1)/2*255).astype('u1')
    out+=struct.pack('<12si',k.encode(),len(u))+u.tobytes(); total+=len(u)
    if len(sys.argv)>2:
        with wave.open(f'{sys.argv[2]}/{k}.wav','wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(R); w.writeframes((x*32000).astype('<i2').tobytes())
open(sys.argv[1],'wb').write(out); print(len(S),'sounds',round(total/R,1),'s',len(out)//1024,'KB'); print(' '.join(S))

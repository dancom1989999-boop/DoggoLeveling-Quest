# The own sounds of each boss that comes with a flare, and of the cuts: added to sounds.pak. Made with maths like the others, nobody else's.
#   python3 bossounds.py <sounds.pak> [more copies] [-w folder for .wav files]
import sys,struct,wave,os
body=[]; keep=False                                              # the tools of sounds.py, not its sounds
for l in open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'sounds.py')).read().split('\n'):
    if l.startswith(('def ','R=','AH=','EH=')): keep=l.startswith('def '); body.append(l)
    elif keep and l.startswith('    '): body.append(l)
    else: keep=False
exec('import numpy as np\n'+'\n'.join(body),globals()); rng=np.random.default_rng(77)
S={}
sc=lambda F,k:tuple((f*k,g,w) for f,g,w in F)                      # the same mouth in a bigger or a smaller head
def mix(*p):
    n=max(int(a*R)+len(x) for a,x in p); y=np.zeros(n)
    for a,x in p: i=int(a*R); y[i:i+len(x)]+=x
    return y
def rasp(s,lo,hi,rate): t=T(s); return norm(band(noise(s),lo,hi))*(.45+.55*np.abs(np.sin(np.pi*rate*t+3*band(noise(s),.5,6)*4)))
# ---- the blade goes in: five of them ----
for i,(hz,wet,l) in enumerate(((3400,.7,.34),(2600,1.,.4),(4300,.5,.3),(3000,.85,.46),(2100,1.1,.38)),1):
    t=T(l); edge=norm(band(noise(l),hz*.6,hz*1.9))*np.exp(-t*(26+4*i)); meat=norm(band(noise(l)*(1+.8*np.sign(np.sin(2*np.pi*(38+9*i)*t))),160,1100))*env(t,(0,0),(.018,1),(.09,.55),(l,0))*wet; thump=boom(l,150-9*i,60,.2)*.3
    drops=norm(sum(np.roll(norm(band(noise(l),900,3200))*np.exp(-t*90),int(R*rng.uniform(.08,l*.8))) for _ in range(4)))*.22; S['cut%d'%i]=drive(norm(edge*.75+meat+thump[:len(t)]+drops),1.7)
t=T(.22); S['cutdull']=norm(knock(.22,(210,330,560),34)+norm(band(noise(.22),500,2400))*np.exp(-t*55)*.5)
# ---- the Attack Titan: his own roar is the game's; what he says when it hurts, and when he has got somebody ----
J=sc(AH,.82); K=sc(OH,.84)
S['erenhurt1']=room(shout(1.0,118,((0,.9),(.07,1.35),(.4,1.1),(1.0,.62)),J,33,.55)*env(T(1.0),(0,0),(.03,1),(.6,.7),(1.,0)),.8,.28,.3)
S['erenhurt2']=room(mix((0,shout(.42,132,((0,1.2),(.12,1.0),(.42,.7)),K,40,.6)*env(T(.42),(0,0),(.02,1),(.42,0))),(.46,shout(.7,104,((0,.8),(.2,1.05),(.7,.6)),J,27,.7)*env(T(.7),(0,0),(.08,.8),(.7,0)))),.8,.28,.3)
S['erenhurt3']=room(shout(1.25,98,((0,1.3),(.18,1.5),(.6,1.15),(1.25,.7)),sc(EH,.8),46,.65)*env(T(1.25),(0,0),(.05,1),(.8,.75),(1.25,0)),.9,.3,.3)
S['erenkill1']=room(mix((0,shout(1.5,84,((0,.8),(.3,1.35),(1.0,1.25),(1.5,.7)),J,24,.5)*env(T(1.5),(0,0),(.12,1),(1.1,.9),(1.5,0))),(.05,rasp(1.4,300,1800,23)*.3)),1.1,.32,.4)
S['erenkill2']=room(mix((0,shout(.5,112,((0,1),(.5,.8)),K,30,.6)*env(T(.5),(0,0),(.03,1),(.5,0))),(.55,shout(.5,108,((0,1),(.5,.78)),K,30,.6)*env(T(.5),(0,0),(.03,1),(.5,0))),(1.1,shout(1.0,92,((0,1),(.3,1.3),(1.0,.6)),J,26,.6)*env(T(1.0),(0,0),(.06,1),(1.,0)))),1.,.3,.4)
# ---- the Colossal Titan: so deep that you feel it, with the hiss of his steam under it ----
B=sc(OH,.52); D=sc(AH,.5)
def deep(s,f,shape,F,rough,e,hiss=.18): t=T(s); low=np.sin(sweep(f*.5*env(t,*shape)))*.7+np.sin(sweep(f*env(t,*shape))+.6)*.5; return room(drive(norm(shout(s,f,shape,F,rough,.5)+low*.55)+norm(band(noise(s),1200,5200))*hiss*env(t,(0,.2),(s*.4,1),(s,0)),1.8)*env(t,*e),1.9,.42,.9)
S['coloroar']=deep(4.6,54,((0,.7),(.7,1.15),(2.2,1.3),(3.4,1.05),(4.6,.55)),D,13,((0,0),(.35,.7),(.9,1),(3.3,.95),(4.6,0)),.25)
S['colohurt1']=deep(2.0,60,((0,1.1),(.3,1.3),(2.0,.6)),B,17,((0,0),(.08,1),(1.1,.8),(2.0,0)))
S['colohurt2']=deep(2.5,46,((0,.8),(.5,1.15),(1.4,.95),(2.5,.6)),D,11,((0,0),(.25,1),(1.6,.8),(2.5,0)))
S['colohurt3']=mix((0,deep(1.1,64,((0,1.2),(1.1,.75)),D,20,((0,0),(.05,1),(1.1,0)))),(1.0,deep(1.5,50,((0,1.),(1.5,.6)),B,14,((0,0),(.2,.8),(1.5,0)))))
S['colokill1']=deep(3.0,42,((0,.8),(1.0,1.05),(3.0,.7)),B,9,((0,0),(.4,1),(2.2,.9),(3.0,0)),.3)
S['colokill2']=mix(*[(k*.62,deep(.75,52-3*k,((0,1.1),(.75,.8)),B,15,((0,0),(.06,1),(.75,0)))) for k in range(3)])
S['cologrowl1']=deep(2.6,36,((0,.9),(1.2,1.1),(2.6,.8)),B,7,((0,0),(.5,1),(1.8,.8),(2.6,0)),.1); S['cologrowl2']=deep(2.1,41,((0,1.15),(2.1,.75)),D,8.5,((0,0),(.3,1),(2.1,0)),.35)
def quakes(s,f,hit,rub): t=T(s); return room(drive(norm(boom(s,f,18,hit)*1.3+norm(band(noise(s),35,rub))*np.exp(-t*2.6)*.9+norm(ice(s,int(70*s),180,1900,.6))*np.exp(-t*2.)*.35),2.1),1.6,.36,.7)
S['colostep1']=quakes(1.6,62,.9,420); S['colostep2']=quakes(1.75,55,.7,330); S['coloslam1']=quakes(3.0,74,1.4,700); S['coloslam2']=quakes(2.6,92,1.6,1100)
t=T(2.0); S['coloswing']=norm(whoosh(2.0,1.05,45,620)+norm(np.sin(sweep(28+16*np.exp(-((t-1.05)/.3)**2)))*np.exp(-((t-1.05)/.35)**2))*.6)
# ---- Porco: small, fast, a beast with too many teeth ----
C=sc(AH,1.18); N=sc(EH,1.25)
teeth=lambda n,s:norm(sum(np.pad(norm(knock(.06,(rng.uniform(1300,2600),rng.uniform(2900,4200)),70)),(i:=int(R*rng.uniform(0,s-.07)),int(R*s)-i-int(R*.06))) for _ in range(n)))
S['porroar']=room(mix((0,shout(1.7,205,((0,.7),(.16,1.45),(.7,1.6),(1.2,1.25),(1.7,.6)),C,52,.8)*env(T(1.7),(0,0),(.06,1),(1.2,.9),(1.7,0))),(0,rasp(1.6,900,5200,47)*.45*env(T(1.6),(0,0),(.1,1),(1.6,0)))),.8,.25,.3)
S['porhurt1']=room(shout(.5,310,((0,1.2),(.08,1.5),(.5,.6)),N,60,.7)*env(T(.5),(0,0),(.015,1),(.25,.7),(.5,0)),.5,.2,.15)
S['porhurt2']=room(mix((0,shout(.28,270,((0,1.3),(.28,.8)),C,66,.7)*env(T(.28),(0,0),(.01,1),(.28,0))),(.3,rasp(.5,700,3800,38)*.6*env(T(.5),(0,.3),(.1,1),(.5,0)))),.5,.2,.15)
S['porhurt3']=room(shout(.72,235,((0,.8),(.2,1.7),(.45,1.2),(.72,.7)),N,44,.9)*env(T(.72),(0,0),(.03,1),(.5,.6),(.72,0)),.5,.22,.2)
S['porkill']=room(mix((0,norm(ice(.4,60,500,3600,.5))*.8),(.02,boom(.3,130,45,.3)*.7),(.12,shout(1.1,170,((0,.9),(.2,1.3),(1.1,.7)),C,38,.8)*env(T(1.1),(0,0),(.1,1),(1.1,0)))),.7,.25,.3)
S['porgrowl1']=mix((0,shout(1.5,92,((0,.9),(.7,1.15),(1.5,.85)),sc(UH,1.1),24,.9)*env(T(1.5),(0,0),(.25,1),(1.5,0))),(.1,teeth(9,1.2)*.4)); S['porgrowl2']=mix((0,shout(1.1,112,((0,1.1),(1.1,.8)),C,31,1.)*env(T(1.1),(0,0),(.12,1),(1.1,0))),(.2,teeth(14,.8)*.45))
# ---- Falco: a bird of prey as big as a house ----
def screech(s,f,shape,breath=.35,trem=0):
    t=T(s); p=sweep(f*env(t,*shape)*(1+.012*np.sin(2*np.pi*31*t)+.02*band(noise(s),4,40)*3)); x=np.sin(p+1.7*np.sin(p*.5))+.55*np.sin(2*p+.8*np.sin(p))+.25*np.sin(3*p); a=1-(trem*.5*(1+np.sin(2*np.pi*13*t)) if trem else 0)
    return norm(drive(norm(x*a),1.6)+norm(band(noise(s),f*.8,f*4))*breath*(.5+.5*np.abs(np.sin(p*.25))))
S['falroar']=room(mix((0,screech(1.9,1250,((0,.7),(.12,1.35),(.6,1.25),(1.4,.95),(1.9,.6)),.45)*env(T(1.9),(0,0),(.05,1),(1.3,.85),(1.9,0))),(.02,shout(1.7,150,((0,.9),(.3,1.3),(1.7,.7)),N,40,.7)*.5*env(T(1.7),(0,0),(.1,1),(1.7,0)))),1.2,.35,.5)
S['falhurt1']=room(screech(.45,1500,((0,1.3),(.1,1.1),(.45,.6)),.5)*env(T(.45),(0,0),(.01,1),(.45,0)),.7,.3,.25); S['falhurt2']=room(mix((0,screech(.2,1750,((0,1),(.2,.8)))*env(T(.2),(0,0),(.01,1),(.2,0))),(.24,screech(.4,1400,((0,1.1),(.4,.6)))*env(T(.4),(0,0),(.02,1),(.4,0)))),.7,.3,.25)
S['falhurt3']=room(screech(.8,1100,((0,.8),(.2,1.45),(.8,.65)),.7,.7)*env(T(.8),(0,0),(.03,1),(.8,0)),.7,.3,.3); S['falkill']=room(mix(*[(k*.27,screech(.26,1650-120*k,((0,1.15),(.26,.75)),.5)*env(T(.26),(0,0),(.012,1),(.26,0))) for k in range(5)]),1.,.33,.4)
S['falcall1']=room(screech(1.3,1350,((0,.9),(.25,1.2),(1.3,.72)),.25)*env(T(1.3),(0,0),(.06,1),(.8,.7),(1.3,0)),1.4,.42,.6); S['falcall2']=room(mix((0,screech(.5,1300,((0,.8),(.5,1.2)))*env(T(.5),(0,0),(.05,1),(.5,0))),(.55,screech(.9,1500,((0,1.1),(.9,.7)))*env(T(.9),(0,0),(.04,1),(.9,0)))),1.4,.42,.6)
# ---- one of them comes, and one of them goes ----
t=T(2.7); u=t/2.7; crack=np.zeros(len(t))
for a in np.sort(2.7*rng.uniform(0,1,34)**.55): i=int(a*R); x=norm(band(noise(.05),900,8000))*np.exp(-T(.05)*rng.uniform(60,140))*(.15+.85*a/2.7); x=x[:len(t)-i]; crack[i:i+len(x)]+=x
S['bossomen']=norm(np.sin(sweep(24+46*u**2.2))*(.2+.8*u)*.9+norm(band(noise(2.7),60,500))*u**1.5*.7+norm(band(noise(2.7)*np.sign(np.sin(sweep(np.full(len(t),100.)))),700,7000))*u**2.5*.35+norm(crack)*.5)
t=T(3.2); S['bossarrive']=room(drive(norm(norm(band(noise(3.2),1500,9500))*np.exp(-t*24)*1.3+norm(band(noise(3.2),200,3500))*np.exp(-t*7)*(.6+.4*np.abs(band(noise(3.2),6,40)*4))+boom(3.2,98,19,1.8)*1.5+norm(band(noise(3.2),30,260))*np.exp(-t*1.8)*.9),2.4),2.2,.38,.9)
t=T(2.4); S['bosssteam']=norm(norm(band(noise(2.4),700,7500))*env(t,(0,0),(.25,1),(1.2,.8),(2.4,0))+norm(band(noise(2.4),120,700))*env(t,(0,0),(.4,.6),(2.4,0))*.6)
LOUD={'cutdull':.6,'coloswing':.8,'bosssteam':.6,'falcall1':.75,'falcall2':.75,'cologrowl1':.85,'cologrowl2':.85}
args=sys.argv[1:]; wav=None
if '-w' in args: i=args.index('-w'); wav=args[i+1]; args=args[:i]
b=open(args[0],'rb').read(); n=struct.unpack('<i',b[:4])[0]; p=4; old={}
for _ in range(n): k=b[p:p+12].rstrip(b'\0').decode(); l=struct.unpack('<i',b[p+12:p+16])[0]; old[k]=b[p+16:p+16+l]; p+=16+l
add=0
for k,x in S.items():
    assert len(k)<=12,k; x=band(x,52,10400,.12); x=fade(norm(x-np.mean(x),LOUD.get(k,.92))); u=np.sign(x)*np.log1p(255*np.abs(x))/np.log(256); old[k]=np.round((u+1)/2*255).astype('u1').tobytes(); add+=len(old[k]); assert np.isfinite(x).all(),k
    if wav:
        with wave.open(f'{wav}/{k}.wav','wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(R); w.writeframes((x*32000).astype('<i2').tobytes())
o=struct.pack('<i',len(old))+b''.join(struct.pack('<12si',k.encode(),len(v))+v for k,v in old.items())
for f in args: open(f,'wb').write(o)
print(len(S),'sounds more,',add//1024,'KB; now',len(old),'and',len(o)//1024,'KB')

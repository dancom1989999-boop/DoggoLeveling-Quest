# His own sounds, made with maths like the others, nobody else's: added to sounds.pak.   python3 rodsounds.py <tools folder of the mod> <sounds.pak to write or to add to> [folder for .wav]
import sys,struct,wave,os
src=open(sys.argv[1]+'/sounds.py').read().split('\n');body=[];keep=False
for l in src:
    if l.startswith(('def ','R=')): keep=l.startswith('def ');body.append(l)
    elif keep and l.startswith('    '): body.append(l)
    else: keep=False
exec('import numpy as np\n'+'\n'.join(body),globals());rng=np.random.default_rng(1717);S={}
def fire(s,g=1.): t=T(s);return norm(band(noise(s),260,3800)*(.6+.4*np.abs(band(noise(s),3,22)*5)))*g+norm(band(noise(s)*(rng.random(len(t))>.9965),900,6500))*.45*g
def throat(s,f,shape,rough,e,hot=.3): t=T(s);low=np.sin(sweep(f*.5*env(t,*shape)))*.8;return drive(norm(roar(s,f,shape,rough,.45)*.8+low*.55+fire(s)[:len(t)]*hot*env(t,(0,.3),(s*.35,1),(s,.2))),1.9)*env(t,*e)
S['rodrroar']=room(throat(3.0,40,((0,.65),(.6,1.2),(1.6,1.35),(3.0,.5)),10,((0,0),(.3,.8),(.8,1),(2.1,.9),(3.0,0)),.4),1.3,.38,.3)
S['rodrhurt1']=room(throat(1.3,50,((0,1.15),(.2,1.35),(1.3,.6)),15,((0,0),(.07,1),(.8,.7),(1.3,0))),1.,.34,.2);S['rodrhurt2']=room(throat(1.5,38,((0,.8),(.4,1.2),(1.5,.6)),9,((0,0),(.2,1),(1.,.7),(1.5,0))),1.,.34,.2)
S['rodrkill1']=room(throat(1.6,33,((0,.9),(.6,1.05),(1.6,.7)),7,((0,0),(.25,1),(1.1,.8),(1.6,0)),.45),1.,.36,.2);S['rodrgrowl1']=throat(1.5,28,((0,.9),(.7,1.12),(1.5,.8)),6,((0,0),(.35,1),(1.,.8),(1.5,0)),.35)
t=T(1.5);S['rodrdrag']=norm(norm(band(noise(1.5),45,520)*(.5+.5*np.abs(band(noise(1.5),4,16)*5)))*env(t,(0,0),(.25,1),(1.,.8),(1.5,0))+boom(1.5,64,30,.5)*.7)
t=T(2.4);S['rodrburst']=room(drive(norm(norm(band(noise(2.4),500,7500))*np.exp(-t*9)*1.1+boom(2.4,88,17,1.6)*1.5+norm(band(noise(2.4),30,300))*np.exp(-t*2)*.9+fire(2.4)[:len(t)]*env(t,(0,0),(.3,.5),(2.4,0))),2.4),1.6,.36,.2)
LOUD={'rodrgrowl1':.85,'rodrdrag':.7};p=sys.argv[2];old={}
if os.path.exists(p):
    b=open(p,'rb').read();n=struct.unpack('<i',b[:4])[0];q=4
    for _ in range(n): k=b[q:q+12].rstrip(b'\0').decode();l=struct.unpack('<i',b[q+12:q+16])[0];old[k]=b[q+16:q+16+l];q+=16+l
add=0
for k,x in S.items():
    x=band(x,30,10400,.12);x=fade(norm(x-np.mean(x),LOUD.get(k,.92)));assert np.isfinite(x).all() and len(k)<=12;u=np.sign(x)*np.log1p(255*np.abs(x))/np.log(256);old[k]=np.round((u+1)/2*255).astype('u1').tobytes();add+=len(old[k])
    if len(sys.argv)>3:
        with wave.open(f'{sys.argv[3]}/{k}.wav','wb') as w: w.setnchannels(1);w.setsampwidth(2);w.setframerate(R);w.writeframes((x*32000).astype('<i2').tobytes())
open(p,'wb').write(struct.pack('<i',len(old))+b''.join(struct.pack('<12si',k.encode(),len(v))+v for k,v in old.items()));print(len(S),'sounds,',add//1024,'KB')

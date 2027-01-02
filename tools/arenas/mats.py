# The pictures of the arenas: tiles of our own sheets for the towns, and new ones made with maths. mats.py -> tex/*.png (1024, they all repeat)
import numpy as np, cv2, math
from PIL import Image
A='/root/x/DoggoMods-1.0.0/source/mods/DoggoMaps/art/'; N=1024
def noise(seed,lo,hi,p=1.4,ax=1.,ay=1.):
    r=np.random.default_rng(seed); f=np.fft.rfft2(r.standard_normal((N,N))); ky=np.fft.fftfreq(N)[:,None]*N*ay; kx=np.fft.rfftfreq(N)[None]*N*ax; k=np.hypot(kx,ky); w=np.where((k>=lo)&(k<=hi),1/np.maximum(k,1)**p,0); n=np.fft.irfft2(f*w,(N,N)); return n/n.std()
def col(h): return np.array([h>>16&255,h>>8&255,h&255],float)/255
def rel(h,k,d=(-.5,-.6)): gx=np.roll(h,-1,1)-np.roll(h,1,1); gy=np.roll(h,-1,0)-np.roll(h,1,0); return np.clip(1+k*(gx*d[0]+gy*d[1])*-1,.3,1.8)
def save(n,a): Image.fromarray((np.clip(a,0,1)*255+.5).astype(np.uint8)).resize((N,N),Image.LANCZOS).save('/root/ar/tex/%s.png'%n)
def crop(src,x,y,s): return np.asarray(Image.open(A+src).convert('RGB').crop((x,y,x+s,y+s)).resize((N,N),Image.LANCZOS),float)/255
S='shig_sheet.jpg'; U='utgard_atlas.jpg'
save('wall',crop(S,0,0,1024)); save('cobble',crop(S,1024,0,1024)); save('tiles_red',crop(S,0,1024,1024)); save('tiles_blue',crop(S,1024,1024,1024)); save('floor',crop(S,2048,1024,1024)); save('leaves',np.clip(crop(S,3072,1024,1024)*1.25,0,1))
save('block',crop(U,0,512,512)); save('board',crop(U,512,0,512)); save('beam',crop(U,1024,0,512)); save('slate',crop(U,1536,0,512)); save('mud',crop(U,512,512,512)); save('iron',crop(U,1024,512,512)); save('straw',crop(U,1536,512,512)); save('ashlar',crop(U,512,1536,512)); save('moor',crop(U,0,1536,512))
save('books',crop(U,1024,1024,512)); save('pane',crop(U,1024,1536,512))
save('brick',crop(S,0,2048,512))
save('rock',np.clip(np.asarray(Image.open(A+'cave_rock.jpg').convert('RGB').resize((N,N)),float)/255*1.5,0,1))
# sand with ripples and small stones
h=noise(1,2,30,1.2)*.5+noise(2,30,400,.6)*.35; rip=np.sin((np.mgrid[0:N,0:N][0]/N*26+noise(3,1,6,1)*.5)*2*math.pi)*.35; H=h+rip*(noise(4,1,4)>0)*.5; c=col(0xD9BE8E)[None,None]*(1+.05*h+.035*noise(5,100,512,0))[...,None]*rel(H,.10)[...,None]; st=noise(6,60,200,.3)>3.0; c=np.where(cv2.dilate(st.astype(np.uint8),np.ones((3,3)))[...,None]>0,c*.72,c); save('sand',c)
# dry earth and grass for playing fields
g=noise(8,1,14,1.3); d=noise(9,200,512,0); gr=col(0x5E7A35)[None,None]*(1+.13*d+.10*noise(10,20,90,.4))[...,None]; e=col(0x9A7E55)[None,None]*(1+.07*d+.07*noise(11,8,80,.8))[...,None]; k=np.clip((g+noise(12,40,300,.5)*.35)*1.6+1.25,0,1)[...,None]; save('field',(e*(1-k)+gr*k)*rel(noise(13,20,400,.7),.07)[...,None])
save('grass',gr*(1+.10*noise(14,2,12,1)[...,None])*rel(noise(15,60,500,.3),.07)[...,None])
save('earth',e*rel(noise(16,10,300,.9),.12)[...,None])
# parquet: fingers of a sports floor, 3.2 m
def strips(rows,cols,c0,c1,seed,gap=1.2,gloss=.03):
    r=np.random.default_rng(seed); y,x=np.mgrid[0:N,0:N]; ry=y*rows//N; off=(r.permutation(rows)/rows)[ry]; u=(x/N*cols+off*cols*.999)%cols; cx=u.astype(int); t=r.random((rows,cols))[ry,cx]; fy=(y*rows/N%1); fx=u%1; gr=noise(seed+1,4,500,.8,.08,1.)
    c=(col(c0)*(1-t[...,None])+col(c1)*t[...,None])*(1+gloss*gr)[...,None]; e=np.minimum(np.minimum(fy,1-fy)*N/rows,np.minimum(fx,1-fx)*N/cols); return c*np.clip(.62+e/gap*.38,.62,1)[...,None]
save('parquet',strips(32,4,0xC98F4E,0xE0AE6E,21)); save('pine',strips(8,1,0xB88A54,0xD3A86E,25,2.,.07)); 
# plain things that take any colour: plaster, painted steel, cloth, a rubber floor
save('plain',np.clip(.90+.018*noise(31,1,20,1.)+.014*noise(32,60,512,0),0,1)[...,None]*np.ones(3)*rel(noise(33,10,250,.9),.03)[...,None])
y,x=np.mgrid[0:N,0:N]/N; w=np.sin(x*2*math.pi*128)*np.sin(y*2*math.pi*128); save('cloth',np.clip(.86+.05*w+.03*noise(35,1,16,1.),0,1)[...,None]*np.ones(3))
p=.88+.02*noise(37,2,40,1.); sc=noise(38,8,500,.4,.15,1.)>2.9; save('steel',np.where(sc,p*.9,p)[...,None]*np.ones(3))
b=np.minimum(np.minimum(x*4%1,1-x*4%1),np.minimum(y*4%1,1-y*4%1))*256; save('panel',(np.clip(.60+b/5*.3,.6,.9)+.012*noise(39,60,400,0))[...,None]*np.ones(3))
# white blocks of a sports hall (40 x 20 cm)
ry=(y*8).astype(int); u=(x*4+.5*(ry%2))%4; fx,fy=u%1,y*8%1; e=np.minimum(np.minimum(fx,1-fx)*256,np.minimum(fy,1-fy)*128); t=np.random.default_rng(3).random((8,4))[ry,u.astype(int)]; save('cinder',((.80+.06*t)*np.clip(.72+e/6*.28,.72,1)+.014*noise(41,100,512,0)+.01*noise(42,4,60,.8))[...,None]*np.ones(3)*rel(np.clip(e,0,8)/8,.25)[...,None])
# slime / lava: skin with bright cracks (white: the corner colour makes it green or red)
v=np.abs(noise(51,2,26,1.5)); q=np.abs(noise(52,2,40,1.6)); l=np.clip(1-v*2.2,0,1)**2*.8+np.clip(1-q*3,0,1)**2*.35; save('melt',np.clip(.30+.10*noise(53,2,60,1.1)[...]+l*.75,.1,1)[...,None]*np.ones(3))
q=crop(U,1024,0,512); q=q/q.mean((0,1)); q=1+(q-1)*.5; save('grain',q*np.array([.60,.45,.30]))

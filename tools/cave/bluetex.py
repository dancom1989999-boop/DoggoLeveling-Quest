# The blue crystal of the Crystal Caverns: eight faces side by side, each with depth, cracks inside, veins of light and bright edges. It goes on from top to bottom.   python3 bluetex.py <out.jpg>
import sys,numpy as np
from PIL import Image
from scipy import ndimage as nd
S=1024; r=np.random.default_rng(12); Y,X=np.mgrid[0:S,0:S]/S; F=S//8
def soft(sx,sy): a=nd.gaussian_filter(r.normal(size=(S,S)),(sy,sx),mode='wrap'); return (a-a.min())/np.ptp(a)
def rough(a,k=1.): m,s=np.median(a),a.std(); return np.clip(.5+(a-m)/s*.17*k,0,1)
deep=rough(soft(9,120)); cloud=rough(soft(26,48)); fine=rough(soft(1.3,16)); L=.50+.26*(deep-.5)+.30*(cloud-.5)+.10*(fine-.5)
light=np.zeros((S,S)); dark=np.zeros((S,S))
def line(x0,y0,x1,y1,w,k,into):                               # a crack: a thin bright line that fades to one side
    n=int(max(abs(x1-x0),abs(y1-y0))*2)+2; t=np.linspace(0,1,n); xs=x0+(x1-x0)*t; ys=y0+(y1-y0)*t; q=np.zeros((S,S)); q[np.round(ys).astype(int)%S,np.clip(np.round(xs).astype(int),0,S-1)]=1
    a=nd.gaussian_filter(q,w,mode='wrap'); into+=a/max(a.max(),1e-9)*k
for f in range(8):
    a,b=f*F,(f+1)*F
    for _ in range(9): y=r.uniform(0,S); s=r.choice([-1,1])*r.uniform(.25,1.1); x0,x1=(a+3,r.uniform(a+F*.4,b-3)) if r.random()<.5 else (r.uniform(a+3,a+F*.6),b-3); line(x0,y,x1,y+s*(x1-x0),.8,r.uniform(.25,.7),light)
    for _ in range(5): y=r.uniform(0,S); x=r.uniform(a+10,b-10); line(x,y,x+r.uniform(-14,14),y+r.uniform(90,330),1.1,r.uniform(.15,.45),light)
    for _ in range(4): y=r.uniform(0,S); s=r.choice([-1,1])*r.uniform(.3,.9); line(a+4,y,b-4,y+s*F,5.,r.uniform(.15,.35),dark)
    for _ in range(3):                                         # flat planes inside that catch the light
        y=r.uniform(0,S); h=r.uniform(60,190); s=r.uniform(-.9,.9); u=(X*S-a)/F; d=((Y*S-y-s*(X*S-a))%S); m=(u>0)&(u<1)&(d<h); L[m]+=(.10*(1-d/h))[m]
u=(X*8)%1; edge=np.exp(-u/.035)+np.exp(-(1-u)/.035); L+=.34*edge-.10*np.exp(-((u-.5)/.3)**2)*0
L=np.clip(L+.46*np.clip(light,0,1)-.35*np.clip(dark,0,1),0,1.25)[...,None]
c0,c1,c2,c3=[np.array(c,float) for c in((14,38,96),(44,116,214),(126,198,250),(238,250,255))]
C=np.where(L<.42,c0+(c1-c0)*np.clip(L/.42,0,1),np.where(L<.8,c1+(c2-c1)*(L-.42)/.38,c2+(c3-c2)*np.clip((L-.8)/.4,0,1)))
Image.fromarray(np.uint8(np.clip(C,0,255))).save(sys.argv[1],quality=90,subsampling=0)

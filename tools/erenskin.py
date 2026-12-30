# The Attack Titan's skin: deeper lines between the muscles, redder flesh in them, brighter eyes and teeth. And the same skin while he burns: charred, with fire in every line.
#   python3 erenskin.py <erentex.bin> <pc art> <the old pictures>
import sys,struct,numpy as np,etcpak; from PIL import Image; from scipy.ndimage import gaussian_filter as G
texf,art,src=sys.argv[1:4]; op=lambda n:np.asarray(Image.open(src+'/eren_%s.jpg'%n).convert('RGB'),float)/255; out={}
def cloud(h,w,p,seed,lo=2,hi=400):
    k=np.random.RandomState(seed); fy=np.fft.fftfreq(h)[:,None]*h; fx=np.fft.fftfreq(w)[None]*w; R=np.hypot(fx,fy*w/h); a=np.fft.ifft2(np.fft.fft2(k.normal(size=(h,w)))*np.where((R>=lo)&(R<hi),1/np.maximum(R,1)**p,0)).real; return (a-a.mean())/a.std()
for n in('body','face'):
    a=op(n); h,w=a.shape[:2]; nr=np.asarray(Image.open(src+'/eren_%s_n.jpg'%n).convert('RGB').resize((w,h),Image.BICUBIC),float)/255*2-1; L=a.mean(2)
    slope=np.hypot(nr[...,0],nr[...,1]); crease=np.clip((G(slope,2)-G(slope,40)*.6)*3.2,0,1); dark=np.clip((G(L,28)-G(L,2.5))*5,0,1); line=np.clip(crease*.55+dark*.75,0,1); lit=np.clip((G(L,2)-G(L,34))*3.2,-.5,.6)
    keep=np.ones((h,w)); 
    if n=='face': keep[:,int(w*.80):]=0; keep[int(h*.60):,:int(w*.19)]=0; keep[int(h*.68):,int(w*.62):]=0; keep=G(keep,3)      # eyes, tongue and teeth have their own place
    K=keep[...,None]; f=a*(1+.55*lit[...,None])+(a-G(a,(2.2,2.2,0)))*.9; f=f*(1-.42*line[...,None]*[.62,1,1.05]); g=f.mean(2,keepdims=True); f=g+(f-g)*1.18; f*=[1.05,1.0,.95]; f=f*(1+.035*cloud(h,w,1.2,3)[...,None]); f=np.clip(f,0,1)*K+a*(1-K)
    if n=='face':
        y,x=np.mgrid[:h,:w]; eye=(x>w*.815)&(y<h*.37); f[eye]=np.clip(a[eye]*[1.3,1.9,1.6],0,1); teeth=(x>w*.625)&(y>h*.69); t=np.clip((L-.38)*3,0,1)[...,None]; f=np.where(teeth[...,None],np.clip(a*(1-t)+t*np.clip(a*1.25+[.05,.045,.0],0,1),0,1),f)
    out[n]=np.clip(f,0,1)
    # burning
    v=np.exp(-(cloud(h,w,1.7,8,3,160)/.055)**2)*.9+np.exp(-(cloud(h,w,1.6,9,6,240)/.04)**2)*.6; heat=np.clip(G(line,1.2)*1.35+v*np.clip(.35+.5*cloud(h,w,2,4,1,20),0,1),0,1.25); heat=np.maximum(heat,.75*G(heat,7)); char=f*[.40,.30,.27]*(1+.25*cloud(h,w,.8,12)[...,None])
    ramp=np.stack([np.interp(heat,[0,.25,.55,.85,1.2],[0,.5,1,1,1]),np.interp(heat,[0,.25,.55,.85,1.2],[0,.05,.30,.62,.93]),np.interp(heat,[0,.25,.55,.85,1.2],[0,.01,.03,.12,.55])],-1); b=np.clip(char+ramp,0,1)
    if n=='face':
        b=b*K+np.clip(a*[.8,.55,.5],0,1)*(1-K); e=np.clip(a[eye].max(1,keepdims=True)*2.3,0,1); b[eye]=e*[1,.86,.45]+(1-e)*[.25,.02,0]; b=np.where(teeth[...,None],f*[1.0,.80,.62],b)
        o=np.zeros((h,w)); 
        for cx in(.298,.446): o+=np.exp(-(((x-w*cx)/(w*.045))**2+((y-h*.405)/(h*.055))**2)*1.2)      # his eye sockets glow
        b=np.clip(b+o[...,None]*[.8,.28,.03]*K,0,1)
    out[n+'_fire']=b; glow=np.clip(ramp*K if n=='face' else ramp,0,1)
    if n=='face': glow[eye]=b[eye]
    out[n+'_glow']=glow
    s=nr.copy(); s[...,:2]*=1.75; s[...,2]=np.sqrt(np.clip(1-(s[...,:2]**2).sum(-1),.08,1)); out[n+'_n']=np.clip(s*.5+.5,0,1)
ims={k:Image.fromarray((v*255).round().astype('u1')) for k,v in out.items()}; ims['hair']=Image.open(src+'/eren_hair.jpg').convert('RGB')
for k,m in ims.items():
    g=m.copy(); g.thumbnail((1024,1024) if k.endswith('_n') or k.endswith('_glow') else (2048,2048),Image.LANCZOS); g.save(art+'/eren_%s.jpg'%k,quality=89)
def pack(m,most):
    w,h=m.size
    while max(w,h)>most: w//=2; h//=2
    m=m.resize((w,h),Image.LANCZOS).convert('RGBA').transpose(Image.FLIP_TOP_BOTTOM); chain=b''; a,b=w,h
    while 1:
        g=m.resize((max(a,4),max(b,4)),Image.BOX if max(a,b)>4 else Image.NEAREST); chain+=etcpak.compress_etc2_rgb(np.array(g).tobytes(),*g.size)
        if a==1 and b==1: break
        a=max(1,a//2); b=max(1,b//2)
    return struct.pack('<4i',w,h,45,len(chain))+chain
o=b''.join(pack(ims[k],n) for k,n in(('body',1024),('face',1024),('hair',512),('body_n',512),('face_n',512),('body_fire',1024),('face_fire',1024),('body_glow',512),('face_glow',512))); open(texf,'wb').write(o); print('erentex',len(o)//1024,'KB')
im=Image.new('RGB',(2400,1200)); [im.paste(ims[k].resize((600,600)),(i%4*600,i//4*600)) for i,k in enumerate(('body','face','body_fire','face_fire','body_n','body_glow','face_glow','hair'))]; im.save('/tmp/m/eskin.png')

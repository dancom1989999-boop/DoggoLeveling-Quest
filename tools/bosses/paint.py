exec(open('/tmp/bb/better.py').read().split("parts={}\nfor o in env")[0].replace("env=UnityPy.load('/root/qd/data.unity3d')","")); exec("def rounder"+open('/tmp/bb/better.py').read().split("def rounder",1)[1])
import pickle
parts,Q=pickle.load(open('/tmp/bb/round.pkl','rb')); 
for q in Q.values(): q['ao']=np.nan_to_num(q['ao'],nan=.9)
ONLY=sys.argv[1:]
def ridge(m,px):
    """1 inside, rounded off to 0 over px dots at the edge."""
    d=cv2.distanceTransform((m>.5).astype(np.uint8),cv2.DIST_L2,5); x=np.clip(d/px,0,1); return np.sqrt(np.clip(1-(1-x)**2,0,1))
def redness(c): return np.clip((c[...,0]-(c[...,1]+c[...,2])/2)/(c[...,0]+.02),0,1)
def cavity(H,s): return np.clip((H-G(H,s))/(np.abs(H-G(H,s)).mean()*3+1e-9),-1,1)

def muscle(S,red,size=1.3):
    """Raw muscle: threads in bundles, wet, with thin white tissue between them."""
    S.flow(1,7); f=S.fibre(size,26,1); b=S.fibre(size*3.5,40,2); w=S.fibre(size*.6,30,3)
    h=.012*np.clip(f,-2,2)+.03*np.clip(b,-2,2)
    l=np.clip(1+.16*f+.2*b,.35,1.7); return h,l,sm(1.5,2.6,w+.5*b)

def armoured_body():
    p,q=parts['Body'],Q['Body']; S=Sheet('TitanArmouredBodyJpeg',2048,2048,[(p,q,0)]); c=S.cpad; r=G(redness(c),1); M=sm(.62,.74,r); plate=1-M; px=.05/S.t
    mh,ml,mw=muscle(S,M); R=ridge(1-M,max(4,.14/S.t)); seam=np.exp(-(cv2.distanceTransform((M<.5).astype(np.uint8),cv2.DIST_L2,5)*S.t/.035)**2)*plate
    l=S.lum; l=l/np.maximum(G(l*plate,60)/np.maximum(G(plate,60),.02),.05); big=G(l,5)-1                             # the painted shapes as height
    crack=S.cells(1.1); fine=S.cells(4.5); k1=(1-sm(.0,.035,crack))*sm(.45,.62,S.noise(.5,2)); k2=(1-sm(0,.05,fine))*sm(.52,.68,S.noise(.9,2)); n=S.noise(2.5,4)-.5; pit=sm(.70,.80,S.noise(14,2)); S.flow(1,8); gr=S.fibre(1.0,18,5)
    H=plate*(.12*R+.16*np.clip(big,-.5,.5)*R-.05*k1-.018*k2+.03*n-.012*pit+.004*gr)+M*(mh-.03)
    low=G(H,.05/S.t); push(p,q,0,S,low); nrm=S.bumps(H-low*.6,1.15)
    base=np.array([.735,.645,.505],np.float32); old=G(c,1.0); mean=G(old*plate[...,None],80)/np.maximum(G(plate,80),.02)[...,None]
    pl=.55*old*1.12+.45*base*np.clip(l,.4,1.6)[...,None]; pl=pl*(1+.30*n+.05*gr+.10*(S.noise(.35,2)-.5))[...,None]; pl=lay(pl,.55*sm(.5,.75,S.noise(.7,3))*.5,[.42,.33,.24]); edge=sm(.35,.8,R)*(1-sm(.8,.99,R)); pl=lay(pl,edge*.45*plate,[.93,.86,.72]); pl=lay(pl,np.clip(k1*.85+k2*.55+pit*.3,0,1),[.17,.10,.07]); pl=lay(pl,seam*.75,[.16,.05,.035])
    mu=np.array([.50,.075,.055],np.float32)*(np.clip(S.lum/.17,.45,1.5)*ml)[...,None]; mu=lay(mu,mw*.35,[.80,.52,.44])
    out=pl*plate[...,None]+mu*M[...,None]; cv=cavity(G(H,1.5),14); out=grade(out,(1+.16*cv)*(.35+.65*np.clip(S.ao*1.08,0,1))); save('ArmouredBodyDark',out,nrm,S)
def armoured_head():
    p,q=parts['Head'],Q['Head']; S=Sheet('TitanArmouredHeadTest',2048,2048,[(p,q,0)]); c=S.cpad; M=sm(.62,.74,G(redness(c),1)); plate=1-M; mh,ml,mw=muscle(S,M,1.5); R=ridge(1-M,max(4,.06/S.t)); l=S.lum/np.maximum(G(S.lum*plate,40)/np.maximum(G(plate,40),.02),.05); big=G(l,3)-1
    crack=S.cells(4); n=S.noise(9,4)-.5; k1=(1-sm(0,.04,crack))*sm(.5,.66,S.noise(1.6,2)); S.flow(1,8); gr=S.fibre(1,18,5); pit=sm(.7,.8,S.noise(45,2))
    H=plate*(.03*R+.05*np.clip(big,-.5,.5)-.012*k1+.010*n-.003*pit+.0012*gr)+M*(mh*.35-.008); low=G(H,.02/S.t); push(p,q,0,S,low*.8); nrm=S.bumps(H-low*.5,1.15)
    pl=.6*G(c,.8)*1.12+.4*np.array([.735,.645,.505],np.float32)*np.clip(l,.4,1.6)[...,None]; pl=pl*(1+.30*n+.05*gr)[...,None]; pl=lay(pl,np.clip(k1*.8+pit*.3,0,1),[.17,.10,.07]); mu=np.array([.50,.075,.055],np.float32)*(np.clip(S.lum/.17,.45,1.5)*ml)[...,None]; mu=lay(mu,mw*.3,[.80,.52,.44])
    out=pl*plate[...,None]+mu*M[...,None]; cv=cavity(G(H,1.5),14); save('ArmouredHeadDark',grade(out,(1+.18*cv)*(.4+.6*np.clip(S.ao*1.08,0,1))),nrm,S)
def female_body():
    p,q=parts['Body:Mesh'],Q['Body:Mesh']; S=Sheet('FinalBodyTrans',2048,2048,[(p,q,0)]); c=S.cpad; M=sm(.66,.84,G(redness(c),1.2)); skin=1-M; dark=1-sm(.10,.30,S.lum*(1+M*1.5)); mh,ml,mw=muscle(S,M,1.4); R=ridge((G(skin,1.5)*(1-dark))>.5,max(4,.10/S.t)); 
    l=S.lum/np.maximum(G(S.lum*skin,50)/np.maximum(G(skin,50),.02),.05); big=G(l,4)-1; S.flow(1,7); t=S.fibre(1.2,34,7); t2=S.fibre(4.5,46,8); n=S.noise(3,4)-.5; po=sm(.66,.8,S.noise(22,2)); ve=1-sm(0,.05,np.abs(S.noise(1.3,3)-.5)); ve*=sm(.45,.6,S.noise(.6,2))
    H=skin*(.05*R+.09*np.clip(big,-.5,.5)+.002*np.clip(t,-2,2)+.005*np.clip(t2,-2,2)+.008*n-.004*po+.012*ve)+M*(mh*.8-.012)-.03*G(dark,1)
    low=G(H,.04/S.t); push(p,q,0,S,low); nrm=S.bumps(H-low*.55,1.1)
    sk=G(c,.8); sk=sk*(1+.025*np.clip(t,-2,2)+.025*np.clip(t2,-2,2)+.24*n)[...,None]; sk=lay(sk,sm(.52,.72,S.noise(1.1,3))*.35,[.80,.36,.30]); sk=lay(sk,ve*.22,[.52,.20,.25]); sk=lay(sk,po*.16,[.55,.22,.18]); 
    mu=np.array([.58,.05,.05],np.float32)*(np.clip(S.lum/.14,.3,1.7)*ml)[...,None]; mu=lay(mu,mw*.4,[.90,.58,.52])
    out=sk*skin[...,None]+mu*M[...,None]; cv=cavity(G(H,1.5),14); save('Annie_Body',grade(out,(1+.17*cv)*(.4+.6*np.clip(S.ao*1.05,0,1))),nrm,S)
def female_head():
    p,q=parts['HeadnHands:Mesh'],Q['HeadnHands:Mesh']; S=Sheet('FinalHeadTrans',2048,2048,[(p,q,0)]); c=S.cpad; yel=sm(.15,.3,(np.minimum(c[...,0],c[...,1])-c[...,2]))*sm(.0,.12,.16-np.abs(c[...,0]-c[...,1])); white=sm(.62,.72,c.min(2)); yy,xx=np.mgrid[0:S.h,0:S.w]; eye=((xx>.75*S.w)&(yy<.27*S.h)).astype(np.float32); M=sm(.66,.84,G(redness(c),1.2))*(1-yel); skin=np.clip(1-M-yel-white,0,1)*(1-eye); mh,ml,mw=muscle(S,M,1.4)
    S.flow(1,6); hr=S.fibre(.9,46,9); h2=S.fibre(3,60,10); n=S.noise(14,4)-.5; po=sm(.66,.8,S.noise(70,2)); cr=(1-sm(0,.05,S.cells(6)))*white*(1-eye); big=G(S.lum,4)-G(S.lum,40)
    H=(1-eye)*(.03*big+yel*(.006*np.clip(hr,-2,2)+.014*np.clip(h2,-2,2))+skin*(.0022*n-.0012*po)+M*mh*.4+white*(.006*n-.006*cr)); nrm=S.bumps(H,1.0)
    out=c.copy(); hair=c*(1+.17*np.clip(hr,-2.2,2.2)+.13*np.clip(h2,-2,2))[...,None]; hair=lay(hair,.35*sm(.8,2.2,hr+.6*h2),[1,.95,.72]); out=out*(1-yel[...,None])+hair*yel[...,None]
    sk=c*(1+.16*n)[...,None]; sk=lay(sk,sm(.52,.72,S.noise(5,3))*.20,[.82,.42,.36]); sk=lay(sk,po*.10,[.6,.28,.22]); out=out*(1-skin[...,None])+sk*skin[...,None]
    mu=np.array([.58,.05,.05],np.float32)*(np.clip(S.lum/.14,.3,1.7)*ml)[...,None]; mu=lay(mu,mw*.35,[.9,.58,.52]); out=out*(1-(M*(1-eye))[...,None])+mu*(M*(1-eye))[...,None]
    cry=c*np.array([.80,.90,.97],np.float32)*(1+.3*n)[...,None]; cry=lay(cry,cr*.6,[.40,.56,.66]); wk=white*(1-eye)*(1-yel); out=out*(1-wk[...,None])+cry*wk[...,None]
    cv=cavity(G(H,1.2),12)*(1-eye); a=.5+.5*np.clip(S.ao*1.15,0,1); a=a*(1-eye)+eye; save('Annie_Face',grade(out,(1+.14*cv)*a),nrm,S)
def bend(q,s):
    """Above 0 on ridges, below 0 in creases."""
    v=q['v']*s; n=normals(q); t=q['tri']; a=np.zeros_like(v); c=np.zeros(len(v))
    for i in range(3):
        for j in range(3):
            if i!=j: np.add.at(a,t[:,i],v[t[:,j]]); np.add.at(c,t[:,i],1)
    x=np.einsum('ij,ij->i',v-a/np.maximum(c,1)[:,None],n)
    for k in range(6):
        y=np.zeros(len(v))
        for i in range(3):
            for j in range(3):
                if i!=j: np.add.at(y,t[:,i],x[t[:,j]])
        x=.5*x+.5*y/np.maximum(c,1)
    return np.clip(x/np.percentile(np.abs(x),85),-1.5,1.5)
def warhammer():
    p,q=parts['WarhammerTitan'],Q['WarhammerTitan']; ao=q['ao']; q['ao']=bend(q,p['s']); S=Sheet('WarhammerDiffuse',2048,2048,[(p,q,0)]); bn=S.ao; q['ao']=ao; S=Sheet('WarhammerDiffuse',2048,2048,[(p,q,0)]); c=S.cpad; brown=sm(.25,.42,G(redness(c),1)); blue=sm(.1,.3,c[...,2]-c[...,0]); eye=cv2.dilate(blue,np.ones((61,61))); body=1-brown; S.flow(.6,10)
    f=S.fibre(1.6,44,1); b=S.fibre(5.5,70,2); big=G(S.noise(1.2,3),3)-.5; n=S.noise(6,4)-.5; k1=(1-sm(0,.03,S.cells(1.3)))*sm(.5,.64,S.noise(.55,2)); k2=(1-sm(0,.05,S.cells(5)))*sm(.56,.7,S.noise(1.0,2)); hollow=np.clip(1-S.ao,0,1)
    f2=S.fibre(1.2,24,3); edge=np.exp(-(cv2.distanceTransform((brown<.5).astype(np.uint8),cv2.DIST_L2,5)*S.t/.02)**2)*body
    old=cv2.resize(picture('Warhammer_Normal'),(S.w,S.h),interpolation=cv2.INTER_AREA).astype(np.float32)/255*2-1
    # a proper stomach: six-pack, side muscles, hip lines and a navel, worked into the body
    wx,wh=(S.noise(.9,2)-.5)*.16,(S.noise(1.1,2)-.5)*.20; X=np.abs(S.p[...,0]+wx*.5); hh=-S.p[...,2]+wh; B=sm(.15,.55,S.n[...,1])*sm(10.5,11.0,hh)*(1-sm(14.9,15.5,hh))*(1-sm(1.55,1.8,X)); W=np.interp(hh,[10.8,11.4,12.6,13.6,15.1],[.18,.42,.74,.86,.90]); lines=[15.15,14.35,13.55,12.72,10.7]; hc=hh-.10*(X/np.maximum(W,.1))**2
    col=np.sqrt(np.clip(1-(np.abs(X-.03-W/2)/(W/2))**2.2,0,1)); row=np.zeros_like(X)
    for a,b in zip(lines[:-1],lines[1:]): u=(hc-b)/(a-b); row=np.where((u>0)&(u<1),np.clip(1-np.abs(2*u-1)**(3 if a-b<1 else 6),0,1)**.6,row)
    pack=col*row; side=(1-sm(-.05,.12,W-X))*sm(12.3,12.9,hh)*(.5+.5*np.sin((hh+.75*X)*2*np.pi/.62))**.8*(1-sm(1.35,1.65,X))
    ax,ah,bx,bh=1.62,12.35,.30,10.85; tt=np.clip(((X-ax)*(bx-ax)+(hh-ah)*(bh-ah))/((bx-ax)**2+(bh-ah)**2),0,1); vl=np.exp(-(np.hypot(X-ax-tt*(bx-ax),hh-ah-tt*(bh-ah))/.075)**2); nav=np.exp(-(np.hypot(X,(hh-12.62)*.8)/.085)**2)
    sculpt=B*(.075*pack+.026*side-.038*vl-.06*nav); calm=1-B; n=n*(.45+.55*calm); k1=k1*(1-.35*B); k2=k2*(1-.4*B); bn=bn*calm; old=old*calm[...,None]+np.array([0,0,1],np.float32)*B[...,None]; hollow=hollow*(1-.8*B)
    H=sculpt+body*(.0012*np.clip(f,-2,2)+.010*n+.03*(S.noise(1.6,2)-.5)*calm+.012*bn-.022*k1-.008*k2)+brown*(.008*f2-.03); low=G(H,.03/S.t); push(p,q,0,S,low*.8+sculpt*.2); nn=S.bumps(H-low*.4*calm-sculpt*.35,1.25); nrm=np.stack([nn[...,0]+old[...,0]*1.2*(1-eye),nn[...,1]+old[...,1]*1.2*(1-eye),nn[...,2]*np.maximum(old[...,2],.4)],2); nrm/=np.linalg.norm(nrm,axis=2,keepdims=True)
    w=np.array([.86,.87,.87],np.float32)*(1+.20*n+.14*(S.noise(.5,2)-.5)*(1-.7*B)+.05*bn)[...,None]; groove=np.clip(1-pack/.75,0,1)*sm(-.02,.06,W-X)*sm(11.0,11.6,hh)*(1-sm(14.9,15.2,hh)); gr2=np.clip(.27*groove+.20*vl+.55*nav+.14*(1-sm(.1,.5,side))*(1-sm(-.05,.12,W-X))*sm(12.6,13,hh)*(1-sm(1.3,1.6,X)),0,1)*B; w=lay(w,gr2*.62,[.36,.38,.45]); w=lay(w,sm(.75,1,pack)*B*.18,[1,1,1]); w=lay(w,np.clip(-bn,0,1)*.42,[.40,.42,.49]); w=lay(w,np.clip(bn-.2,0,1)*.35,[1,1,1]); w=lay(w,np.clip(hollow*1.7,0,1)*.75,[.36,.38,.44]); w=lay(w,sm(.55,.75,S.noise(.8,3))*.18*(1-B),[.62,.60,.58]); w=lay(w,k1*.75+k2*.4*(1-k1),[.26,.27,.32]); w=lay(w,edge*.6,[.30,.12,.10])
    fl=np.array([.52,.13,.10],np.float32)*(1+.2*f2+.1*b)[...,None]; fl=lay(fl,sm(1.4,2.4,f2)*.4,[.86,.6,.5]); out=w*body[...,None]+fl*brown[...,None]; out=out*(1-eye[...,None])+c*eye[...,None]
    cv=cavity(G(H,1.5),16)*(1-eye); out=grade(out,1+.14*cv); nrm=nrm*(1-eye[...,None])+np.array([0,0,1.])*eye[...,None]
    save('WarhammerTitan',out,nrm,S)
def beast(name,mi,w,h,fur):
    qs=[(parts[n],Q[n],parts[n]['mats'].index(name)) for n in('Beast','Left Arm','Left Leg','Right Arm','Right Leg') if name in parts[n]['mats']]; S=Sheet(name+'_BM',w,h,qs); c=S.cpad; old=cv2.resize(picture(name+'__n'),(w,h),interpolation=cv2.INTER_AREA).astype(np.float32)/255*2-1; hsv=cv2.cvtColor(np.clip(c,0,1),cv2.COLOR_RGB2HSV)
    if fur=='all': F=np.ones((h,w),np.float32)
    elif fur=='face': F=np.zeros((h,w),np.float32)
    else: F=sm(.24,.36,G(hsv[...,1],5))*(1-sm(.40,.5,G(S.lum,5)))
    S.flow(1,5); a=S.fibre(.8,30,1); b=S.fibre(2.4,44,2); n=S.noise(6,4)-.5; po=sm(.64,.8,S.noise(30,2)); wr=(1-sm(0,.06,S.cells(9)))*sm(.4,.6,S.noise(1.5,2)); sharp=c+(c-G(c,2.2))*.9+(c-G(c,9))*.35
    H=F*(.012*np.clip(a,-2,2)+.030*np.clip(b,-2,2))+(1-F)*(.007*n-.003*po-.004*wr*(fur!='face')); nn=S.bumps(H,1.0 if fur!='face' else .5); nrm=np.stack([nn[...,0]+old[...,0]*1.25,nn[...,1]+old[...,1]*1.25,nn[...,2]*np.maximum(old[...,2],.35)],2); nrm/=np.linalg.norm(nrm,axis=2,keepdims=True)
    fu=sharp*np.array([1.22,1.12,1.0],np.float32)*np.clip(1+.24*np.clip(a,-2,2)+.26*np.clip(b,-2,2),.25,2)[...,None]; fu=lay(fu,.40*sm(1.1,2.6,a+.8*b),[.50,.38,.24]); sk=sharp*(1+.20*n-.12*po-.10*wr*(fur!='face'))[...,None]; sk=lay(sk,sm(.55,.75,S.noise(1.6,3))*.12*(fur!='face'),[.46,.34,.30]); out=fu*F[...,None]+sk*(1-F[...,None]); save(name,grade(out,(1+.12*cavity(G(H,1.2),12))*(.5+.5*np.clip(S.ao*1.12,0,1))),nrm,S)
jobs={'armoured_body':armoured_body,'armoured_head':armoured_head,'female_body':female_body,'female_head':female_head,'warhammer':warhammer,'Skin1':lambda:beast('Skin1',1,2048,1024,'face'),'Skin2':lambda:beast('Skin2',0,2048,2048,'some'),'Skin3':lambda:beast('Skin3',2,2048,2048,'some'),'Hair':lambda:beast('Hair',3,1024,1024,'all')}
def armoured_hair():
    p,q=parts['Hair'],Q['Hair']; S=Sheet('Hair_BM',1024,1024,[(p,q,0)]); S.c[:]=.8; S.lum[:]=.8; S.flow(0,5); a=S.fibre(.8,34,1); b=S.fibre(2.6,50,2); H=.006*np.clip(a,-2,2)+.014*np.clip(b,-2,2); out=np.array([.84,.80,.66],np.float32)*np.clip(1+.16*a+.18*b,.3,1.5)[...,None]; out=lay(out,.35*sm(1,2.4,a+.7*b),[1,.97,.86]); save('HairBlonde',grade(out,.3+.7*np.clip(S.ao*1.1,0,1)),S.bumps(H),S)
jobs['armoured_hair']=armoured_hair
for k,f in jobs.items():
    if not ONLY or k in ONLY:
        for q in Q.values(): q['d'][:]=0; q['dn'][:]=0
        t0=time.time(); f(); print(k,'%.0f s'%(time.time()-t0),flush=True); pickle.dump({n:(q['d'].copy(),q['dn'].copy()) for n,q in Q.items() if q['dn'].any()},open('/tmp/bb/disp_'+k,'wb'))
D={n:[np.zeros(len(q['v'])),np.zeros(len(q['v']))] for n,q in Q.items()}
for k in jobs:
    for n,(a,b) in pickle.load(open('/tmp/bb/disp_'+k,'rb')).items(): D[n][0]+=a; D[n][1]+=b
for n,q in Q.items(): q['d'],q['dn']=D[n]; finish(q,parts[n]['s'])
pickle.dump((parts,Q),open('/tmp/bb/done.pkl','wb'))

# The pictures of Crystal Caverns that repeat
import cv2,numpy as np,sys
sys.argv=['x','none','nothing']; exec(open('/tmp/map/textures.py').read().split('J=dict(')[0])
rd=lambda n: cv2.imread('/tmp/map/textures/'+n+'.jpg').astype(np.float32)/255
wr=lambda n,a: cv2.imwrite('paint/cave_%s.png'%n,np.uint8(np.clip(a,0,1)*255))
def grade(c,t,k): g=c.mean(2,keepdims=True); return (c*(1-k)+g*k)*np.float32(t)      # t: blue, green, red
r=rd('rock_color'); big=noise(3,911,5)[...,None]; v=noise(6,912,7,.6); vein=np.exp(-((v-.5)/.006)**2)[...,None]*sm(.45,.7,noise(4,913,5))[...,None]; dust=sm(.60,.85,noise(9,914,6))[...,None]
R=grade(r,(1.55,1.22,1.0),.55)*(.75+.5*big)*1.05; R=R*(1-.35*dust)+np.float32([.52,.40,.30])*.35*dust; R=R*(1-.8*vein)+np.float32([1.,.90,.66])*.8*vein; wr('rock',R)
n=rd('rock_normal'); wr('rock_n',n)
f=grade(cv2.rotate(r,cv2.ROTATE_90_CLOCKWISE),(1.6,1.28,1.05),.6)*(.8+.45*noise(3,921,5)[...,None]); g=sm(.72,.9,noise(40,922,3))[...,None]; wr('floor',f*(1-.22*g)+np.float32([.85,.72,.52])*.22*g)
c=grade(rd('crystal_color'),(1.10,1.0,.80),.1); c=c/c.mean(); S=2048//8; x=(np.arange(S)+.5)/S; d=np.minimum(x,1-x)*S; edge=np.exp(-(d/5.)**2)[None,:,None]; soft=np.exp(-d/34.)[None,:,None]; C=[];E=[]
for k in range(8):
    l=.34+.70*(k/7)**1.1; q=cv2.resize(np.roll(c,k*310,1)[:,:900],(S,2048),interpolation=cv2.INTER_AREA); q=np.roll(q,k*487,0); depth=cv2.resize(noise(3,940+k,4)[:700,:S],(S,2048))[...,None]; depth=(depth*sm(0,.12,((np.arange(2048)+.5)/2048)[:,None,None])*sm(0,.12,1-((np.arange(2048)+.5)/2048)[:,None,None])+.5*(1-sm(0,.12,((np.arange(2048)+.5)/2048)[:,None,None])*sm(0,.12,1-((np.arange(2048)+.5)/2048)[:,None,None]))); tint=np.float32([1.,.94-.05*(1-k/7),.82-.14*(1-k/7)])
    a=q*l*tint*(.84+.30*depth)*(1+.30*soft); a=a*(1-.75*edge)+np.float32([1.,.95,.80])*(.55+.45*k/7)*.75*edge; C.append(a)
    st=np.clip((q.mean(2,keepdims=True)-1.05)*1.6,0,1); E.append(np.float32([.95,.66,.30])*(.07+.10*depth+.30*st*depth+.30*edge+.10*soft))
wr('crystal',np.concatenate(C,1)); wr('glow',np.concatenate(E,1))
b=rd('brick_color'); wr('brick',grade(b,(1.7,1.4,1.1),.75)*.8); wr('planks',rd('planks_color'))

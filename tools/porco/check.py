import sys;from moves import *;import pickle
SP=dict(WALK=WALKG/WALKT,RUN=RUNG/RUNT)
if __name__=='__main__':
    MV=all_moves(sys.argv[1:] or None);S_=pickle.load(open('shape.pkl','rb'));V,T=S_['q'];part=np.zeros(len(V),bool);part[np.unique(T[0])]=True;FV=V[~part];V=V[part];hand=np.isin(V['b'][:,0],[i for i,n in enumerate(NAME) if n[1:].startswith(('Hand','Thumb','Index','Middle','Ring','Pinky'))]);foot=np.isin(V['b'][:,0],[B[k] for k in('LFoot','RFoot','LToe','RToe')])
    for k,m in MV.items():
        L=len(m['q']);lo=[];lb=[];fm=[];w=[];mn=[]
        for i in range(L): G,P=fk(m['q'][i],m['hip'][i]);v,_=skin(V,G,P);y=np.where(hand|foot,9,v[:,1]);a=y.min();lb.append(NAME[V['b'][y.argmin(),0]]);fm.append(skin(FV,G,P)[0][:,1].min());lo.append((v[hand,1].min(),v[foot,1].min(),a));w.append(P[[B[n] for n in('LHand','RHand','LToe','RToe')]]+[0,0,m['goes'][i][1]])
        lo=np.array(lo);w=np.array(w);v=np.diff(w,axis=0)*30;v[:,:,2]+=SP.get(k,0);q=w[:,:,1].min(0)+[.02,.02,.015,.015];still=(w[1:,:,1]<q)&(w[:-1,:,1]<q);sp=np.where(still,np.linalg.norm(v,axis=2),0);d=np.abs((m['q'][1:]*m['q'][:-1]).sum(-1)).clip(0,1);an=np.degrees(2*np.arccos(d));an[:,49:]=0;j=np.unravel_index(an.argmax(),an.shape);tw='';cl=np.degrees(2*np.arccos(np.abs((m['q'][0]*m['q'][-1]).sum(-1)).clip(0,1))).max()
        jr=np.abs(np.diff(an,axis=0));jj=np.unravel_index(jr.argmax(),jr.shape)
        print('%-8s frames %3d lowest hand %.2f@%d foot %.2f@%d body %.2f@%d %s mask/hair %.2f@%d | slides %s m/s@%s | turns %.0f/frame %s@%d jerk %.0f %s@%d | ends differ %.1f'%(k,L,lo[:,0].min(),lo[:,0].argmin(),lo[:,1].min(),lo[:,1].argmin(),lo[:,2].min(),lo[:,2].argmin(),lb[lo[:,2].argmin()],min(fm),int(np.argmin(fm)),sp.max(0).round(1),sp.argmax(0),an[j],NAME[j[1]],j[0],jr[jj],NAME[jj[1]],jj[0],cl))

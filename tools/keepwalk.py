# Can every place of Greywatch be reached on foot, with the whole castle standing?   python3 keepwalk.py <keep.pkl>      (g++ -O3 -march=native -o /tmp/enter3 enter.cpp first)
import pickle,struct,numpy as np,sys,subprocess,os
D=pickle.load(open(sys.argv[1],'rb')); M=D['M']; B=[];K=[]
for p in D['places'][1]:
    m=M[p[0]]
    if m[0].startswith(('wood','hill','rocks','shrub','lamp','o_')): continue
    o=np.array(p[1:4])
    for b in m[5]: B.append((*(np.array(b[:3])+o),*b[3:]))
    for q in (m[7] if len(m)>7 else D['marks'][p[0]]): K.append((*(np.array(q[:3])+o),q[3],q[4]))
with open(sys.argv[1]+'.bin','wb') as f:
    f.write(struct.pack('<12s2if',b'castle',len(B),len(K),0.)); f.write(np.array(B,'<f4').tobytes())
    for x,y,z,w,n in K: f.write(struct.pack('<3fi20s',x,y,z,int(w),n.encode()[:19]))
print(subprocess.run(['/tmp/enter3'],env={**os.environ,'ONFOOT':'1','ROOMS':sys.argv[1]+'.bin'},stdout=subprocess.PIPE).stdout.decode())

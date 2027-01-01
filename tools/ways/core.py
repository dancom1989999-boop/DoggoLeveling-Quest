import ctypes as C,numpy as np; from bake import get
L=C.CDLL('/root/nav/libcore.so')
def raw(V,S,K): v=(V*20).round().astype(np.int16); return np.array([len(V),len(S)],np.int32).tobytes()+v.T.tobytes()+np.array([len(s) for s in S],np.uint8).tobytes()+K.tobytes()+np.array([x for s in S for x in s],np.uint16).tobytes()
def read(n): b=raw(*get(n)); assert L.c_read(b,len(b)),'broken'; return b
fp=lambda a:a.ctypes.data_as(C.POINTER(C.c_float)); A=lambda p:fp(np.array(p,np.float32))
def find(p,r=60.,may=7): o=np.zeros(3,np.float32); i=L.c_find(A(p),C.c_float(r),may,fp(o)); return i,o.astype(float)
def way(a,b,may=3): o=np.zeros((400,3),np.float32); w=C.c_int(); n=L.c_way(A(a),A(b),may,fp(o),400,C.byref(w)); return o[:n].astype(float),bool(w.value)

# makes everything in a pack bigger
import sys; sys.path.insert(0,'/root/x/quest/tools'); import struct,numpy as np; from erenpak import ErenPak
def grow(a,b,z):
    p=ErenPak(a); p.rest=[(r[0],r[1]*z,r[2]*z,r[3]*z,*r[4:]) for r in p.rest]
    for m in p.moves: m['hip']*=z; m['goes']*=z
    p.V['v']*=z; p.B[:,:,3]*=z; caps=b''.join(struct.pack('<i7fi',c[0],*[x*z for x in c[1:8]],c[8]) for c in p.caps); head=p.b[p.at_key:p.at_key+68]
    p.b=p.b[:p.at_key]+head+caps+struct.pack('<3f',*(p.nape*z))+p.b[p.at_moves:]; print(p.write(b))
if __name__=='__main__': grow(sys.argv[1],sys.argv[2],float(sys.argv[3]))

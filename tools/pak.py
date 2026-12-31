import struct
def read(p):
    b=open(p,'rb').read(); n=struct.unpack_from('<i',b)[0]; o=4; R={}
    for _ in range(n):
        l=s=0
        while 1:
            c=b[o]; o+=1; l|=(c&127)<<s; s+=7
            if c<128: break
        k=b[o:o+l].decode(); o+=l; z=struct.unpack_from('<i',b,o)[0]; o+=4; R[k]=b[o:o+z]; o+=z
    assert o==len(b); return R
def write(p,R): open(p,'wb').write(struct.pack('<i',len(R))+b''.join(bytes([len(k)])+k.encode()+struct.pack('<i',len(d))+d for k,d in R.items()))

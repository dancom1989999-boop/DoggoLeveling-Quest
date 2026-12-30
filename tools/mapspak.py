# Puts the files of the maps into one: doggomaps.pak, which lies beside libdoggoleveling.so on the headset. src/maps.c reads it.
#   python3 mapspak.py <folder maps> <out file> <version>
import struct,sys,os
d,out,ver=sys.argv[1:4]; names=sorted(f for f in os.listdir(d) if f.endswith(('.pak','.bin'))); at=64+32*len(names); head=b'';body=b''
for n in names:
    b=open(d+'/'+n,'rb').read(); pad=-(at+len(body))%16; body+=b'\0'*pad; head+=struct.pack('<24s2i',n.encode(),at+len(body),len(b)); body+=b
all_=at+len(body); open(out,'wb').write(struct.pack('<4si16s2i32x',b'DGMP',1,ver.encode(),len(names),all_)+head+body); print(out,ver,len(names),'files',round(all_/1e6,1),'MB')

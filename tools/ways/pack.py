# all the floors in one file, for PC and Quest: python3 pack.py
import struct,zlib; from core import raw; from bake import get
N=dict(grey='utg_grey',keep='utg_keep',camp='camp_whole',campsmall='camp_small',town='shig_new',oldtown='shig_old',forest='forest_big'); head=b'';body=b''; at=8+24*len(N)
for k,n in N.items():
    r=raw(*get(n)); z=zlib.compressobj(9,zlib.DEFLATED,-15); c=z.compress(r)+z.flush(); head+=struct.pack('<12s3i',k.encode(),at+len(body),len(c),len(r)); body+=c; body+=b'\0'*(-len(body)%4); print(k,len(r),len(c))
for f in('/root/x/DoggoMods-1.0.0/source/mods/DoggoMaps/art/ways.pak','/root/x/quest/maps/ways.pak'): open(f,'wb').write(b'DGFL'+struct.pack('<i',len(N))+head+body)
print(at+len(body))

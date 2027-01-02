# For the headset always into BOTH src/sounds.pak and src/sounds_core.pak: the mod itself carries the second one.
# Puts .wav files (22050 Hz, 16 bit, mono) into sounds.pak, replacing those of the same name.   python3 addwavs.py <sounds.pak> a.wav b.wav ..
import sys,struct,wave,os
import numpy as np
p=sys.argv[1]; b=open(p,'rb').read(); n=struct.unpack('<i',b[:4])[0]; q=4; old={}
for _ in range(n): k=b[q:q+12].rstrip(b'\0').decode(); l=struct.unpack('<i',b[q+12:q+16])[0]; old[k]=b[q+16:q+16+l]; q+=16+l
for f in sys.argv[2:]:
    with wave.open(f) as w: assert (w.getnchannels(),w.getsampwidth(),w.getframerate())==(1,2,22050),f; x=np.frombuffer(w.readframes(w.getnframes()),'<i2')/32768
    k=os.path.basename(f)[:-4]; assert len(k)<=12,k; u=np.sign(x)*np.log1p(255*np.abs(x))/np.log(256); old[k]=np.round((u+1)/2*255).astype('u1').tobytes()
open(p,'wb').write(struct.pack('<i',len(old))+b''.join(struct.pack('<12si',k.encode(),len(v))+v for k,v in old.items())); print(n,'->',len(old))

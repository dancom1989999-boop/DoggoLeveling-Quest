# smilehum: three seconds of a quiet closed-mouth hum that slides a little out of tune, made only with sines and noise. One byte for each moment, like everything in sounds.pak.
#   python3 hum.py <folder for the .wav and .raw>      python3 hum.py - <sounds.pak> [more copies]   puts it into these files (again)
import sys,struct,wave,numpy as np
R=22050; n=3*R; t=np.arange(n)/R; rng=np.random.default_rng(77)
def voice(f0,vib,ph): 
    f=f0*(1+.009*np.sin(2*np.pi*vib*t+ph)+.022*np.interp(t,[0,.5,1.2,1.9,2.5,3],[-1.4,0,.2,-.9,-.4,-2.2])); p=2*np.pi*np.cumsum(f)/R; return sum(a*np.sin(k*p+k*ph) for k,a in((1,1),(2,.42),(3,.16),(4,.07),(5,.03)))
x=voice(196,4.6,0)+.55*voice(196*1.4983*.988,4.1,1.3)+.35*voice(98,3.3,2.)
w=rng.standard_normal(n); F=np.fft.rfft(w); q=np.fft.rfftfreq(n,1/R); w=np.fft.irfft(F*np.exp(-((q-420)/260)**2),n); x=x/abs(x).max()+.10*w/abs(w).max()
x*=np.interp(t,[0,.45,1.0,2.1,3],[0,.8,1,.85,0])**1.3*(1+.10*np.sin(2*np.pi*2.3*t)); x*=.8/abs(x).max()
b=np.round((np.sign(x)*np.log1p(255*abs(x))/np.log(256)+1)*127.5).clip(0,255).astype('u1').tobytes()
if sys.argv[1]!='-':
    open(sys.argv[1]+'/smilehum.raw','wb').write(b); W=wave.open(sys.argv[1]+'/smilehum.wav','wb'); W.setnchannels(1); W.setsampwidth(2); W.setframerate(R); W.writeframes((x*32767).astype('<i2').tobytes()); W.close(); print('smilehum',len(b))
for f in sys.argv[2:]:
    d=open(f,'rb').read(); k=struct.unpack('<i',d[:4])[0]; p=4; S={}
    for _ in range(k): m=d[p:p+12]; l=struct.unpack('<i',d[p+12:p+16])[0]; S[m]=d[p+16:p+16+l]; p+=16+l
    assert p==len(d); S[b'smilehum'.ljust(12,b'\0')]=b; open(f,'wb').write(struct.pack('<i',len(S))+b''.join(m+struct.pack('<i',len(v))+v for m,v in S.items())); print(f,k,'->',len(S))

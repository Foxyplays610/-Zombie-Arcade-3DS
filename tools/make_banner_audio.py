#!/usr/bin/env python3
"""Generate original stereo HOME Menu zombie groan without downloads."""
import math,random,pathlib,struct,wave
root=pathlib.Path(__file__).resolve().parents[1]; out=root/"build"/"banner_groan.wav"; out.parent.mkdir(parents=True,exist_ok=True)
rate=22050; dur=1.25; rng=random.Random(610); frames=[]
for i in range(int(rate*dur)):
 t=i/rate;p=t/dur; fade=min(1,t/.045)*min(1,(dur-t)/.30); ph=2*math.pi*(118*t-26.5*t*t/dur)
 voice=math.sin(ph)+.30*math.sin(2.02*ph)+.13*math.sin(3*ph)
 form=(math.sin(2*math.pi*285*t)+.4*math.sin(2*math.pi*430*t))*.13
 v=max(-.9,min(.9,(voice*.4+form+rng.uniform(-1,1)*.09)*fade)); q=int(v*26000); frames.append(struct.pack("<hh",q,q))
with wave.open(str(out),"wb") as w: w.setnchannels(2);w.setsampwidth(2);w.setframerate(rate);w.writeframes(b"".join(frames))
print("Created stereo HOME Menu groan",out)

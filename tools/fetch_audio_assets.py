#!/usr/bin/env python3
"""Generate deterministic original 3DS PCM effects; no network or packages."""
import math,pathlib,random
root=pathlib.Path(__file__).resolve().parents[1]; rate=22050
specs={"zombie_groan":(1.45,11),"zombie_death":(1.35,23),"gunshot":(0.34,37),"ui_hover":(0.12,41),"ui_confirm":(0.30,43)}
def render(name,dur,seed):
 r=random.Random(seed); out=[]
 for i in range(int(rate*dur)):
  t=i/rate;p=t/dur;n=r.uniform(-1,1)
  if name=="zombie_groan":
   e=min(1,p*13)*max(0,(1-p)**.65); ph=2*math.pi*(105*t-21*t*t/dur)
   v=(.42*(math.sin(ph)+.28*math.sin(2.03*ph)+.13*math.sin(3.1*ph))+.12*(math.sin(2*math.pi*310*t)+.45*math.sin(2*math.pi*470*t))+.075*n)*e
  elif name=="zombie_death":
   e=min(1,p*28)*max(0,(1-p)**1.4); f=180-125*p
   v=(.35*(math.sin(2*math.pi*f*t)+.35*math.sin(2*math.pi*f*1.51*t))+.42*n*(.55-.2*p))*e
  elif name=="gunshot":
   e=math.exp(-p*13); v=(n*(1 if p<.12 else .22)*.55+.42*math.sin(2*math.pi*(76-38*p)*t))*e
  elif name=="ui_hover": v=(.55*math.sin(2*math.pi*(1050+260*p)*t)+.025*n)*max(0,1-p)**2
  else: v=.30*(math.sin(2*math.pi*660*t)+.65*math.sin(2*math.pi*990*t))*min(1,p*35)*max(0,1-p)**2
  out.append(int(max(-.94,min(.94,v))*32767))
 scale=min(1,30000/max(1,max(abs(x) for x in out)))
 return [int(x*scale) for x in out]
def arr(name,data):
 s=f"static const int16_t audio_{name}[] = {{\n"
 for i in range(0,len(data),16): s+=" "+", ".join(map(str,data[i:i+16]))+",\n"
 return s+"};\n#define AUDIO_"+name.upper()+"_SAMPLES ((unsigned int)(sizeof(audio_"+name+")/sizeof(audio_"+name+"[0])))"
chunks=[arr(n,render(n,*sp)) for n,sp in specs.items()]
(root/"source/audio_assets.h").write_text("/* Original deterministic procedural PCM. */\n#pragma once\n#include <stdint.h>\n\n"+"\n\n".join(chunks)+"\n")
print("Generated original procedural audio")

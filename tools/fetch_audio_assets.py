#!/usr/bin/env python3
"""Fetch pinned CC0 game sounds and convert them to 3DS-friendly PCM samples."""
import pathlib, subprocess, urllib.request, wave, struct
ROOT=pathlib.Path(__file__).resolve().parents[1]
WORK=ROOT/"build"/"audio"; HEADER=ROOT/"source"/"audio_assets.h"
WORK.mkdir(parents=True,exist_ok=True)
SOURCES={
 "zombie_groan":"https://sfxmint.com/dl/zombie-groan-07.mp3",
 "zombie_death":"https://sfxmint.com/dl/creature-death-18.mp3",
 "gunshot":"https://sfxmint.com/dl/impact-gunshot-08.mp3",
 "ui_hover":"https://pixelartvfx.com/sfx-library/hover-tick.wav",
 "ui_confirm":"https://pixelartvfx.com/sfx-library/confirm.wav",
}
DURATIONS={"zombie_groan":1.45,"zombie_death":1.35,"gunshot":0.34,"ui_hover":0.12,"ui_confirm":0.30}
def fetch(name,url):
 path=WORK/(name+(".mp3" if url.endswith(".mp3") else ".wav"))
 req=urllib.request.Request(url,headers={"User-Agent":"ZombieArcade3DS-build/1.0"})
 with urllib.request.urlopen(req,timeout=30) as response:
  if response.status!=200: raise RuntimeError(f"{name}: HTTP {response.status}")
  data=response.read()
 if len(data)<128 or data.lstrip().startswith(b"<!DOCTYPE"): raise RuntimeError(f"{name}: invalid/empty audio response")
 path.write_bytes(data); return path
def convert(name,source):
 out=WORK/(name+".pcm.wav")
 af=f"volume=1.6,alimiter=limit=0.92,atrim=duration={DURATIONS[name]}"
 subprocess.run(["ffmpeg","-hide_banner","-loglevel","error","-y","-i",str(source),"-vn","-ac","1","-ar","22050","-c:a","pcm_s16le","-af",af,str(out)],check=True)
 return out
def read_samples(path):
 with wave.open(str(path),"rb") as w:
  if (w.getnchannels(),w.getsampwidth(),w.getframerate())!=(1,2,22050): raise RuntimeError(f"Bad PCM format: {path}")
  raw=w.readframes(w.getnframes())
 return struct.unpack("<"+"h"*(len(raw)//2),raw)
def array(name,samples):
 ident="audio_"+name; macro="AUDIO_"+name.upper()+"_SAMPLES"
 lines=[f"static const int16_t {ident}[] = {{"]
 for i in range(0,len(samples),16): lines.append(" "+", ".join(map(str,samples[i:i+16]))+",")
 lines += ["};",f"#define {macro} ((unsigned int)(sizeof({ident})/sizeof({ident}[0])))"]
 return "\n".join(lines)
arrays=[]
for name,url in SOURCES.items(): arrays.append(array(name,read_samples(convert(name,fetch(name,url)))))
HEADER.write_text("/* Generated from CC0 sound assets. */\n#pragma once\n#include <stdint.h>\n\n"+"\n\n".join(arrays)+"\n",encoding="utf-8")
print("Generated",HEADER)

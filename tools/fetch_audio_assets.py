#!/usr/bin/env python3
"""Convert bundled CC0 WAV recordings to small mono 22.05 kHz PCM arrays for libctru NDSP."""
import math
import pathlib
import struct
import wave

ROOT = pathlib.Path(__file__).resolve().parents[1]
RATE = 22050
MAX_SAMPLES = 65536
SOURCES = {
    "zombie_groan": "zombie_16.wav",
    "zombie_alt": "zombie_1.wav",
    "zombie_death": "zombie_21.wav",
    "gunshot": "gunshot.wav",
    "melee": "melee.wav",
}

def read_pcm(path):
    with wave.open(str(ROOT / "assets" / "audio" / path), "rb") as w:
        channels, width, rate, frames, comp = w.getnchannels(), w.getsampwidth(), w.getframerate(), w.getnframes(), w.getcomptype()
        if comp != "NONE":
            raise ValueError(f"Unsupported WAV compression in {path}: {comp}")
        raw = w.readframes(frames)
    if width == 1:
        vals = [(b - 128) << 8 for b in raw]
    elif width == 2:
        vals = list(struct.unpack("<" + "h" * (len(raw)//2), raw))
    elif width == 3:
        vals = []
        for i in range(0, len(raw), 3):
            v = raw[i] | (raw[i+1] << 8) | (raw[i+2] << 16)
            vals.append((v - 0x1000000 if v & 0x800000 else v) >> 8)
    elif width == 4:
        vals = [v >> 16 for v in struct.unpack("<" + "i" * (len(raw)//4), raw)]
    else:
        raise ValueError(f"Unsupported sample width {width} in {path}")
    if channels > 1:
        vals = [sum(vals[i:i+channels]) // channels for i in range(0, len(vals), channels)]
    if rate != RATE:
        count = max(1, int(len(vals) * RATE / rate))
        src_len = len(vals)
        resampled = []
        for i in range(count):
            pos = i * rate / RATE
            lo = min(int(pos), src_len - 1)
            hi = min(lo + 1, src_len - 1)
            frac = pos - lo
            resampled.append(round(vals[lo] * (1.0-frac) + vals[hi] * frac))
        vals = resampled
    vals = vals[:MAX_SAMPLES]
    peak = max((abs(v) for v in vals), default=1)
    scale = min(1.0, 24500.0 / peak)
    # Short edge fades avoid clicks when a source starts or ends mid-wave.
    fade = min(96, len(vals)//4)
    out = []
    for i, v in enumerate(vals):
        edge = min(1.0, (i+1)/fade if fade else 1.0, (len(vals)-i)/fade if fade else 1.0)
        out.append(max(-28000, min(28000, int(v * scale * edge))))
    return out

def synth_ui(name):
    n = int(RATE * (0.10 if name == "ui_hover" else 0.22))
    out = []
    for i in range(n):
        t = i / RATE
        p = i / max(1, n-1)
        if name == "ui_hover":
            v = 0.18 * math.sin(2*math.pi*(780 + 300*p)*t) * (1-p)**1.8
        else:
            v = 0.16 * (math.sin(2*math.pi*620*t) + 0.45*math.sin(2*math.pi*930*t)) * (1-p)**1.5
        out.append(int(max(-1,min(1,v))*22000))
    return out

def synth_magic():
    """A muted, descending arcane pulse with a soft resonant tail."""
    n = int(RATE * .95)
    out = []
    for i in range(n):
        t = i / RATE
        phase = 2 * math.pi * (66*t + 40*(1-math.exp(-9*t))/9)
        body = .78*math.sin(phase)*math.exp(-6*t)
        resonance = .16*math.sin(2*math.pi*142*t)*math.exp(-4.8*t)
        shimmer = .06*math.sin(2*math.pi*218*t)*math.exp(-5.5*t)
        edge = min(1., t/.012, (n-1-i)/(RATE*.045))
        out.append(round(24000*edge*(body+resonance+shimmer)))
    return out

def synth_spore():
    """Short cartoony airy spore pop, generated offline."""
    n=int(RATE*.30)
    out=[];seed=8251;filtered=0.0
    for i in range(n):
        t=i/RATE
        seed=(1664525*seed+1013904223)&0xffffffff
        noise=(seed/4294967295)*2-1
        filtered=.78*filtered+.22*noise
        pop=.45*math.sin(2*math.pi*(155*t+36*(1-math.exp(-26*t))/26))*math.exp(-20*t)
        air=.85*filtered*math.exp(-12*t)
        edge=min(1.,t/.006,(n-1-i)/(RATE*.023))
        out.append(round(23000*(pop+air)*edge))
    return out

def synth_ambient(name):
    duration={"wind":1.25,"creak":.5,"step":.12}[name]
    n=int(RATE*duration);seed=8471;low=0.;out=[]
    for i in range(n):
        t=i/RATE;seed=(1664525*seed+1013904223)&0xffffffff
        noise=2*seed/4294967295-1;low=.96*low+.04*noise
        env=min(1.,t/.025,(n-1-i)/(RATE*.035))
        if name=="wind":v=low*(.65+.35*math.sin(2*math.pi*1.3*t))
        elif name=="creak":v=.24*math.sin(2*math.pi*(92*t+18*t*t))+.18*low
        else:v=(.4*low+.18*noise)*math.exp(-30*t)
        out.append(round(22000*env*v))
    return out

def emit(name, data):
    lines = [f"static const int16_t audio_{name}[] = {{"]
    for i in range(0, len(data), 16):
        lines.append(" " + ", ".join(map(str, data[i:i+16])) + ",")
    lines.append("};")
    lines.append(f"#define AUDIO_{name.upper()}_SAMPLES ((unsigned int)(sizeof(audio_{name})/sizeof(audio_{name}[0])))")
    return "\n".join(lines)

chunks = []
for name, filename in SOURCES.items():
    samples = read_pcm(filename)
    chunks.append(emit(name, samples))
for name in ("ui_hover", "ui_confirm"):
    chunks.append(emit(name, synth_ui(name)))
chunks.append(emit("magic_boom", synth_magic()))
chunks.append(emit("spore_pop", synth_spore()))
for name in ("wind","creak","step"):chunks.append(emit(name,synth_ambient(name)))
out = ROOT / "source" / "audio_assets.h"
out.write_text("/* CC0 recorded SFX converted to mono PCM16/22050 Hz. UI tones are original. */\n#pragma once\n#include <stdint.h>\n\n" + "\n\n".join(chunks) + "\n")
print("Converted CC0 recorded SFX and generated compact 3DS PCM arrays")

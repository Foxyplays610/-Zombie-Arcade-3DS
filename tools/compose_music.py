#!/usr/bin/env python3
"""Render original mono PCM16 scores and a finite startup cue for Zombie Arcade 3DS.
No external music or samples. Standard library only; deterministic build.
Use --preview-dir to also export auditionable WAV files.
"""
import argparse
import array
import math
import pathlib
import sys
import wave

RATE = 16000
TAU = 2.0 * math.pi
SCORE = {
    "menu": (92, 12, "Last Broadcast"),
    "outskirts": (78, 16, "Porch Lights"),
    "pause": (56, 8, "A Moment of Shelter"),
    "yard": (84, 12, "Last Shift"),
    "boot": (120, 4, "First Light"),
    "rush": (138, 8, "No Safe Ground"),
}

def freq(midi):
    return 440.0 * 2.0 ** ((midi - 69) / 12.0)

class Track:
    def __init__(self, bpm, bars):
        self.beat = 60.0 / bpm
        self.size = round(RATE * self.beat * bars * 4)
        self.data = array.array("f", [0.0]) * self.size

    def note(self, beat, midi, length, gain, kind):
        start = round(beat * self.beat * RATE)
        duration = length * self.beat
        f = freq(midi)
        # Gentle attack/release on every voice prevents hardware clicks.
        attack, release = {"pulse": (.009,.09), "bass": (.012,.13),
            "pluck": (.006,.34), "bell": (.012,.34), "pad": (.55,.85),
            "lead": (.025,.16), "kick": (.004,.12)}[kind]
        length_samples = max(1, round((duration + release) * RATE))
        step = TAU * f / RATE
        for n in range(length_samples):
            t = n / RATE
            p = n * step
            env = min(1.0, t / attack, max(0.0, (duration+release-t)/release))
            if kind == "pulse":
                # Band-limited, rounded pulse instead of a harsh raw square.
                v = (math.sin(p) + .30*math.sin(3*p) + .11*math.sin(5*p)) * math.exp(-t*2.8)
            elif kind == "bass":
                v = (math.sin(p) + .19*math.sin(2*p) + .075*math.sin(3*p)) * math.exp(-t*1.7)
            elif kind == "pluck":
                # Warm nylon-like picked string; bright partials decay first.
                v = math.sin(p)*math.exp(-t*2.2) + .49*math.sin(2*p+.08)*math.exp(-t*3.8) + .23*math.sin(3*p+.17)*math.exp(-t*5.9) + .095*math.sin(5*p)*math.exp(-t*9.0)
            elif kind == "bell":
                v = (math.sin(p)*math.exp(-t*2.2)+.21*math.sin(2.005*p)*math.exp(-t*3.7)+.10*math.sin(3.01*p)*math.exp(-t*5.0))
            elif kind == "pad":
                q=p+.075*math.sin(TAU*.43*t)
                v=.70*math.sin(q)+.25*math.sin(p*1.003)+.12*math.sin(2*q)
                env *= .84+.16*math.sin(TAU*.21*t+1)
            elif kind == "lead":
                q=p+.11*math.sin(TAU*4.4*t)
                v=math.sin(q)+.15*math.sin(2*q)+.11*math.sin(3*q)
            else:
                v=math.sin(TAU*(f*t + 20*(1-math.exp(-26*t))/26))*math.exp(-t*19)
            self.data[(start+n)%self.size] += gain * env * v

    def chord(self, beat, notes, length, gain, kind):
        for midi in notes:
            self.note(beat, midi, length, gain, kind)

    def finish(self, echo, delay):
        # Circular echo, including the wrap, gives a truly continuous loop.
        source = self.data
        d = round(delay * RATE)
        result = array.array("f", (v + echo*source[(i-d)%self.size] + (echo*.42)*source[(i-2*d)%self.size] for i,v in enumerate(source)))
        dc = sum(result)/self.size
        peak = max(abs(v-dc) for v in result)
        # Safe headroom, and normalization done offline, never at runtime.
        gain = 0.55 / max(peak, 1e-9)
        pcm = array.array("h", (max(-18022,min(18022,round((v-dc)*gain*32767))) for v in result))
        return pcm

def menu():
    t = Track(*SCORE["menu"][:2])
    # D minor: ominous melody with a deliberate b9 at the turnaround.
    harmony = [
        (38,[62,65,69,76]), (34,[58,62,65,69]), (43,[55,58,62,69]), (45,[57,61,64,70]),
        (38,[62,65,69,74]), (41,[60,65,69,72]), (34,[58,62,65,69]), (45,[57,61,64,70]),
        (38,[62,65,69,76]), (34,[58,62,65,72]), (43,[55,58,62,65]), (45,[57,61,64,70]),
    ]
    melodies = [
        [(0,74,.66),(1,77,.48),(1.75,76,.45),(2.5,69,1.10)],
        [(0,72,.7),(1.25,74,.45),(2,69,1.35)],
        [(0.5,67,.55),(1.5,70,.65),(2.75,74,.65)],
        [(0,73,.75),(1.25,70,.55),(2.5,69,1.1)],
        [(0,74,.65),(1,77,.45),(1.75,81,.45),(2.5,76,1.05)],
        [(0.25,72,.7),(1.25,69,.7),(2.75,77,.7)],
        [(0,77,.5),(0.75,74,.5),(1.75,72,.7),(3,69,.55)],
        [(0.5,73,.6),(1.5,76,.65),(2.75,70,.65)],
        [(0,74,.8),(1.25,77,.5),(2.5,76,.8)],
        [(0,72,.7),(1.5,74,.65),(2.75,77,.55)],
        [(0.5,79,.55),(1.5,77,.55),(2.75,74,.65)],
        [(0,73,.7),(1.25,70,.55),(2.5,69,.5),(3.25,61,.48)],
    ]
    for bar,(root,chord) in enumerate(harmony):
        b=bar*4
        for k,offset in enumerate([0,.75,1.5,2,3,3.5]):
            t.note(b+offset,root+(12 if k==4 else 0),.39 if k else .64,.125,"bass")
        for k in range(8):
            t.note(b+k*.5,chord[[0,2,1,3,0,2,1,2][k]]+12,.28,.041 if k%2 else .058,"pulse")
        t.chord(b,chord[:3],3.55,.021,"pad")
        for offset,n,d in melodies[bar]: t.note(b+offset,n,d,.118,"lead")
        for offset in (0,2.5): t.note(b+offset,31,.13,.052,"kick")
    return t.finish(.16,.23)

def outskirts():
    t=Track(*SCORE["outskirts"][:2])
    # Intimate fingerpicking and wistful major/minor color. An original tune.
    harmony=[
        (47,[59,62,66,73]),(43,[55,59,62,66]),(38,[57,62,66,69]),(45,[57,62,64,69]),
        (40,[55,59,62,64]),(43,[55,59,62,66]),(42,[57,62,66,69]),(45,[57,61,64,71]),
        (47,[59,62,66,73]),(43,[55,59,62,69]),(50,[57,62,66,69]),(45,[57,62,64,69]),
        (40,[55,59,62,66]),(43,[55,59,62,66]),(38,[57,62,66,71]),(45,[57,61,64,69]),
    ]
    tune=[
        [(1,78,.92),(2.5,76,.68)],[(0.5,74,1.0),(2,71,1.2)],[(.75,69,.8),(2,74,1.25)],[(1,76,1.4)],
        [(0.75,78,.8),(2,76,.8)],[(0.5,74,1.25),(2.5,71,.9)],[(1,69,1),(2.5,66,.8)],[(0.5,73,1.5)],
        [(0.5,78,1.2),(2.5,81,.8)],[(0.75,79,.75),(2,74,1.0)],[(.5,78,.9),(2,76,.9)],[(1,74,1.4)],
        [(0.5,71,.8),(2,74,.8)],[(0.75,78,.75),(2,76,1.1)],[(1,74,1.05),(2.75,69,.8)],[(1.25,73,.85),(2.75,69,.55)],
    ]
    order=[0,1,2,3,1,2,3]
    offsets=[.5,1,1.5,2.25,2.75,3.25,3.75]
    for bar,(root,chord) in enumerate(harmony):
        b=bar*4
        t.note(b,root,2.65,.112,"pluck")
        t.note(b+2,root+12,.8,.064,"bass")
        for k,(offset,j) in enumerate(zip(offsets,order)):
            t.note(b+offset,chord[j],.78,.087 if k%2==0 else .068,"pluck")
        t.chord(b,[chord[0],chord[2],chord[3]],3.6,.029,"pad")
        for offset,n,d in tune[bar]:
            t.note(b+offset,n,d,.087,"bell" if bar>=8 else "lead")
        if bar in (3,7,11,15):t.note(b+3.5,chord[1]+12,.43,.046,"bell")
    return t.finish(.24,.37)

def pause():
    t=Track(*SCORE["pause"][:2])
    # Slow, airy B minor / D major harmony; no rhythmic pulse or jump scares.
    harmony=[
        (47,[54,59,62,73]),(43,[55,59,62,66]),(38,[54,57,62,69]),(45,[57,62,64,69]),
        (40,[55,59,62,66]),(43,[55,59,62,69]),(38,[54,57,62,69]),(45,[57,61,64,69]),
    ]
    for bar,(root,chord) in enumerate(harmony):
        b=bar*4
        t.note(b,root,3.3,.058,"pad")
        t.chord(b,chord,3.35,.036,"pad")
        # A sparse memory of the town motif.
        if bar%2==0:
            t.note(b+1,chord[-1],1.3,.091,"pluck")
            t.note(b+2.7,chord[2]+12,.7,.048,"bell")
        else:
            t.note(b+1.7,chord[1]+12,1.2,.065,"pluck")
    return t.finish(.27,.62)

def yard():
    """Muted machinery-like pulse, industrial ambience, somber original melody."""
    t=Track(*SCORE["yard"][:2])
    harmony=[
        (40,[52,55,59,66]),(36,[48,55,59,64]),(43,[55,57,62,67]),(38,[50,54,57,64]),
        (40,[52,55,59,67]),(41,[53,57,60,64]),(36,[48,55,59,64]),(35,[47,54,57,63]),
        (40,[52,55,59,66]),(36,[48,55,59,67]),(43,[55,59,62,66]),(38,[50,54,57,64]),
    ]
    lines=[
        [(1,71,.6),(2.5,67,1.05)],[(.5,64,.8),(2,66,1.15)],[(1.5,69,.8),(3,67,.6)],[(.8,66,.8),(2.5,62,.75)],
        [(1,71,.8),(2.5,74,.85)],[(.5,72,.85),(2.25,69,.85)],[(1,67,1.15),(3,64,.55)],[(.75,66,.7),(2.25,63,1.2)],
        [(1,71,.8),(2.5,67,.95)],[(.5,64,.8),(2,67,.9)],[(1,74,.8),(2.5,71,1.1)],[(.5,69,1.0),(2.5,66,.75)],
    ]
    for bar,(root,chord) in enumerate(harmony):
        b=bar*4
        t.note(b,root,1.25,.115,"bass")
        t.note(b+2,root,.75,.070,"bass")
        t.chord(b,chord[:3],3.5,.028,"pad")
        for k,off in enumerate([.5,1.5,2.75,3.5]):
            t.note(b+off,chord[(k+1)%4]+12,.34,.048,"pluck")
        for off,n,d in lines[bar]:
            t.note(b+off,n,d,.088,"bell" if bar%3==0 else "lead")
        for off in [0,2.75]:t.note(b+off,33,.13,.045,"kick")
        if bar%2==1:t.note(b+3.25,83,.25,.032,"bell")
    return t.finish(.25,.31)

def boot():
    # Eight seconds, original understated minor-key ident, exactly one play.
    # The two credit cards have sparse bells, the title has a gentle chord.
    t = Track(*SCORE["boot"][:2])
    t.chord(.2,[45,57,60,64],3.2,.065,"pad")
    t.note(.65,69,.64,.095,"bell")
    t.note(2.2,72,.48,.076,"bell")
    t.chord(5.0,[43,55,59,62],3.6,.058,"pad")
    t.note(5.6,67,.7,.086,"bell")
    t.note(7.2,71,.72,.065,"pluck")
    t.chord(9.8,[45,57,60,64,69],4.5,.073,"pad")
    t.note(10.0,45,.6,.10,"bass")
    t.note(10.7,76,1.3,.095,"bell")
    t.note(12.2,72,.92,.075,"bell")
    t.note(13.4,69,.65,.065,"bell")
    pcm=t.finish(.21,.32)
    # Remove circular echo tail at start/end; avoid clicks and hot peaks.
    for i,v in enumerate(pcm):
        a=min(1.0,i/(RATE*.20),(len(pcm)-1-i)/(RATE*.72))
        pcm[i]=round(v*max(0,a))
    return pcm

def rush():
    t=Track(*SCORE["rush"][:2])
    for bar,root in enumerate([38,38,35,36,38,38,41,36]):
        b=bar*4
        for beat in range(4):
            t.note(b+beat,35,.15,.30,"kick")
            t.note(b+beat,root,.36,.26,"bass")
            t.note(b+beat+.5,root+12,.23,.18,"pulse")
        t.chord(b,[root+12,root+15,root+19],3.6,.09,"pad")
        for i,n in enumerate([root+24,root+19,root+22,root+19]):
            t.note(b+i*.75+.25,n,.18,.17,"pluck")
    return t.finish(.13,.24)

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("--output", type=pathlib.Path, default=pathlib.Path("source/music_assets.h"))
    ap.add_argument("--preview-dir",type=pathlib.Path)
    args=ap.parse_args()
    args.output.parent.mkdir(parents=True,exist_ok=True)
    if args.preview_dir: args.preview_dir.mkdir(parents=True,exist_ok=True)
    # Generate a header with declarations and a compact assembly .incbin source.
    # PCM samples are embedded directly in read-only data, not a massive C initializer.
    with args.output.open("w") as h:
        h.write("/* Original Zombie Arcade scores, rendered at build time. */\n#pragma once\n#include <stdint.h>\n#define MUSIC_RATE 16000\n")
        for name,fn in [("menu",menu),("outskirts",outskirts),("pause",pause),("yard",yard),("boot",boot),("rush",rush)]:
            data=fn()
            if sys.byteorder!="little": data.byteswap()
            pcm_path=args.output.parent / ("music_"+name+".pcm")
            pcm_path.write_bytes(data.tobytes())
            h.write(f'extern const int16_t music_{name}[{len(data)}];\n#define MUSIC_{name.upper()}_SAMPLES {len(data)}u\n')
            if args.preview_dir:
                with wave.open(str(args.preview_dir/(name+".wav")),"wb") as w:
                    w.setparams((1,2,RATE,0,"NONE","not compressed"));w.writeframes(data.tobytes())
            print(f"{SCORE[name][2]}: {len(data)/RATE:.2f}s, peak {max(abs(v) for v in data)/32768:.3f}")
if __name__=="__main__":
    main()


#!/usr/bin/env python3
"""Convert the licensed zombie recording to stereo PCM for the 3DS HOME Menu."""
import pathlib, subprocess
root=pathlib.Path(__file__).resolve().parents[1]
source=root/"build"/"audio"/"zombie_groan.mp3"
output=root/"build"/"banner_groan.wav"
output.parent.mkdir(parents=True,exist_ok=True)
subprocess.run(["ffmpeg","-hide_banner","-loglevel","error","-y","-i",str(source),"-vn","-t","1.25","-ac","2","-ar","22050","-c:a","pcm_s16le","-af","volume=1.4,afade=t=in:st=0:d=0.04,afade=t=out:st=0.95:d=0.28",str(output)],check=True)
print("Created stereo 22050 Hz HOME Menu zombie groan:",output)

#!/usr/bin/env python3
"""Pack the approved 400x240 world-map art in a 512x256 GPU texture."""
import argparse, pathlib, struct, subprocess

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--tex3ds",required=True)
    p.add_argument("--source",type=pathlib.Path,required=True)
    p.add_argument("--output",type=pathlib.Path,required=True)
    p.add_argument("--build-dir",type=pathlib.Path,required=True)
    a=p.parse_args()
    src=a.source.read_bytes()
    assert src[:8]==b'\x89PNG\r\n\x1a\n' and struct.unpack(">II",src[16:24])==(512,256)
    a.build_dir.mkdir(parents=True,exist_ok=True)
    packed=a.build_dir/"traveler_map.t3x"
    subprocess.run([a.tex3ds,"-f","rgb565","-z","none","-o",str(packed),str(a.source)],check=True)
    data=packed.read_bytes()
    lines=["    "+",".join(f"0x{b:02x}" for b in data[i:i+24])+"," for i in range(0,len(data),24)]
    a.output.write_text("// Generated world map texture.\n#pragma once\nstatic const unsigned char travelerMapTextureData[] __attribute__((aligned(16)))={\n"+"\n".join(lines)+"\n};\n")
if __name__=="__main__":main()

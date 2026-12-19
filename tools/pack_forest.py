#!/usr/bin/env python3
"""Four original 32px moss and woodland trail tiles, baked into a 128px atlas."""
import argparse
import pathlib
import struct
import subprocess
import zlib
from pack_art32 import chunk, grade_pixel
from pack_yard import Tile

def terrain(trail, variant):
    t=Tile((122,94,64) if trail else (52,74,43), 7200+trail*5+variant)
    t.grit(690,13)
    palette=[(90,68,46),(156,121,81),(103,85,58)] if trail else [(38,57,32),(69,94,47),(91,104,56)]
    t.scratches(29,palette)
    for _ in range(16 if trail else 41):
        x,y=t.rng.randrange(32),t.rng.randrange(32)
        t.rect(x,y,2+t.rng.randrange(3),1,t.rng.choice(palette))
        if not trail and t.rng.randrange(3)==0:
            t.rect(x+1,y-1,1,3,(91,113,59))
    if variant:
        for x,y in [(4,7),(23,17),(12,27)]:
            t.rect(x,y,3,2,(112,108,77) if trail else (88,91,50))
            t.rect(x,y+2,3,1,(67,62,43) if trail else (37,49,29))
    return t

def tiles():return [terrain(False,0),terrain(False,1),terrain(True,0),terrain(True,1)]

def build_png(dest):
    from sprite_refresh import material_finish
    width=128; rows=[bytearray(width*4) for _ in range(width)]
    for i,t in enumerate(tiles()):
        pix=material_finish(t.bytes(),32,i)
        for grade in range(4):
            x=(i%2)*32+(grade%2)*64;y=(i//2)*32+(grade//2)*64
            for row in range(32):
                rows[y+row][x*4:(x+32)*4]=b''.join(grade_pixel(pix[(row*32+c)*4:(row*32+c+1)*4],grade,"FLOOR",c,row) for c in range(32))
    raw=b''.join(b'\0'+row for row in rows)
    dest.write_bytes(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",width,width,8,6,0,0,0))+chunk(b"IDAT",zlib.compress(raw,9))+chunk(b"IEND",b""))

def main():
    p=argparse.ArgumentParser();p.add_argument("--tex3ds",required=True);p.add_argument("--output",type=pathlib.Path,required=True);p.add_argument("--build-dir",type=pathlib.Path,required=True);a=p.parse_args()
    a.build_dir.mkdir(parents=True,exist_ok=True)
    png=a.build_dir/"forest.png";packed=a.build_dir/"forest.t3x";build_png(png)
    subprocess.run([a.tex3ds,"-f","rgba8","-z","none","-o",str(packed),str(png)],check=True)
    data=packed.read_bytes();assert len(data)>=128*128*4
    lines=["    "+",".join(f"0x{b:02x}" for b in data[i:i+24])+"," for i in range(0,len(data),24)]
    a.output.write_text("// Generated forest atlas.\n#pragma once\nstatic const unsigned char forestTextureData[] __attribute__((aligned(16))) = {\n"+"\n".join(lines)+"\n};\n")

if __name__=="__main__":main()

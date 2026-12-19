#!/usr/bin/env python3
"""Four original 32px dirt/contamination tiles, baked into a 128px atlas."""
import argparse
import pathlib
import struct
import subprocess
import zlib
from pack_art32 import chunk, grade_pixel
from pack_yard import Tile

def dirt(style=0):
    t=Tile((117,86,57) if style<2 else (103,82,56), 910+style)
    t.grit(630,12)
    t.scratches(17,[(94,69,49),(149,112,76),(169,133,92),(80,64,46)])
    if style==1:
        # Seamless north/south tyre groove, with broken dusty ridges.
        for y in range(32):
            t.rect(10+(y//8)%2,y,11,1,(91,65,45))
            t.p(9+(y//8)%2,y,(150,111,71))
            t.p(22+(y//8)%2,y,(141,105,67))
        t.grit(220,8)
    if style==2:
        for x,y in [(3,5),(15,15),(23,8),(8,27),(26,26)]:
            t.rect(x,y,4,2,(132,124,104));t.rect(x,y+2,4,1,(77,69,55))
        for x,y in [(5,18),(30,6),(12,4),(21,23)]:t.rect(x,y,2,2,(72,90,51))
    return t

def puddle():
    t=dirt(0)
    for y in range(32):
        for x in range(32):
            d=((x-15.5)/15.8)**2+((y-15.5)/15.6)**2
            if d<t.rng.uniform(.82,1.13):
                t.p(x,y,t.rng.choice([(42,78,49),(59,111,54),(77,135,57),(102,164,70),(126,183,75)]))
    for x,y in [(6,7),(12,22),(23,12),(21,25)]:
        t.rect(x,y,3,1,(171,205,91));t.p(x+1,y+1,(199,222,114))
    return t

def tiles():return [dirt(0),dirt(1),dirt(2),puddle()]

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
    png=a.build_dir/"dirt_road.png";packed=a.build_dir/"dirt_road.t3x";build_png(png)
    subprocess.run([a.tex3ds,"-f","rgba8","-z","none","-o",str(packed),str(png)],check=True)
    data=packed.read_bytes();assert len(data)>=128*128*4
    lines=["    "+",".join(f"0x{b:02x}" for b in data[i:i+24])+"," for i in range(0,len(data),24)]
    a.output.write_text("// Generated dirt road atlas.\n#pragma once\nstatic const unsigned char dirtRoadTextureData[] __attribute__((aligned(16))) = {\n"+"\n".join(lines)+"\n};\n")

if __name__=="__main__":main()

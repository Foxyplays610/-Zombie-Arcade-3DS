#!/usr/bin/env python3
"""Pack editable 128x128 RGBA weapon sprites into a 512x256 atlas with mirrored cells."""
import argparse
import pathlib
import struct
import subprocess
import zlib
from pack_art32 import grade_pixel, chunk

def make_png(source, dest, rgba=None):
    from sprite_refresh import material_finish
    ihdr = source.read_bytes()[:24]
    assert ihdr[:8] == b"\x89PNG\r\n\x1a\n" and struct.unpack(">II", ihdr[16:24]) == (128,128), "weapons.png must be 128x128"
    if rgba is None:
        rgba = subprocess.check_output(["ffmpeg","-v","error","-i",str(source),"-frames:v","1","-f","rawvideo","-pix_fmt","rgba","-"])
    assert len(rgba)==128*128*4
    rows = [bytearray(512*4) for _ in range(256)]
    for i in range(16):
        sx,sy=(i%4)*32,(i//4)*32
        cell=b"".join(rgba[((sy+row)*128+sx)*4:((sy+row)*128+sx+32)*4] for row in range(32))
        if i not in (10,11,13,15):cell=material_finish(cell,32,1 if i==14 else i)
        for grade in range(4):
            x,y=sx+(grade%2)*128,sy+(grade//2)*128
            for row in range(32):
                pixelrow=cell[row*128:(row+1)*128]
                if grade!=0 and i not in (10,11,13,15):
                    pixelrow=b"".join(grade_pixel(pixelrow[col*4:col*4+4],grade,"PLAYER_WEAPON",col,row) for col in range(32))
                rows[y+row][x*4:(x+32)*4]=pixelrow
                # The right half is a true vertical mirror, per cell. Keeping
                # positive quad dimensions makes flipping hardware independent.
                mx=x+256
                rows[y+31-row][mx*4:(mx+32)*4]=pixelrow
    raw=b"".join(b"\0"+row for row in rows)
    dest.write_bytes(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",512,256,8,6,0,0,0))+
        chunk(b"IDAT",zlib.compress(raw,9))+chunk(b"IEND",b""))

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--tex3ds",required=True)
    p.add_argument("--source",type=pathlib.Path,required=True)
    p.add_argument("--output",type=pathlib.Path,required=True)
    p.add_argument("--build-dir",type=pathlib.Path,required=True)
    a=p.parse_args()
    a.build_dir.mkdir(parents=True,exist_ok=True)
    png=a.build_dir/"weapons_atlas.png"
    packed=a.build_dir/"weapons.t3x"
    make_png(a.source,png)
    subprocess.run([a.tex3ds,"-f","rgba8","-z","none","-o",str(packed),str(png)],check=True)
    data=packed.read_bytes()
    assert len(data)>=512*256*4
    lines=["    "+",".join(f"0x{b:02x}" for b in data[i:i+24])+"," for i in range(0,len(data),24)]
    a.output.write_text("// Generated from assets/weapons.png.\n#pragma once\nstatic const unsigned char weaponTextureData[] __attribute__((aligned(16))) = {\n"+"\n".join(lines)+"\n};\n")
    print("Built four lighting grades and mirrored weapon sprites.")
if __name__=="__main__":
    main()

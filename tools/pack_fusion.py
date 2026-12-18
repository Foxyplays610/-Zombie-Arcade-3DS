#!/usr/bin/env python3
"""Original 32px Conflux and Reactor Titan sprites in four lighting grades."""
import argparse, pathlib, struct, subprocess, zlib
from pack_art32 import grade_pixel, chunk
from pack_yard import Tile

def sprite(titan):
    t=Tile((0,0,0,0),35+titan)
    edge=(26,37,43); metal=(62,83,87); steel=(112,145,140); light=(169,196,170)
    jade=(88,148,81); neon=(190,235,107); amber=(238,183,89)
    # Oversized armored silhouette with distinctive luminous reactor core.
    if titan:
        t.rect(9,3,14,10,edge);t.rect(10,4,12,8,metal)
        t.rect(12,4,8,2,steel);t.rect(10,7,12,4,(42,58,61))
        for x in (11,19):t.rect(x,8,2,1,neon)
        t.rect(2,11,28,14,edge);t.rect(3,12,26,11,metal)
        for x in (3,22):
            t.rect(x,12,7,5,steel);t.rect(x+1,12,5,1,light)
            t.rect(x,17,7,6,(83,109,109))
            t.rect(x+1,19,5,3,(47,64,69));t.rect(x+2,21,2,1,amber)
        t.rect(10,12,12,12,(40,59,63));t.rect(11,13,10,9,steel)
        t.rect(12,14,8,7,(35,70,56));t.rect(13,15,6,5,jade)
        t.rect(14,16,4,3,neon);t.p(15,16,(242,249,172))
        t.rect(11,23,10,2,edge);t.rect(12,23,8,1,amber)
        for x in (8,19):
            t.rect(x,24,5,6,edge);t.rect(x+1,25,3,4,steel);t.rect(x-1,29,7,1,edge)
    else:
        t.rect(11,4,10,10,edge);t.rect(12,5,8,8,(81,115,88))
        t.rect(12,5,8,2,light)
        for x in (13,17):t.rect(x,8,2,1,neon)
        t.rect(13,11,6,1,(45,65,58))
        t.rect(6,12,20,12,edge);t.rect(8,13,16,10,metal)
        t.rect(6,14,4,9,steel);t.rect(22,13,4,10,steel)
        t.rect(10,14,12,7,(43,71,66));t.rect(11,15,10,5,jade)
        t.rect(13,16,6,3,neon);t.p(15,16,(244,248,179))
        for x in (10,19):
            t.rect(x,24,4,6,edge);t.rect(x+1,25,2,4,steel);t.rect(x-1,29,6,1,edge)
    return t

def build_png(dest):
    width,height=128,64
    rows=[bytearray(width*4) for _ in range(height)]
    for i,name in enumerate(('ARMORED_CONFLUX','TANK_TITAN')):
        pix=sprite(bool(i)).bytes()
        for grade in range(4):
            x=(grade%2)*64+i*32;y=grade//2*32
            for row in range(32):
                rows[y+row][x*4:(x+32)*4]=b''.join(grade_pixel(pix[(row*32+c)*4:(row*32+c+1)*4],grade,name,c,row) for c in range(32))
    raw=b''.join(b'\0'+r for r in rows)
    dest.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',width,height,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(raw,9))+chunk(b'IEND',b''))

def main():
    p=argparse.ArgumentParser();p.add_argument('--tex3ds',required=True);p.add_argument('--output',required=True,type=pathlib.Path);p.add_argument('--build-dir',required=True,type=pathlib.Path);a=p.parse_args()
    a.build_dir.mkdir(parents=True,exist_ok=True)
    png=a.build_dir/'fusion.png';packed=a.build_dir/'fusion.t3x';build_png(png)
    subprocess.run([a.tex3ds,'-f','rgba8','-z','none','-o',str(packed),str(png)],check=True)
    data=packed.read_bytes()
    lines=['    '+','.join(f'0x{b:02x}' for b in data[i:i+24])+',' for i in range(0,len(data),24)]
    a.output.write_text('// Generated original fusion atlas.\n#pragma once\nstatic const unsigned char fusionTextureData[] __attribute__((aligned(16)))={\n'+'\n'.join(lines)+'\n};\n')
if __name__=='__main__':main()

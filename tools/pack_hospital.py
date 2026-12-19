#!/usr/bin/env python3
"""Original 32px hospital atlas with four baked lighting grades."""
import argparse, pathlib, struct, subprocess, zlib
from pack_art32 import chunk, grade_pixel
from pack_yard import Tile

def floor(variant=0):
    t=Tile((117,132,126),40+variant)
    for y in range(0,32,16):
        for x in range(0,32,16):
            c=(164,179,170) if (x//16+y//16+variant)%2==0 else (139,156,148)
            t.rect(x+1,y+1,15,15,c);t.rect(x+1,y+1,15,1,(183,194,181))
    t.grit(100,5)
    return t

def wall(window=False):
    t=Tile((60,76,78),51)
    t.rect(0,1,32,7,(198,209,194));t.rect(0,8,32,4,(95,135,135))
    t.rect(1,12,30,13,(103,121,118));t.rect(0,25,32,4,(64,83,85))
    t.rect(0,29,32,3,(35,48,54));t.grit(65,7)
    if window:
        t.rect(4,5,24,20,(44,62,67));t.rect(6,7,20,16,(118,174,180))
        t.rect(7,8,18,5,(176,211,205));t.rect(15,6,2,18,(58,92,98));t.rect(5,14,22,2,(58,92,98))
    return t

def bed(head):
    t=floor()
    t.rect(5,2,23,31,(51,73,75))
    t.rect(4,0,24,30,(78,104,109))
    t.rect(7,0,18,29,(195,211,202))
    if head:
        t.rect(7,4,18,7,(231,236,218));t.rect(9,5,14,4,(245,242,225))
        t.rect(7,14,18,17,(99,158,155));t.rect(9,15,14,13,(121,185,172))
    else:
        t.rect(7,0,18,24,(99,158,155));t.rect(9,0,14,22,(121,185,172));t.rect(7,24,18,4,(207,222,205))
        t.rect(3,27,26,3,(50,73,79));t.rect(5,30,3,2,(39,52,58));t.rect(24,30,3,2,(39,52,58))
    t.rect(4,4 if head else 0,2,24,(160,180,176));t.rect(26,4 if head else 0,2,24,(160,180,176))
    return t

def desk():
    t=floor(1);t.rect(2,4,28,26,(48,66,68));t.rect(2,3,28,17,(136,156,146));t.rect(3,3,26,2,(200,214,195))
    t.rect(4,22,24,5,(87,112,109));t.rect(6,9,9,7,(54,74,78));t.rect(7,10,7,4,(102,166,161))
    t.rect(19,7,8,8,(222,218,188));t.rect(20,9,6,1,(107,126,115));return t

def cabinet():
    t=floor();t.rect(4,2,24,28,(46,59,65));t.rect(5,2,22,24,(159,179,173));t.rect(7,4,18,11,(90,128,130))
    for x in (8,13,19):t.rect(x,7,3,5,(216,222,192))
    t.rect(14,17,4,8,(97,146,136));t.rect(12,19,8,4,(97,146,136));return t

def stairs(up):
    t=floor();t.rect(4,2,24,28,(54,78,83));t.rect(6,3,20,26,(117,144,143))
    for y in range(5,29,4):t.rect(6,y,20,2,(186,203,192));t.rect(6,y+2,20,1,(58,87,91))
    t.rect(4,2,2,28,(44,64,68));t.rect(26,2,2,28,(44,64,68))
    c=(248,210,112);t.rect(15,9,3,14,c)
    for i in range(6):t.rect(10+i, (14-i if up else 17+i),12-2*i,1,c)
    return t

def threshold():
    t=floor();t.rect(0,14,32,4,(90,129,128));t.rect(0,15,32,1,(207,220,195));return t

def paper():
    t=Tile((0,0,0,0),66);t.rect(8,6,18,23,(43,50,48,145));t.rect(6,5,18,22,(231,218,166));t.rect(7,6,16,2,(249,236,190))
    for y in (11,15,19,23):t.rect(9,y,11 if y!=23 else 6,1,(110,110,91))
    t.rect(19,5,5,5,(188,184,145));return t

def cross():
    t=wall();t.rect(5,4,22,19,(211,228,210));t.rect(13,6,6,15,(178,65,65));t.rect(8,11,16,5,(178,65,65));return t

def tiles():
    return [floor(),floor(1),wall(),wall(True),bed(True),bed(False),desk(),cabinet(),stairs(True),stairs(False),threshold(),cross(),paper(),floor(),floor(1),wall()]

def build_png(dest):
    from sprite_refresh import material_finish
    cells=tiles();rows=[bytearray(256*4) for _ in range(256)]
    for grade in range(4):
        for i,t in enumerate(cells):
            ox=(grade%2)*128+(i%4)*32;oy=(grade//2)*128+(i//4)*32
            raw=material_finish(t.bytes(),32,i)
            for y in range(32):
                stripe=raw[y*128:(y+1)*128]
                if grade:stripe=b''.join(grade_pixel(stripe[x*4:x*4+4],grade,"HOSPITAL",x,y) for x in range(32))
                rows[oy+y][ox*4:(ox+32)*4]=stripe
    dest.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',256,256,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(b''.join(b'\0'+r for r in rows),9))+chunk(b'IEND',b''))
    print('Generated 16 original hospital tiles in four light grades.')

def main():
    p=argparse.ArgumentParser();p.add_argument('--tex3ds',required=True);p.add_argument('--output',type=pathlib.Path,required=True);p.add_argument('--build-dir',type=pathlib.Path,required=True);a=p.parse_args()
    a.build_dir.mkdir(parents=True,exist_ok=True)
    png=a.build_dir/'hospital.png';packed=a.build_dir/'hospital.t3x';build_png(png)
    subprocess.run([a.tex3ds,'-f','rgba8','-z','none','-o',str(packed),str(png)],check=True)
    data=packed.read_bytes();assert len(data)>=256*256*4
    lines=['    '+','.join(f'0x{b:02x}' for b in data[i:i+24])+',' for i in range(0,len(data),24)]
    a.output.write_text('#pragma once\nstatic const unsigned char hospitalTextureData[] __attribute__((aligned(16)))={\n'+'\n'.join(lines)+'\n};\n')
if __name__=='__main__':main()

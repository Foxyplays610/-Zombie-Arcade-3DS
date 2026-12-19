#!/usr/bin/env python3
"""Original Hollow Cathedral 32px masonry and five original robed ranks."""
import argparse, pathlib, struct, subprocess, zlib
from pack_art32 import grade_pixel, chunk
from pack_yard import Tile, concrete, asphalt, fence, barrels, grate

def stone(seed=12):
    t=Tile((106,101,115),seed);t.grit(380,10)
    for y in (0,16):
        t.rect(0,y,32,1,(61,56,68))
        t.rect(0,y+1,32,1,(136,128,139))
        x=8 if y else 24
        t.rect(x,y,1,16,(64,58,70))
    return t

def carpet():
    t=Tile((71,36,94),35);t.grit(270,7)
    for y in (1,29):
        t.rect(0,y,32,2,(117,81,130))
    for x in (8,24):
        t.line(x-4,16,x,11,(169,120,133));t.line(x,11,x+4,16,(169,120,133))
        t.line(x+4,16,x,21,(169,120,133));t.line(x,21,x-4,16,(169,120,133))
        t.rect(x-1,15,3,3,(194,151,123))
    return t

def paving():
    t=stone(21);t.grit(450,13);t.scratches(9,[(52,52,58),(91,97,88),(139,126,121)]);return t

def wall(glass=False):
    t=Tile((83,73,93),44+glass);t.grit(300,7)
    for y in (0,8,16,24):
        t.rect(0,y,32,1,(39,34,53));t.rect(0,y+1,32,1,(126,111,135))
        t.rect((y//8%2)*8+8,y,1,8,(47,39,56))
    t.rect(0,0,32,3,(153,136,155));t.rect(0,28,32,4,(40,33,52))
    if glass:
        for y in range(4,27):
            w=min(10,y-2)
            t.rect(16-w,y,w*2,1,(38,27,53))
            if w>3:
                for x in range(17-w,15+w):
                    if x not in (15,16) and y%7!=0:t.p(x,y,[(113,62,154),(173,86,128),(91,81,174),(214,170,99)][(x//5+y//6)%4])
    return t

def pew():
    t=stone()
    t.rect(1,4,30,24,(41,28,41));t.rect(2,5,28,8,(101,60,47));t.rect(2,5,28,2,(178,120,70))
    t.rect(3,14,26,10,(116,70,52));t.rect(4,15,24,2,(157,103,63))
    for x in (2,27):t.rect(x,9,3,17,(68,40,39))
    return t

def box():
    t=stone();t.rect(3,4,26,25,(40,31,37));t.rect(5,5,22,20,(108,77,51));t.rect(6,6,20,2,(169,126,70))
    t.rect(8,8,2,15,(67,47,40));t.rect(22,8,2,15,(67,47,40));t.rect(13,14,6,4,(196,159,80));return t

def door():
    t=stone();t.rect(0,12,32,8,(121,105,119));t.rect(0,12,32,1,(177,154,151));return t

def altar():
    t=stone();t.rect(0,1,32,30,(45,31,59));t.rect(1,2,30,25,(90,64,112));t.rect(1,2,30,2,(185,147,138))
    t.rect(2,25,28,3,(168,126,71));t.rect(0,30,32,2,(31,25,40));return t

def candle():
    t=stone();t.rect(6,7,20,22,(47,35,50));t.rect(8,6,16,19,(120,86,62));t.rect(9,7,14,2,(185,148,98))
    for x in (11,19):
        t.rect(x,10,3,9,(224,196,145));t.rect(x+1,7,1,3,(255,184,75));t.p(x+1,6,(255,230,159))
    return t

def lectern():
    t=pew();t.rect(5,4,22,25,(53,35,42));t.rect(6,5,20,18,(126,91,62));t.rect(8,7,16,13,(221,199,154))
    t.rect(15,7,1,13,(104,87,76))
    for k in (10,13,16):t.rect(10,k,4,1,(132,111,90));t.rect(18,k,4,1,(132,111,90))
    return t

def rank(i):
    t=Tile((0,0,0,0),25+i)
    dark=(36,22,51);purple=[(91,50,120),(100,61,143),(104,48,117),(63,36,94),(123,65,154)][i]
    trim=[(126,84,151),(184,194,202),(193,63,83),(217,166,70),(250,202,103)][i]
    t.rect(11,2,10,2,dark);t.rect(8,4,16,3,dark);t.rect(7,7,18,8,dark)
    t.rect(11,3,10,2,purple);t.rect(9,5,14,5,purple);t.rect(8,8,16,5,purple)
    t.rect(11,8,10,7,(28,19,39));t.rect(12,11,3,1,(252,81,76));t.rect(17,11,3,1,(252,81,76))
    t.rect(7,13,18,5,dark);t.rect(5,17,22,8,dark);t.rect(4,25,24,4,dark)
    t.rect(9,13,14,8,purple);t.rect(7,18,18,7,purple);t.rect(6,25,20,3,purple)
    t.rect(9,16,2,10,(135,84,153));t.rect(21,16,2,10,(60,36,89))
    t.rect(13,14,6,13,trim);t.rect(15,15,2,11,purple)
    t.rect(7,26,18,2,trim)
    if i==1:t.rect(8,5,2,7,trim);t.rect(22,5,2,7,trim)
    if i==2:t.line(11,17,22,25,trim);t.line(11,18,22,26,trim)
    if i>=3:
        t.rect(5,14,6,5,trim);t.rect(21,14,6,5,trim);t.rect(6,14,4,1,(244,210,137));t.rect(22,14,4,1,(244,210,137))
    if i==4:
        t.rect(10,5,12,2,trim)
        for x in (10,15,21):t.rect(x,2,2,5,trim)
        t.rect(14,17,4,4,trim);t.p(15,18,(225,96,134))
    return t

def build_png(dest):
    from sprite_refresh import robe,material_finish
    tiles=[stone(),carpet(),paving(),wall(),wall(True),pew(),box(),door(),altar(),candle(),lectern()]+[rank(i) for i in range(5)]
    names=['FLOOR','FLOOR','FLOOR','WALL','WINDOW','FURNITURE','CRATE','DOOR','MACHINE','LAMP','CONSOLE']+['ZOMBIE']*5
    width=256;rows=[bytearray(width*4) for _ in range(width)]
    for i,t in enumerate(tiles):
        pix=robe(i-11) if i>=11 else material_finish(t.bytes(),32,i);assert len(pix)==4096
        for grade in range(4):
            x=(i%4)*32+(grade%2)*128;y=(i//4)*32+(grade//2)*128
            for row in range(32):
                rows[y+row][x*4:(x+32)*4]=b''.join(grade_pixel(pix[(row*32+c)*4:(row*32+c+1)*4],grade,names[i],c,row) for c in range(32))
    raw=b''.join(b'\0'+r for r in rows)
    dest.write_bytes(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",width,width,8,6,0,0,0))+chunk(b"IDAT",zlib.compress(raw,9))+chunk(b"IEND",b""))

def main():
    p=argparse.ArgumentParser();p.add_argument("--tex3ds",required=True);p.add_argument("--output",type=pathlib.Path,required=True);p.add_argument("--build-dir",type=pathlib.Path,required=True);args=p.parse_args()
    args.build_dir.mkdir(parents=True,exist_ok=True)
    png=args.build_dir/"cathedral.png";packed=args.build_dir/"cathedral.t3x";build_png(png)
    subprocess.run([args.tex3ds,"-f","rgba8","-z","none","-o",str(packed),str(png)],check=True)
    data=packed.read_bytes();assert len(data)>=256*256*4
    lines=["    "+",".join(f"0x{b:02x}" for b in data[i:i+24])+"," for i in range(0,len(data),24)]
    args.output.write_text("// Generated original Hollow Cathedral atlas.\n#pragma once\nstatic const unsigned char cathedralTextureData[] __attribute__((aligned(16))) = {\n"+"\n".join(lines)+"\n};\n")
if __name__=="__main__":main()

#!/usr/bin/env python3
"""Original Ground Zero 32px reactor-campus tiles and two mutant sprites."""
import argparse, pathlib, struct, subprocess, zlib
from pack_art32 import grade_pixel, chunk
from pack_yard import Tile, concrete, asphalt, fence, barrels, grate

def ground(seed, color):
    t=Tile(color,seed);t.grit(600,9)
    t.scratches(14,[(57,59,55),(117,115,100),(95,82,67)])
    t.line(3,3,9,12,(48,52,52));t.line(9,12,17,14,(52,55,54))
    t.line(17,14,21,23,(54,56,53));t.line(9,12,6,19,(58,60,56))
    return t

def lab():
    t=Tile((132,151,146),32);t.grit(420,8)
    for k in (0,16):
        t.rect(k,0,1,32,(58,80,81));t.rect(0,k,32,1,(58,80,81))
        t.rect(k+1,1,1,30,(170,185,171));t.rect(1,k+1,30,1,(170,185,171))
    t.scratches(7,[(102,121,117),(77,99,91)])
    for x,y in [(5,20),(7,21),(12,25),(24,7)]:t.rect(x,y,2,1,(117,75,70))
    return t

def wall(window=False):
    t=Tile((93,108,106),40+window);t.grit(300,7)
    t.rect(0,0,32,4,(40,52,58));t.rect(0,4,32,2,(164,175,161));t.rect(0,6,32,2,(90,104,105))
    t.rect(0,25,32,4,(51,65,67));t.rect(0,29,32,3,(31,43,50))
    for x in (1,16,30):
        t.rect(x,9,1,15,(55,72,75));t.rect(x+1,10,1,14,(141,153,143))
    t.rect(0,19,32,2,(117,126,111));t.rect(0,21,32,1,(51,62,66))
    t.scratches(11,[(69,80,76),(128,90,61),(140,153,143)])
    if window:
        t.rect(3,9,26,15,(24,41,48));t.rect(5,11,22,11,(24,63,69))
        t.rect(5,11,22,2,(104,163,153));t.rect(14,10,2,13,(62,85,86));t.rect(6,16,20,1,(128,153,146))
        t.line(8,12,5,19,(171,197,177));t.line(21,13,17,20,(100,149,148))
    return t

def stripe(door=False):
    t=concrete(47+door,True)
    for y in list(range(1,6))+list(range(26,31)):
        for x in range(32):
            t.p(x,y,(184,150,64) if (x+y)%9<5 else (48,52,47))
    if door:
        t.rect(0,9,32,2,(63,84,88));t.rect(0,21,32,2,(63,84,88));t.rect(0,10,32,1,(143,181,166))
        t.rect(1,8,2,16,(83,100,96));t.rect(29,8,2,16,(83,100,96))
    t.grit(100,7);return t

def contamination():
    t=lab()
    for y in range(3,29):
        for x in range(2,30):
            d=((x-16)/14)**2+((y-16)/12)**2
            if d<t.rng.uniform(.7,1.05):
                t.p(x,y,t.rng.choice([(40,77,52),(68,111,53),(88,139,62),(109,156,67),(70,113,53)]))
    for x,y in [(6,8),(10,22),(25,12),(22,25)]:
        t.rect(x,y,2,2,(156,191,79));t.p(x+1,y,(198,211,107))
    for y in (1,30):
        for x in range(32):t.p(x,y,(198,161,66) if x%8<4 else (47,53,47))
    return t

def vessel():
    t=concrete(51,True)
    t.rect(0,0,32,32,(37,52,58));t.grit(250,6)
    t.rect(0,2,32,2,(115,132,128));t.rect(0,27,32,2,(75,89,86))
    for x in (3,13,23):
        t.rect(x,5,6,21,(53,69,74));t.rect(x+1,6,2,18,(110,129,123))
        t.rect(x+2,11,2,11,(86,104,101));t.p(x+1,24,(208,153,65))
    return t

def console():
    t=concrete(53,True)
    t.rect(2,3,28,27,(30,44,49));t.rect(4,3,24,21,(100,119,112));t.rect(5,4,22,2,(154,175,160))
    t.rect(6,7,20,12,(21,45,48));t.rect(7,8,18,10,(36,75,64))
    for y in (9,12,15):t.rect(8,y,10+(y%3)*2,1,(138,215,127))
    t.rect(19,13,4,3,(255,179,80));t.rect(7,20,18,3,(63,77,71))
    for x in range(8,24,3):t.p(x,21,(200,206,157))
    t.rect(6,26,20,2,(63,81,81));return t

def apparatus():
    t=lab();t.rect(1,2,30,28,(38,52,56));t.rect(3,4,26,24,(99,119,115))
    t.rect(4,4,24,3,(164,179,168));t.rect(5,8,22,14,(44,66,68))
    for x in (6,15,24):
        t.rect(x,9,2,10,(116,154,145));t.rect(x,21,2,2,(224,165,72))
    t.rect(5,25,22,2,(66,88,91));t.scratches(5,[(131,103,68),(73,85,79)]);return t

def mutant(husk=False):
    # Hand-drawn original silhouettes, green parasite tissue and grey plating.
    # Eye coordinates match the runtime eye-glow positions.
    t=Tile((0,0,0,0),63+husk)
    edge=(30,32,35); flesh=(89,111,71) if not husk else (101,113,92)
    patch=(147,161,99) if not husk else (142,155,142)
    blood=(121,45,49);bright=(190,74,60)
    x0=9 if husk else 11;headw=14 if husk else 10
    t.rect(x0+2,3,headw-4,2,edge);t.rect(x0,5,headw,8,edge);t.rect(x0+1,5,headw-2,7,flesh)
    t.rect(x0+2,5,headw-4,2,patch)
    for x in ((11,19) if husk else (13,17)):t.rect(x,8,2,1,(245,119,83))
    t.rect(14,10,4,2,blood);t.rect(x0+1,11,3,2,bright)
    t.rect(7 if not husk else 4,12,18 if not husk else 24,13,edge)
    t.rect(9 if not husk else 6,13,14 if not husk else 20,11,(65,83,75) if not husk else (97,110,111))
    for x in (10,14,18):
        t.rect(x,14,3,7,(148,68,52));t.rect(x+1,15,1,5,(223,101,68))
    if husk:
        for x in (6,19):t.rect(x,13,7,4,(130,151,146));t.rect(x+1,14,5,1,(189,191,160))
        t.rect(10,21,12,3,(53,64,65));t.rect(12,22,7,1,(166,151,102))
    else:
        t.line(7,13,4,20,blood);t.line(24,12,28,21,blood)
        t.rect(4,19,3,5,bright);t.rect(26,19,3,4,bright)
    for x in (10,19):
        t.rect(x,24,4,6,edge);t.rect(x,25,3,4,flesh);t.rect(x-1,29,5,1,edge)
    return t

def build_png(dest):
    from sprite_refresh import humanoid,material_finish
    tiles=[ground(30,(81,87,81)),concrete(31,True),lab(),asphalt(),wall(),wall(True),
           stripe(),contamination(),vessel(),console(),apparatus(),barrels(),fence(),stripe(True),mutant(),mutant(True)]
    names=['GROUND','CONCRETE','FLOOR','ASPHALT','WALL','WINDOW','HAZARD','FLOOR','MACHINE','CONSOLE','MACHINE','BARRELS','FENCE','DOOR','RUNNER_LEECH','TANK_HUSK']
    width=256;rows=[bytearray(width*4) for _ in range(width)]
    for i,t in enumerate(tiles):
        pix=humanoid("leech" if i==14 else "husk") if i>=14 else material_finish(t.bytes(),32,i);assert len(pix)==4096
        for grade in range(4):
            x=(i%4)*32+(grade%2)*128;y=(i//4)*32+(grade//2)*128
            for row in range(32):
                rows[y+row][x*4:(x+32)*4]=b''.join(grade_pixel(pix[(row*32+c)*4:(row*32+c+1)*4],grade,names[i],c,row) for c in range(32))
    raw=b''.join(b'\0'+r for r in rows)
    dest.write_bytes(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",width,width,8,6,0,0,0))+chunk(b"IDAT",zlib.compress(raw,9))+chunk(b"IEND",b""))

def main():
    p=argparse.ArgumentParser();p.add_argument("--tex3ds",required=True);p.add_argument("--output",type=pathlib.Path,required=True);p.add_argument("--build-dir",type=pathlib.Path,required=True);args=p.parse_args()
    args.build_dir.mkdir(parents=True,exist_ok=True)
    png=args.build_dir/"ground_zero.png";packed=args.build_dir/"ground_zero.t3x";build_png(png)
    subprocess.run([args.tex3ds,"-f","rgba8","-z","none","-o",str(packed),str(png)],check=True)
    data=packed.read_bytes();assert len(data)>=256*256*4
    lines=["    "+",".join(f"0x{b:02x}" for b in data[i:i+24])+"," for i in range(0,len(data),24)]
    args.output.write_text("// Generated original Ground Zero atlas.\n#pragma once\nstatic const unsigned char groundZeroTextureData[] __attribute__((aligned(16))) = {\n"+"\n".join(lines)+"\n};\n")
if __name__=="__main__":main()

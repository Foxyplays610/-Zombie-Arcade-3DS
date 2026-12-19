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

# Each parent contributes its own color and recognizable silhouettes/accessories.
# The canonical pair ID is encoded as a small industrial chest-panel pattern.
PALETTES=[
 ((79,122,103),(150,197,143)), # walker
 ((77,129,148),(151,225,225)), # runner
 ((103,118,107),(199,188,116)), # tank
 ((95,109,149),(177,169,232)), # spitter
 ((100,102,126),(168,164,193)), # crawler
 ((124,92,132),(224,165,222)), # screamer
 ((88,109,132),(176,193,206)), # armored
 ((63,140,103),(140,243,155)), # leech
 ((129,119,88),(238,208,118)), # husk
]
def hybrid(a,b,i):
    if a==b==0:return sprite(False)
    if a==b==2:return sprite(True)
    t=Tile((0,0,0,0),100+i)
    edge=(25,34,41);plate=(45,58,65);steel=(123,148,150)
    c1,h1=PALETTES[a];c2,h2=PALETTES[b]
    tank=2 in (a,b);armor=6 in (a,b);husk=8 in (a,b);crawler=4 in (a,b);runner=1 in (a,b)
    broad=tank or husk or armor
    left=3 if broad else 6;right=29 if broad else 26
    # Keep eye pixels fixed for the emissive nighttime overlay.
    t.rect(10,3,12,11,edge);t.rect(11,4,10,8,c1);t.rect(16,4,5,8,c2)
    t.rect(12,5,4,1,h1);t.rect(16,5,4,1,h2)
    t.rect(12,7,8,4,plate)
    for x in (13,17):t.rect(x,8,2,1,(193,232,117))
    if 5 in (a,b):
        t.rect(13,1,6,2,h2);t.rect(14,0,4,1,h1)
    # Parent colors are deliberately split across the torso and arms.
    top=13 if crawler else 12
    t.rect(left,top,right-left,12,edge)
    t.rect(left+1,top+1,15-left,10,c1);t.rect(16,top+1,right-17,10,c2)
    if broad:
        t.rect(left+1,top,7,5,steel);t.rect(right-8,top,7,5,steel)
        t.rect(left+2,top+1,5,1,h1);t.rect(right-7,top+1,5,1,h2)
    else:
        t.rect(left+1,top+1,3,9,h1);t.rect(right-4,top+1,3,9,h2)
    t.rect(11,top+1,10,9,plate);t.rect(12,top+2,8,7,(40,71,65))
    t.rect(13,top+3,3,4,h1);t.rect(16,top+3,3,4,h2)
    if 3 in (a,b):
        for x in (left+1,right-5):
            t.rect(x,top+5,4,4,(44,62,76));t.rect(x+1,top+6,2,2,(148,198,235))
    if 7 in (a,b):
        t.rect(13,top+2,6,1,(170,235,122));t.rect(13,top+7,6,1,(170,235,122))
    if armor:
        t.rect(11,top+8,10,2,steel)
    for bit in range(6):
        if (i>>bit)&1:t.p(12+bit,top+8,(241,223,131))
    # Low, nimble or wide stances distinguish movement families.
    if crawler:
        for x in (7,20):
            t.rect(x,25,6,3,edge);t.rect(x+1,25,4,2,c1 if x==7 else c2)
    else:
        for x in (9,19):
            w=3 if runner and not broad else 5
            t.rect(x,24,w,6,edge);t.rect(x+1,25,max(1,w-2),4,c1 if x==9 else c2)
            t.rect(x-1,29,w+2,1,edge)
    return t

def build_png(dest):
    from sprite_refresh import material_finish
    width=height=512
    rows=[bytearray(width*4) for _ in range(height)]
    i=0
    for a in range(9):
        for b in range(a,9):
            tile=hybrid(a,b,i)
            # Distinct segmented arm plates, glimmering seams and recipe-colored trim.
            c1,h1=PALETTES[a];c2,h2=PALETTES[b]
            for x,c,h in ((11,c1,h1),(20,c2,h2)):
                tile.rect(x,12,1,2,h);tile.p(x,15,h)
                tile.p(x,21,c);tile.p(x,23,h)
            if a==b==2:
                for x in (4,25):tile.line(x,14,x+2,16,(191,205,193));tile.p(x,19,(234,194,106))
            else:
                for x,y,c in ((12,6,h1),(19,6,h2),(10,17,h1),(21,17,h2),(10,25,h1),(20,25,h2)):tile.p(x,y,c)
            pix=material_finish(tile.bytes(),32,i,True)
            for grade in range(4):
                x=(grade%2)*256+(i%8)*32;y=(grade//2)*256+(i//8)*32
                for row in range(32):
                    rows[y+row][x*4:(x+32)*4]=b''.join(grade_pixel(pix[(row*32+c)*4:(row*32+c+1)*4],grade,'ARMORED_FUSION',c,row) for c in range(32))
            i+=1
    assert i==45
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

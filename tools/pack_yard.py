#!/usr/bin/env python3
"""Original 32px industrial tiles; build a separate 256px 4-lighting atlas."""
import argparse, pathlib, random, struct, subprocess, zlib
from pack_art32 import grade_pixel, chunk

N=32
class Tile:
    def __init__(self, color, seed):
        self.rng=random.Random(seed)
        self.a=[list(color)+( [255] if len(color)==3 else []) for _ in range(N*N)]
    def p(self,x,y,c):
        if 0<=x<N and 0<=y<N:self.a[y*N+x]=list(c)+([255] if len(c)==3 else [])
    def rect(self,x,y,w,h,c):
        for Y in range(y,y+h):
            for X in range(x,x+w):self.p(X,Y,c)
    def line(self,x,y,X,Y,c):
        n=max(abs(X-x),abs(Y-y),1)
        for i in range(n+1):self.p(round(x+(X-x)*i/n),round(y+(Y-y)*i/n),c)
    def grit(self,n,delta):
        for _ in range(n):
            x=self.rng.randrange(32);y=self.rng.randrange(32)
            c=self.a[y*32+x];d=self.rng.choice([-delta,delta])
            self.p(x,y,[max(0,min(255,v+d)) for v in c[:3]])
    def scratches(self,n,colors):
        for _ in range(n):
            x=self.rng.randrange(30);y=self.rng.randrange(30)
            self.line(x,y,x+self.rng.randrange(1,5),y+1,self.rng.choice(colors))
    def bytes(self):return bytes(v for c in self.a for v in c)

def concrete(seed=1,inside=False):
    t=Tile((102,111,111) if inside else (78,85,82),seed)
    t.grit(420,8)
    if inside:
        t.rect(0,0,32,1,(46,56,58));t.rect(0,1,1,31,(46,56,58));t.rect(2,2,28,1,(126,135,130))
        t.scratches(6,[(81,89,87),(124,126,114)])
    else:
        t.scratches(7,[(64,73,70),(98,105,95)])
        t.line(3,25,9,23,(47,58,54));t.line(9,23,12,16,(47,58,54));t.line(9,23,18,28,(52,60,55))
        for x,y in [(25,6),(26,7),(28,9)]:t.p(x,y,(67,92,65))
    return t

def asphalt():
    t=Tile((52,61,66),3);t.grit(500,7)
    t.rect(0,0,32,1,(39,48,54));t.scratches(12,[(42,52,55),(78,85,78)])
    for y in range(20,27):t.line(5+y%3,y,24-y%4,y,(53,72,78))
    t.line(10,22,17,22,(83,100,104));return t

def rails(vertical=False):
    t=Tile((92,91,80),4);t.grit(530,12)
    for x in (0,11,22):
        t.rect(x,2,6,28,(48,43,40));t.rect(x,4,5,24,(112,82,53))
        t.rect(x+1,6,1,20,(156,113,72))
    for y in (7,23):
        t.rect(0,y-1,32,5,(53,49,44));t.rect(0,y,32,3,(124,126,116));t.rect(0,y,32,1,(211,197,158));t.rect(0,y+3,32,1,(84,51,35))
        for x in (2,13,24):t.p(x,y+4,(185,106,65))
    if vertical:t.a=[t.a[(31-x)*32+y][:] for y in range(32) for x in range(32)]
    return t

def wall(window=False):
    t=Tile((73,83,85),5 if not window else 6);t.grit(260,7)
    t.rect(0,0,32,4,(35,47,53));t.rect(0,4,32,3,(145,151,139));t.rect(0,7,32,2,(91,103,100))
    for x in range(1,32,6):
        t.rect(x,10,2,20,(47,60,65));t.rect(x+2,10,1,19,(114,122,118))
    t.rect(0,29,32,3,(39,47,50))
    t.scratches(10,[(99,65,43),(139,84,53),(103,105,94)])
    if window:
        t.rect(3,9,26,18,(26,34,39));t.rect(5,11,22,14,(158,137,85));t.rect(6,12,20,11,(236,190,103))
        t.rect(14,10,2,16,(47,54,52));t.rect(5,17,22,2,(46,50,49))
        t.line(6,13,11,12,(255,224,146));t.line(18,22,24,20,(105,82,59))
        t.rect(3,26,26,2,(145,141,121))
    return t

def hazard():
    t=concrete(7,True);t.rect(0,3,32,5,(39,43,43));t.rect(0,24,32,5,(39,43,43))
    for y in list(range(3,8))+list(range(24,29)):
        for x in range(32):
            if (x+y)%10<5:t.p(x,y,(205,167,75))
    t.grit(120,9);return t

def container(c,seed):
    t=Tile(c,seed);t.grit(220,6)
    # corrugated steel, broad color field, scraped and rusting top rim
    shadow=tuple(max(0,v-35) for v in c);light=tuple(min(255,v+24) for v in c)
    t.rect(0,0,32,2,shadow);t.rect(0,2,32,2,light)
    for x in range(1,32,5):
        t.rect(x,4,2,25,shadow);t.rect(x+2,4,1,24,light)
    t.rect(0,29,32,3,(52,48,46));t.rect(0,28,32,1,light)
    t.scratches(9,[(158,88,52),(114,66,45),(187,131,79)])
    for x in (2,29):
        t.p(x,3,(194,188,161));t.p(x,29,(194,188,161))
    return t

def machine():
    t=concrete(10,True)
    t.rect(1,2,29,29,(38,44,46));t.rect(3,2,25,24,(85,94,79))
    t.rect(4,3,23,4,(154,156,104));t.rect(4,8,12,16,(60,73,68));t.rect(5,9,10,14,(40,47,46))
    for y in range(10,23,3):t.rect(6,y,8,1,(98,110,102))
    t.rect(18,8,8,14,(110,124,107));t.rect(19,9,6,7,(24,46,48));t.rect(20,10,3,2,(114,189,143))
    t.rect(20,18,2,2,(213,116,67));t.rect(23,18,2,2,(224,199,93))
    t.rect(4,26,24,3,(49,53,49));t.scratches(6,[(107,73,50),(156,117,75)]);return t

def barrels():
    t=concrete(11,False)
    for x,y,c in [(3,3,(130,107,60)),(17,4,(90,117,105)),(10,17,(125,75,53))]:
        t.rect(x+2,y,10,14,(35,43,41));t.rect(x,y+2,14,10,(35,43,41))
        t.rect(x+2,y+2,10,10,c);t.rect(x+4,y+3,6,6,tuple(min(255,v+34) for v in c))
        t.rect(x+2,y+9,10,2,(53,58,49));t.p(x+9,y+4,(245,194,85))
    return t

def fence():
    t=concrete(12,False)
    t.rect(0,2,32,2,(42,49,48));t.rect(0,29,32,2,(42,49,48))
    for x in range(-24,32,8):
        t.line(x,4,x+24,28,(128,142,129));t.line(x+24,4,x,28,(106,121,112))
    for x in (1,29):t.rect(x,0,3,32,(39,52,54));t.rect(x,2,1,27,(156,165,148))
    return t

def grate():
    t=Tile((49,58,63),13);t.rect(0,0,32,2,(134,139,126));t.rect(0,30,32,2,(31,42,47))
    for y in range(3,30,5):
        t.rect(1,y,30,2,(107,120,119))
        for x in range(2,30,5):t.rect(x,y+2,2,3,(30,40,44))
    t.grit(150,9);return t

def stain():
    t=concrete(15,True)
    for y in range(8,24):
        for x in range(4,28):
            if ((x-16)/12)**2+((y-17)/8)**2<t.rng.uniform(.55,1.1):
                t.p(x,y,t.rng.choice([(76,43,41),(97,46,42),(124,50,43),(57,41,41)]))
    for x,y in [(6,7),(25,23),(27,19),(9,26)]:t.rect(x,y,2,1,(117,50,46))
    return t

def make_png(dest):
    from sprite_refresh import material_finish
    tiles=[concrete(),concrete(2,True),asphalt(),rails(),rails(True),wall(),wall(True),hazard(),
           container((144,74,56),8),container((66,113,119),9),container((143,128,67),10),
           machine(),barrels(),fence(),grate(),stain()]
    names=['GROUND','CONCRETE','ASPHALT','RAIL','RAIL','WALL','WINDOW','HAZARD','CONTAINER','CONTAINER','CONTAINER','MACHINE','BARRELS','FENCE','GRATE','BLOOD']
    width=256
    rows=[bytearray(width*4) for _ in range(width)]
    for i,t in enumerate(tiles):
        pixels=material_finish(t.bytes(),32,i);assert len(pixels)==4096
        for grade in range(4):
            x=(i%4)*32+(grade%2)*128;y=(i//4)*32+(grade//2)*128
            for row in range(32):
                stripe=b''.join(grade_pixel(pixels[(row*32+col)*4:(row*32+col+1)*4],grade,names[i],col,row) for col in range(32))
                rows[y+row][x*4:(x+32)*4]=stripe
    raw=b''.join(b'\0'+r for r in rows)
    dest.write_bytes(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",width,width,8,6,0,0,0))+chunk(b"IDAT",zlib.compress(raw,9))+chunk(b"IEND",b""))

def main():
    p=argparse.ArgumentParser();p.add_argument("--tex3ds",required=True);p.add_argument("--output",type=pathlib.Path,required=True);p.add_argument("--build-dir",type=pathlib.Path,required=True);args=p.parse_args()
    args.build_dir.mkdir(parents=True,exist_ok=True)
    png=args.build_dir/"yard.png";packed=args.build_dir/"yard.t3x";make_png(png)
    subprocess.run([args.tex3ds,"-f","rgba8","-z","none","-o",str(packed),str(png)],check=True)
    data=packed.read_bytes();assert len(data)>=256*256*4
    lines=["    "+",".join(f"0x{b:02x}" for b in data[i:i+24])+"," for i in range(0,len(data),24)]
    args.output.write_text("// Generated industrial atlas.\n#pragma once\nstatic const unsigned char yardTextureData[] __attribute__((aligned(16))) = {\n"+"\n".join(lines)+"\n};\n")
if __name__=="__main__":main()

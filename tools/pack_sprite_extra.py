#!/usr/bin/env python3
"""One 256x256 atlas for the expanded cinematic cast and collectible icons."""
import argparse,pathlib,struct,subprocess,zlib
from pack_art32 import chunk,grade_pixel
from sprite_refresh import dungeon_cells,pickup_icon,spitter_attack_cells,spitter_attack_xy
def build_png(dest):
    w=h=256;rows=[bytearray(w*4) for _ in range(h)]
    def put(pix,n,x,y):
        assert len(pix)==n*n*4
        for r in range(n):rows[y+r][x*4:(x+n)*4]=pix[r*n*4:(r+1)*n*4]
    for i,pix in enumerate(dungeon_cells()):put(pix,64,i%4*64,i//4*64 if i<8 else 192)
    for i in range(12):put(pickup_icon(i),32,i%8*32,128+i//8*32)
    for pose,pix in enumerate(spitter_attack_cells(),1):
        for grade in range(4):
            x,y=spitter_attack_xy(grade,pose)
            graded=b"".join(grade_pixel(pix[i*4:i*4+4],grade,"SPITTER",i%32,i//32) for i in range(1024))
            put(graded,32,x,y)
    raw=b''.join(b'\0'+row for row in rows)
    dest.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(raw,9))+chunk(b'IEND',b''))
def main():
    p=argparse.ArgumentParser();p.add_argument('--tex3ds',required=True);p.add_argument('--output',type=pathlib.Path,required=True);p.add_argument('--build-dir',type=pathlib.Path,required=True);a=p.parse_args()
    a.build_dir.mkdir(parents=True,exist_ok=True);png=a.build_dir/'sprite_extra.png';tex=a.build_dir/'sprite_extra.t3x';build_png(png)
    subprocess.run([a.tex3ds,'-f','rgba8','-z','none','-o',str(tex),str(png)],check=True)
    data=tex.read_bytes();lines=['    '+','.join(f'0x{b:02x}' for b in data[i:i+24])+',' for i in range(0,len(data),24)]
    a.output.write_text('// Original remastered cast and pickup atlas.\n#pragma once\nstatic const unsigned char spriteExtraTextureData[] __attribute__((aligned(16)))={\n'+'\n'.join(lines)+'\n};\n')
if __name__=='__main__':main()

#!/usr/bin/env python3
"""Pack the approved divine portraits with a material-detail pass."""
import argparse,pathlib,struct,subprocess,zlib
from sprite_refresh import material_finish
from pack_art32 import chunk
def make_png(source,dest,rgba=None):
    src=source.read_bytes()
    assert src[:8]==b'\x89PNG\r\n\x1a\n' and struct.unpack('>II',src[16:24])==(256,128), 'divine atlas must be 256x128'
    if rgba is None:rgba=subprocess.check_output(['ffmpeg','-v','error','-i',str(source),'-frames:v','1','-f','rawvideo','-pix_fmt','rgba','-'])
    assert len(rgba)==256*128*4
    rows=[bytearray(256*4) for _ in range(128)]
    for i in range(2):
        tex=b''.join(rgba[(r*256+i*128)*4:(r*256+(i+1)*128)*4] for r in range(128))
        tex=material_finish(tex,128,i,True)
        for y in range(128):rows[y][i*512:(i+1)*512]=tex[y*512:(y+1)*512]
    raw=b''.join(b'\0'+r for r in rows)
    dest.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',256,128,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(raw,9))+chunk(b'IEND',b''))
def main():
    p=argparse.ArgumentParser();p.add_argument('--tex3ds',required=True);p.add_argument('--source',required=True,type=pathlib.Path)
    p.add_argument('--output',required=True,type=pathlib.Path);p.add_argument('--build-dir',required=True,type=pathlib.Path);a=p.parse_args()
    a.build_dir.mkdir(parents=True,exist_ok=True);tex=a.build_dir/'divine.t3x';png=a.build_dir/'divine_refreshed.png'
    make_png(a.source,png);subprocess.run([a.tex3ds,'-f','rgba8','-z','none','-o',str(tex),str(png)],check=True)
    data=tex.read_bytes();lines=['    '+','.join(f'0x{b:02x}' for b in data[i:i+24])+',' for i in range(0,len(data),24)]
    a.output.write_text('// Generated divine atlas.\n#pragma once\nstatic const unsigned char divineTextureData[] __attribute__((aligned(16)))={\n'+'\n'.join(lines)+'\n};\n')
if __name__=='__main__':main()

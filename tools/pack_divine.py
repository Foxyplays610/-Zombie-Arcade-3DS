#!/usr/bin/env python3
"""Pack the two approved divine character portraits as one 3DS texture."""
import argparse, pathlib, struct, subprocess
def main():
 p=argparse.ArgumentParser()
 p.add_argument('--tex3ds',required=True);p.add_argument('--source',required=True,type=pathlib.Path)
 p.add_argument('--output',required=True,type=pathlib.Path);p.add_argument('--build-dir',required=True,type=pathlib.Path)
 a=p.parse_args()
 src=a.source.read_bytes()
 assert src[:8]==b'\x89PNG\r\n\x1a\n' and struct.unpack('>II',src[16:24])==(256,128), 'divine atlas must be 256x128'
 a.build_dir.mkdir(parents=True,exist_ok=True)
 tex=a.build_dir/'divine.t3x'
 subprocess.run([a.tex3ds,'-f','rgba8','-z','none','-o',str(tex),str(a.source)],check=True)
 data=tex.read_bytes()
 lines=['    '+','.join(f'0x{b:02x}' for b in data[i:i+24])+',' for i in range(0,len(data),24)]
 a.output.write_text('// Generated divine atlas.\n#pragma once\nstatic const unsigned char divineTextureData[] __attribute__((aligned(16)))={\n'+'\n'.join(lines)+'\n};\n')
if __name__=='__main__':main()

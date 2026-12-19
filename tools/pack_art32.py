#!/usr/bin/env python3
"""Decode original pixel art to PNG and let devkitPro tex3ds create the GPU texture.
No Pillow or custom GPU tiling code is required. The C header embeds the T3X so
both CIA and 3DSX work without external files or romfs.
"""
import argparse
import pathlib
import re
import struct
import subprocess
import zlib

def read_array(text, name):
    section = re.search(r"\b" + name + r"\[\]\s*=\s*\{(.*?)\};", text, re.S)
    if not section:
        raise ValueError("Missing array " + name)
    return [int(n, 0) for n in re.findall(r"0x[0-9a-fA-F]+|\d+", section.group(1))]

def chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xffffffff)

def grade_pixel(pixel, style, name, x, y):
    r, g, b, a = pixel
    if not a or style == 0 or name == "GLOW":
        return pixel
    # Character silhouettes stay readable at night, and red details remain red.
    actor = name.startswith(("PLAYER", "NORMAL", "RUNNER", "TANK", "SPITTER", "BOSS", "CRAWLER", "SCREAMER", "ARMORED"))
    red = r > g*1.40 and r > b*1.25 and r < 190
    if name.startswith("WINDOW") and 8 <= x < 24 and 9 <= y < 23 and r > 185 and g > 120:
        if style == 1:  # daylight: sky reflected in glass
            return bytes((min(255, int(r*.55+30)), min(255, int(g*.75+70)), min(255, int(b*.55+115)), a))
        if style in (2, 3):  # windows are emissive at golden hour and night
            return bytes((255, min(255, int(g*.90+22)), min(255, int(b*.85+9)), a))
    if style == 1:     # clear blue sky, bright colorful surfaces
        rgb = (r*1.24+26, g*1.31+29, b*1.13+21)
        if name.startswith("GRASS") and g >= r and g >= b:
            rgb = (r*1.13+15, g*1.55+25, b*1.14+18)
    elif style == 2:   # golden sunset with violet-blue shadow colors
        rgb = (r*1.22+21, g*.98+8, b*1.05+19)
    else:              # deep indigo night but never pitch black
        rgb = (r*.65+12, g*.77+14, b*1.12+34)
        if actor:
            rgb = (r*.84+15, g*.90+17, b*1.05+26)
        if name == "LAMP" and r > 180 and g > 110:
            rgb = (255, min(255,g+25), b)
    if red:
        rgb = (max(rgb[0],r*.92+5), rgb[1]*.82, rgb[2]*.82)
    return bytes(tuple(max(0,min(255,round(v))) for v in rgb)+(a,))

def make_png(source, dest):
    from sprite_refresh import base_actor, material_finish
    text = source.read_text()
    palette = read_array(text, "artColors")
    offsets = read_array(text, "artOffsets")
    runs = read_array(text, "artRuns")
    count = int(re.search(r"ART_COUNT\s*=\s*(\d+)", text).group(1))
    names = dict((int(i), n) for n, i in re.findall(r"ART_(\w+)\s*=\s*(\d+)\s*,", text))
    assert 0 < count <= 64 and len(offsets) == count + 1
    assert offsets[0] == 0 and offsets[-1] == len(runs)
    # Four identically arranged 256x256 quadrants, one official 512x512 atlas.
    # 0 original/normal, 1 clear day, 2 golden dusk, 3 blue night.
    width = 512
    rows = [bytearray(width*4) for _ in range(width)]
    for i in range(count):
        pixels = bytearray()
        for r in runs[offsets[i]:offsets[i+1]]:
            run_length, color = r >> 10, r & 1023
            assert 0 < run_length <= 63 and color < len(palette)
            pixels += palette[color].to_bytes(4,"big") * run_length
        assert len(pixels) == 32*32*4, (i,len(pixels))
        replacement=base_actor(i)
        if replacement is not None:pixels=replacement
        elif i!=27:pixels=material_finish(pixels,32,i)
        for grade in range(4):
            x = (i%8)*32 + (grade%2)*256
            y = (i//8)*32 + (grade//2)*256
            for row in range(32):
                if grade == 0:
                    stripe = pixels[row*128:(row+1)*128]
                else:
                    stripe = b"".join(grade_pixel(bytes(pixels[(row*32+col)*4:(row*32+col+1)*4]),grade,names[i],col,row)
                                      for col in range(32))
                rows[y+row][x*4:(x+32)*4] = stripe
    raw = b"".join(b"\0" + row for row in rows)
    dest.write_bytes(b"\x89PNG\r\n\x1a\n" +
                     chunk(b"IHDR", struct.pack(">IIBBBBB", width,width,8,6,0,0,0)) +
                     chunk(b"IDAT", zlib.compress(raw,9)) + chunk(b"IEND",b""))
    print(f"Validated {count} original art cells and 4 lighting grades in {width}x{width} atlas")

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tex3ds", required=True)
    parser.add_argument("--source", type=pathlib.Path, required=True)
    parser.add_argument("--output", type=pathlib.Path, required=True)
    parser.add_argument("--build-dir", type=pathlib.Path, required=True)
    args = parser.parse_args()
    args.build_dir.mkdir(parents=True, exist_ok=True)
    png = args.build_dir / "art32.png"
    packed = args.build_dir / "art32.t3x"
    make_png(args.source, png)
    subprocess.run([args.tex3ds, "-f", "rgba8", "-z", "none",
                    "-o", str(packed), str(png)], check=True)
    data = packed.read_bytes()
    if len(data) < 512 * 512 * 4:
        raise ValueError("Unexpectedly small uncompressed GPU texture")
    # Align for the texture import/DMA path and keep the build self-contained.
    lines = ["    " + ",".join(f"0x{b:02x}" for b in data[i:i+24]) + ","
             for i in range(0, len(data), 24)]
    args.output.write_text("// Generated by tools/pack_art32.py. Do not edit.\n"
                           "#pragma once\n"
                           "static const unsigned char artTextureData[] __attribute__((aligned(16))) = {\n"
                           + "\n".join(lines) + "\n};\n")
    print(f"Packed official T3X data: {len(data)} bytes")

if __name__ == "__main__":
    main()

"""Generate desktop atlases from the original 3DS art pipelines, not replacement art."""
from pathlib import Path
import struct, sys, subprocess
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import pack_divine, pack_sprite_extra, pack_forest, pack_dirt_road, pack_hospital, pack_art32, pack_yard, pack_ground_zero, pack_fusion, pack_cathedral, pack_legacy, pack_pixel_font, pack_weapons

gen = ROOT / 'pc/generated'
assets = ROOT / 'pc/dist/assets'
gen.mkdir(parents=True, exist_ok=True)
assets.mkdir(parents=True, exist_ok=True)

def atlas(name, png, symbol, prefix=''):
    img = Image.open(png).convert('RGBA')
    data = struct.pack('<II', *img.size) + img.tobytes()
    (assets / (name+'.rgba')).write_bytes(data)
    return prefix + f'static const unsigned char {symbol}[] = "assets/{name}.rgba";\n'

def make(name, fn, symbol):
    png = gen / (name+'.png')
    fn(png)
    (gen / (name+'_texture.h')).write_text('#pragma once\n'+atlas(name,png,symbol))

make('sprite_extra',pack_sprite_extra.build_png,'spriteExtraTextureData')
make('art32', lambda p: pack_art32.make_png(ROOT/'source/art32.h',p), 'artTextureData')
make('yard', pack_yard.make_png, 'yardTextureData')
make('ground_zero', pack_ground_zero.build_png, 'groundZeroTextureData')
make('forest', pack_forest.build_png, 'forestTextureData')
make('dirt_road', pack_dirt_road.build_png, 'dirtRoadTextureData')
make('traveler_map', lambda p: Image.open(ROOT/'assets/traveler_map.png').save(p), 'travelerMapTextureData')
make('fusion', pack_fusion.build_png, 'fusionTextureData')
make('hospital', pack_hospital.build_png, 'hospitalTextureData')
make('cathedral', pack_cathedral.build_png, 'cathedralTextureData')
make('weapon', lambda p: pack_weapons.make_png(ROOT/'assets/weapons.png',p,Image.open(ROOT/'assets/weapons.png').convert('RGBA').tobytes()), 'weaponTextureData')
make('divine', lambda p: pack_divine.make_png(ROOT/'assets/divine_atlas.png',p,Image.open(ROOT/'assets/divine_atlas.png').convert('RGBA').tobytes()), 'divineTextureData')
png=gen/'pixel_font.png'
metrics=pack_pixel_font.build_png(png)
(gen/'pixel_font_texture.h').write_text('#pragma once\n'+atlas('pixel_font',png,'pixelFontTextureData','static const unsigned char pixelFontWidths[95]={'+','.join(map(str,metrics))+'};\n'))
pages=pack_legacy.build(ROOT,gen/'legacy.png')
parts=['#pragma once\n']; meta=[]
for i,(p,w,h,count) in enumerate(pages):
    symbol=f'legacyTextureData{i}'
    parts.append(atlas(f'legacy_{i}',p,symbol))
    meta.append(f'{{{symbol},sizeof({symbol}),{w},{h},{count}}}')
parts.append(f'#define LEGACY_ATLAS_COUNT {len(pages)}\n')
parts.append('static const struct {const unsigned char *data;size_t size;int width,height,count;} legacyAtlasData[LEGACY_ATLAS_COUNT]={'+','.join(meta)+'};\n')
(gen/'legacy_texture.h').write_text(''.join(parts))
Image.open(ROOT/'assets/icon.png').convert('RGBA').save(assets/'icon.bmp')
subprocess.run([sys.executable,str(ROOT/'tools/fetch_audio_assets.py')],check=True)
subprocess.run([sys.executable,str(ROOT/'tools/compose_music.py'),'--output',str(gen/'music_assets.h')],check=True)

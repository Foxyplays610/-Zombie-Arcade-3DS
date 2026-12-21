"""Validate baked art dimensions, animation identities, alpha and mirrors."""
import argparse, pathlib, struct, tempfile,zlib
import pack_art32,pack_sprite_extra,pack_cathedral,pack_fusion,pack_ground_zero,pack_weapons
from sprite_refresh import base_actor,dungeon_cells,pickup_icon,material_finish,player_designed_james,player_designed_walker,player_designed_spitter,spitter_attack_cells,spitter_attack_xy
ROOT=pathlib.Path(__file__).resolve().parents[1]
def decode(path):
    b=path.read_bytes();i=8;data=b'';wh=None
    while i<len(b):
        n=struct.unpack('>I',b[i:i+4])[0];k=b[i+4:i+8];x=b[i+8:i+8+n];i+=12+n
        if k==b'IHDR':wh=struct.unpack('>II',x[:8]);assert x[8:10]==b'\x08\x06'
        if k==b'IDAT':data+=x
    w,h=wh;raw=zlib.decompress(data);assert len(raw)==h*(1+w*4)
    assert all(raw[y*(1+w*4)]==0 for y in range(h))
    return w,h,b''.join(raw[y*(w*4+1)+1:(y+1)*(w*4+1)] for y in range(h))
def cell(a,w,x,y,n):
    return b''.join(a[((y+r)*w+x)*4:((y+r)*w+x+n)*4] for r in range(n))
def check_sprite(raw,n):
    assert len(raw)==n*n*4
    assert 0<sum(a>0 for a in raw[3::4])<n*n
    assert len(set(raw[i:i+4] for i in range(0,len(raw),4)))>=7
def main():
    a=argparse.ArgumentParser();a.add_argument('--weapons',type=pathlib.Path,default=ROOT/'assets/weapons.png');args=a.parse_args()
    base=[base_actor(i) for i in range(29,59)]
    for i in range(29,59):
        current=base_actor(i);prior=base_actor(i,historical=True)
        assert (current!=prior)==(29<=i<=43 or 50<=i<=52)
    james=[player_designed_james(frame,d) for d in range(4) for frame in range(3)]
    assert len(set(james))==12
    for frame in range(3):
        right=player_designed_james(frame,3)
        left=player_designed_james(frame,1)
        assert left==b"".join(right[(y*32+x)*4:(y*32+x+1)*4] for y in range(32) for x in reversed(range(32)))
    for i,raw in enumerate(james,29):
        assert raw==base_actor(i)
        colors=set(raw[j:j+4] for j in range(0,len(raw),4))
        assert bytes((244,242,229,255)) in colors
        assert bytes((30,59,105,255)) in colors
        assert bytes((87,67,45,255)) in colors
    for frame in range(3):
        walker=player_designed_walker(frame)
        assert walker==base_actor(41+frame)
        for x in (13,17):
            assert walker[(8*32+x)*4:(8*32+x)*4+4]==bytes((237,99,78,255))
        assert any(walker[j:j+4]==bytes((39,111,127,255)) for j in range(0,len(walker),4))
    poses=spitter_attack_cells()
    assert len(set(poses))==3
    for f in range(3):
        assert player_designed_spitter(f)==base_actor(50+f)
        for x in (13,17):
            assert base_actor(50+f)[(8*32+x)*4:(8*32+x)*4+4]==bytes((237,99,78,255))
    for i,pose in enumerate(poses):
        check_sprite(pose,32)
        for x in (13,17):
            y=8-(2 if i==2 else 1)
            assert pose[(y*32+x)*4:(y*32+x)*4+4]==bytes((237,99,78,255))
    actors=dungeon_cells();icons=[pickup_icon(i) for i in range(12)]
    for group,n in [(base,32),(actors,64),(icons,32)]:
        assert len(set(group))==len(group)
        for raw in group:check_sprite(raw,n);assert material_finish(raw,n)[3::4]==raw[3::4]
    with tempfile.TemporaryDirectory() as td:
        td=pathlib.Path(td);p=td/'atlas.png'
        pack_art32.make_png(ROOT/'source/art32.h',p);w,h,raw=decode(p);assert (w,h)==(512,512)
        for i,expected in enumerate(base,29):assert cell(raw,w,i%8*32,i//8*32,32)==expected
        for i,expected in enumerate(james,29):
            for grade in range(4):
                x=i%8*32+(grade%2)*256;y=i//8*32+(grade//2)*256
                actual=cell(raw,w,x,y,32)
                graded=b"".join(pack_art32.grade_pixel(expected[k*4:k*4+4],grade,"PLAYER",k%32,k//32) for k in range(1024))
                assert actual==graded and actual[3::4]==expected[3::4]
        print("James: all 12 distinct poses, left/right mirror, original palette and four lighting grades passed.")
        for frame in range(3):
            for grade in range(4):
                i=41+frame;x=i%8*32+(grade%2)*256;y=i//8*32+(grade//2)*256
                assert cell(raw,w,x,y,32)[3::4]==base_actor(i)[3::4]
        pack_sprite_extra.build_png(p);w,h,raw=decode(p);assert (w,h)==(256,256)
        for i,sprite in enumerate(actors):assert cell(raw,w,i%4*64,i//4*64 if i<8 else 192,64)==sprite
        for i,sprite in enumerate(icons):assert cell(raw,w,i%8*32,128+i//8*32,32)==sprite
        for pose,pix in enumerate(poses,1):
            for grade in range(4):
                x,y=spitter_attack_xy(grade,pose)
                actual=cell(raw,w,x,y,32)
                expected=b"".join(pack_art32.grade_pixel(pix[i*4:i*4+4],grade,"SPITTER",i%32,i//32) for i in range(1024))
                assert actual==expected
        for module,size,count,start in [(pack_cathedral,256,5,11),(pack_ground_zero,256,2,14),(pack_fusion,512,45,0)]:
            module.build_png(p);w,h,raw=decode(p);assert (w,h)==(size,size)
            side=size//64;cells=[cell(raw,w,i%side*32,i//side*32,32) for i in range(start,start+count)]
            assert len(set(cells))==count
            for c in cells:check_sprite(c,32)
        pack_weapons.make_png(args.weapons,p);w,h,raw=decode(p);assert (w,h)==(512,256)
        for grade in range(4):
            for i in range(16):
                x=(grade%2)*128+i%4*32;y=(grade//2)*128+i//4*32
                left=cell(raw,w,x,y,32);right=cell(raw,w,x+256,y,32)
                assert right==b''.join(left[row*128:(row+1)*128] for row in reversed(range(32)))
        # New custom fire artwork preserves atlas dimensions and all mirrors;
        # neutral flash color stays unchanged in the four lighting grades.
        def weapon_cell(g,i):return cell(raw,w,(g%2)*128+i%4*32,(g//2)*128+i//4*32,32)
        normal=weapon_cell(0,1);fire=weapon_cell(0,14);flash=weapon_cell(0,15)
        assert normal!=fire and all(any(c[3::4]) for c in (normal,fire,flash))
        assert all(weapon_cell(g,15)==flash for g in range(4))
        assert all(weapon_cell(g,1)[3::4]==normal[3::4] for g in range(4))
        assert all(weapon_cell(g,14)[3::4]==fire[3::4] for g in range(4))
        # The user's orange/yellow colors survived the bake.
        assert bytes((246,195,88,255)) in flash and bytes((244,122,47,255)) in flash
        print("Custom shotgun: normal, firing, emissive flash, four grades and mirrors passed.")

    cap=(ROOT/'source/dungeon_cinematic.h').read_text()
    assert 'dunRect(8,179,.74f' in cap and 'dunRect(10,181,.75f' in cap
    print('Sprite refresh: 30 unique actor frames, 10 detailed cast poses, 12 pickups, 5 cult ranks, 2 mutants, 45 hybrids, four lighting grades and mirrored weapon cells passed.')
if __name__=='__main__':main()

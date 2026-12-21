#!/usr/bin/env python3
"""Authoring helper: place Foxyplays610's two original pixel-art frames in the
existing editable weapon sheet. Not invoked at runtime or in the build."""
from pathlib import Path
from PIL import Image

ROOT=Path(__file__).resolve().parents[1]
PALETTE={
    (0,0,0,255):(28,31,34,255),
    (8,8,12,255):(35,35,39,255),
    (85,86,92,255):(105,111,118,255),
    (37,30,17,255):(102,77,48,255),
    (53,30,12,255):(125,79,46,255),
}
def adapt(im,box,palette):
    crop=im.crop(box).transpose(Image.Transpose.ROTATE_270)
    out=Image.new("RGBA",crop.size)
    out.putdata([palette.get(p,p) for p in crop.getdata()])
    return out.resize((out.width*2,out.height*2),Image.Resampling.NEAREST)
def authored_cells(normal,fire):
    assert normal.size==fire.size==(32,32)
    cells={}
    # Identical right-facing art anchors; the flash is separate so that
    # the existing wall-occlusion gate and light effect remain intact.
    for i,im,box in [(1,normal,(13,13,20,26)),(14,fire,(12,14,19,27))]:
        frame=Image.new("RGBA",(32,32))
        frame.paste(adapt(im,box,PALETTE),(4,9))
        cells[i]=frame
    flash=Image.new("RGBA",(32,32))
    flash.paste(adapt(fire,(12,10,19,14),{}),(16,9))
    cells[15]=flash
    return cells
def main():
    sheet=ROOT/"assets/weapons.png"
    art=Image.open(sheet).convert("RGBA")
    src=ROOT/"assets/user_sprites"
    for i,frame in authored_cells(Image.open(src/"shotgun_normal.png").convert("RGBA"),Image.open(src/"shotgun_fire.png").convert("RGBA")).items():
        art.paste(frame,((i%4)*32,(i//4)*32))
    art.save(sheet)
if __name__=="__main__":main()

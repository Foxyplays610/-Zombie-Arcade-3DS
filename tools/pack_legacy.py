#!/usr/bin/env python3
"""Reconstruct historical scenes from archived map grids and original art.
Images are NOT hardware screenshots. Keep one fixed preview per version.
Paged RGB565 atlases grow only when new versions are appended; one draw call per preview.
"""
import argparse,json,math,pathlib,random,struct,subprocess,zlib
from pack_art32 import chunk,read_array,grade_pixel
import pack_yard as yard
import pack_ground_zero as gz
import pack_cathedral as cat
import pack_hospital as hospital
import pack_dirt_road as dirt

W,H=128,64
def canvas(color=(25,25,35)):
    return [list(color) for _ in range(W*H)]
def p(a,x,y,c):
    if 0<=x<W and 0<=y<H:a[y*W+x]=list(c[:3])
def rect(a,x,y,w,h,c):
    for yy in range(y,y+h):
        for xx in range(x,x+w):p(a,xx,yy,c)
def circle(a,x,y,r,c):
    for yy in range(y-r,y+r+1):
        for xx in range(x-r,x+r+1):
            if (xx-x)**2+(yy-y)**2<=r*r:p(a,xx,yy,c)
def blit(a,s,x,y,w,h,grade=0,name="FLOOR"):
    for yy in range(h):
        for xx in range(w):
            i=((yy*32//h)*32+xx*32//w)*4
            v=s[i:i+4]
            if v[3]>127:
                p(a,x+xx,y+yy,grade_pixel(v,grade,name,xx*32//w,yy*32//h))
def load_art(root):
    txt=(root/"source/art32.h").read_text()
    colors=read_array(txt,"artColors");offset=read_array(txt,"artOffsets");runs=read_array(txt,"artRuns")
    art=[]
    for i in range(len(offset)-1):
        buf=b"".join(colors[r&1023].to_bytes(4,"big")*(r>>10) for r in runs[offset[i]:offset[i+1]])
        assert len(buf)==4096
        art.append(buf)
    return art
def legacy_tile(a,x,y,t,r,c,era):
    base=(37,42,44) if (r+c)%2 else (43,48,50)
    if era>=24:base=(43,49,52) if (r+c)%2 else (49,55,58)
    if era>=43:base=(79,66,62) if t in "i." else (48,48,55)
    rect(a,x,y,6,5,base)
    if t in "#W":
        rect(a,x,y,6,5,(52,58,67) if era<43 else (49,39,37))
        rect(a,x,y,6,1,(91,101,112) if era<43 else (139,91,66))
        if t=="W":rect(a,x+1,y+1,4,2,(185,143,81))
    elif t=="C":
        rect(a,x,y,6,5,(112,75,43));rect(a,x+1,y+1,4,1,(184,132,73));p(a,x+3,y+3,(65,47,40))
    elif t=="=":
        rect(a,x,y,6,5,(49,52,59))
        if c%3==1 and r%2==0:rect(a,x+1,y+2,3,1,(132,125,100))
    elif t=="s":rect(a,x,y,6,5,(93,91,85))
    elif t=="i":rect(a,x,y,6,5,(100,79,64))
    if era>=24 and (r*7+c*3)%5==0:p(a,x+4,y+3,(76,81,76) if era<43 else (126,97,72))
def early_actor(a,x,y,player,era,boss=False):
    if era>=24:
        player_px=["....DDDD....","...DCCCCD...","..DCCWWCCD..","..DCCVVCCD..","..DBBBBBBD..",".DBBBBBBBBD.",".DBBKKBBBKD.",".DBBKKBBBKD.","..DBBBBBBD..","...DK..KD...","...DK..KD...","....DDDD...."]
        zombie_px=["....DDDD....","...DGGGGD...","..DGGGGGGD..","..DGRGGRGD..","..DGGOGGGD..","..DGGGGGGD..",".DBGGGGGGBD.",".DBBGGGBBBD.","..DDBBBBDD..","...DK..KD...","...DK..KD...","....DDDD...."]
        pal={"D":(22,29,31),"K":(39,43,48),"B":(43,76,91) if player else (83,57,48),"C":(45,114,157),"W":(143,220,239),"V":(80,226,255),"G":(77,151,89),"R":(255,72,57),"O":(48,31,29)}
        bits=player_px if player else zombie_px
        for yy in range(8):
            for xx in range(8):
                ch=bits[yy*12//8][xx*12//8]
                if ch in pal:p(a,x-4+xx,y-4+yy,pal[ch])
        return
    edge=(28,33,41);skin=(208,175,126) if player else (95,148,80)
    cloth=(74,135,224) if player else (57,105,57)
    if boss:cloth=(121,65,54)
    rect(a,x-2,y+2,5,2,edge)
    rect(a,x-2,y-3,5,4,skin)
    rect(a,x-2,y+1,5,3,cloth)
    rect(a,x-2,y+4,2,1,edge);rect(a,x+1,y+4,2,1,edge)
    if not player:
        p(a,x-1,y-2,(255,85,70));p(a,x+1,y-2,(255,85,70))
    else:rect(a,x+2,y+1,4,1,(172,191,195))
FONT={"0":[7,5,5,5,7],"1":[2,6,2,2,7],"2":[6,1,2,4,7],"3":[6,1,2,1,6],"4":[5,5,7,1,1],"5":[7,4,6,1,6],"6":[3,4,6,5,2],"7":[7,1,2,2,2],"8":[2,5,2,5,2],"9":[2,5,3,1,6],"A":[2,5,7,5,5],"B":[6,5,6,5,6],"C":[3,4,4,4,3],"D":[6,5,5,5,6],"E":[7,4,6,4,7],"F":[7,4,6,4,4],"G":[3,4,5,5,3],"H":[5,5,7,5,5],"I":[7,2,2,2,7],"J":[1,1,1,5,2],"K":[5,5,6,5,5],"L":[4,4,4,4,7],"M":[5,7,7,5,5],"N":[5,7,7,7,5],"O":[2,5,5,5,2],"P":[6,5,6,4,4],"Q":[2,5,5,7,3],"R":[6,5,6,5,5],"S":[3,4,2,1,6],"T":[7,2,2,2,2],"U":[5,5,5,5,7],"V":[5,5,5,5,2],"W":[5,5,7,7,5],"X":[5,5,2,5,5],"Y":[5,5,2,2,2],"Z":[7,1,2,4,7],"-":[0,0,7,0,0],"/":[1,1,2,4,4],".":[0,0,0,0,2]}
def tiny(a,x,y,word,color=(219,225,202)):
    for ch in word.upper():
        for r,bits in enumerate(FONT.get(ch,[0]*5)):
            for col in range(3):
                if bits&(4>>col):p(a,x+col,y+r,color)
        x+=4
def panel(a,x,y,w,h):
    rect(a,x,y,w,h,(54,76,79));rect(a,x+1,y+1,w-2,h-2,(21,40,43))
def menu_preview(era,art):
    a=canvas((13,24,31));gold=(244,194,109)
    if era in (63,64):
        tiny(a,8,4,"ZOMBIE INDEX",gold);tiny(a,90,4,"1/5" if era==63 else "MENU")
        for i,kind in enumerate(["WALKER","RUNNER"]):
            y=13+i*24;panel(a,7,y,114,22);blit(a,art[41 if i==0 else 44],12,y+2,18,18)
            tiny(a,35,y+3,kind,gold);tiny(a,35,y+11,"FIELD REPORT");rect(a,35,y+18,55,1,(120,159,140))
    elif era==65:
        tiny(a,8,5,"CONTEXT ARCHIVE",gold)
        for i,name in enumerate(["RECOVERED NOTES","ZOMBIE INDEX","CELESTIALS"]):
            y=15+i*15;panel(a,5,y,118,13);tiny(a,10,y+4,name,gold)
            rect(a,100,y+6,14,2,(109,157,122))
    else:
        tiny(a,8,5,"CELESTIALS",gold)
        for i,name in enumerate(["TUNG TUNG","DRAKE BERRY"]):
            x=8+i*62;panel(a,x,15,52,38)
            # Representative hood and angel artwork; not a historical photo.
            if i==0:
                rect(a,x+15,24,22,18,(210,201,174));rect(a,x+20,20,12,4,(213,179,99));rect(a,x+8,27,8,12,(216,217,194));rect(a,x+35,27,8,12,(216,217,194))
            else:
                rect(a,x+15,31,22,14,(99,51,130));rect(a,x+20,20,12,13,(198,153,130));rect(a,x+19,19,14,4,(52,39,43));rect(a,x+20,32,2,10,(179,144,91));rect(a,x+30,32,2,10,(179,144,91))
            tiny(a,x,55,name,gold)
    return a
def preview(e,maps,art,special,root):
    era=e["sourceIndex"];v=e["version"];rng=random.Random(301+v)
    a=canvas()
    # Faithful first-era color/radius from original code. No map.
    if v==0:
        circle(a,64,32,2,(80,140,255))
        for x,y in [(13,16),(33,49),(87,12),(107,44),(53,11),(97,52)]:circle(a,x,y,2,(70,170,70))
        rect(a,69,31,3,1,(235,224,141))
        return a
    if era==97:
        a=canvas((32,43,49))
        rect(a,0,46,128,18,(54,63,50))
        for i in range(7):
            x=14+i*16
            circle(a,x,26,5,(123,68,35));circle(a,x,26,4,(241,165,59))
            rect(a,x-2,24,2,1,(255,236,166))
            for q in range(i+1):p(a,x-3+q%4*2,27+q//4,(141,73,44))
        rect(a,60,37,8,12,(56,99,131));rect(a,61,34,6,5,(244,189,58))
        for x,y in [(53,33),(72,32),(54,44),(72,43),(62,30)]:rect(a,x,y,2,4,(242,198,82))
        rect(a,2,2,124,10,(22,25,30));tiny(a,5,5,"ECHOES OF THE DEAD",(242,218,174))
        rect(a,2,52,124,10,(22,25,30));tiny(a,5,55,"7 ECHOES / V82.0",(242,218,174))
        return a
    if era==96:
        # Original holiday illustration; existing previews stay immutable.
        a=canvas((24,43,58))
        rect(a,0,42,128,22,(132,165,178))
        for i in range(38):p(a,(i*71+13)%128,(i*43+11)%60,(219,234,232))
        for x in (7,91):
            rect(a,x,19,30,27,(75,60,47))
            rect(a,x-2,16,34,4,(196,215,220))
            for j,c in enumerate(((236,102,85),(238,191,87),(108,190,151),(107,166,235))):
                rect(a,x+j*7,22,3,3,c)
            rect(a,x+9,32,11,11,(225,169,91))
        rect(a,62,39,4,12,(118,79,49))
        rect(a,61,14,6,5,(216,235,238))
        rect(a,56,19,16,8,(43,118,74));rect(a,51,27,26,9,(37,104,68))
        rect(a,46,36,36,9,(29,87,60))
        for x,y,c in ((57,23,(224,85,71)),(65,28,(235,194,85)),(51,35,(96,177,219)),(72,38,(235,194,85))):
            rect(a,x,y,3,3,c)
        rect(a,2,2,124,10,(25,27,31));tiny(a,5,5,"CHRISTMAS OF THE DEAD",(242,218,174))
        rect(a,2,52,124,10,(25,27,31));tiny(a,5,55,"8 HOLIDAYS / V81.0",(242,218,174))
        return a
    if era==95:
        a=canvas((57,42,32))
        for y in range(0,H,12):rect(a,0,y,W,1,(105,77,52))
        rect(a,3,3,122,12,(25,25,27));tiny(a,7,6,"HEALING SCARCITY",(242,218,174))
        for i in range(10):
            x=5+i*12
            rect(a,x,22,10,13,(91,71,52) if i==0 else (39,34,31))
            if i==0:
                rect(a,x+1,25,8,7,(220,218,190))
                rect(a,x+4,26,2,5,(161,59,54));rect(a,x+2,28,6,1,(161,59,54))
        tiny(a,7,40,"1 IN 10 RETAINED",(241,218,176))
        tiny(a,7,53,"V80.1",(236,178,92))
        return a
    if era==94:
        a=canvas((58,43,33))
        for y in range(0,H,12):rect(a,0,y,W,1,(101,77,52))
        rect(a,3,3,122,11,(25,25,27));tiny(a,7,6,"SKILL TREE / RUSH",(242,218,174))
        for i,label in enumerate(("COMBAT","MOBILITY","SURVIVAL")):
            x=3+i*41
            rect(a,x,17,40,42,(37,35,31));tiny(a,x+3,20,label,(236,178,92))
            for j in range(3):
                rect(a,x+4,30+j*9,32,7,(97,72,47) if j==0 else (60,55,48))
                rect(a,x+7,32+j*9,3,3,(241,190,100) if j==0 else (127,111,85))
        return a
    if era==93:
        # New rustic checkpoint and route tracker, independent of future artwork.
        a=canvas((57,42,32))
        for y in range(0,H,12):
            rect(a,0,y,W,1,(105,77,52))
        rect(a,3,3,122,10,(27,27,26));tiny(a,7,6,"WAVE 7/10",(241,218,176))
        for i in range(10):rect(a,7+i*11,16,9,3,(205,158,90) if i<7 else (77,66,54))
        rect(a,4,23,120,16,(43,37,32));tiny(a,9,27,"SAVE & QUIT",(241,218,176))
        rect(a,4,43,120,16,(43,37,32));tiny(a,9,48,"CONTINUE RUN",(241,218,176))
        return a
    if era==92:
        from sprite_refresh import player_designed_james
        a=canvas((27,37,42))
        rect(a,3,3,122,9,(19,24,30));tiny(a,5,5,"JAMES / SURVIVOR",(244,194,109))
        for i,d in enumerate((0,1,2,3)):
            x=2+i*31
            rect(a,x,15,30,35,(44,55,56))
            blit(a,player_designed_james(0,d),x,16,30,30,0,"PLAYER")
            tiny(a,x+3,54,("FRONT","LEFT","BACK","RIGHT")[i],(172,201,181))
        return a
    if era==91:
        # Reconstruct the user-drawn top-down idle and firing artwork in
        # miniature, using the same gray/brown/orange palette.
        a=canvas((27,37,42))
        rect(a,4,3,120,9,(19,24,30));tiny(a,19,5,"SHOTGUN REDESIGN",(244,194,109))
        palette={"D":(28,31,34),"B":(102,77,48),"S":(105,111,118),
                 "W":(213,213,213),"L":(140,140,140),"O":(244,122,47),"Y":(246,195,88)}
        base=[".DDDDD.","DSSBSSD","DSSBSSD","DSSBSSD","DSSBSSD","DSSBSSD","DSSBSSD",
              "DSSBSSD","DBBBBBD",".DBBBD.","..DBD..","..DBD..","..DDD.."]
        fire=["...Y...",".YYOYY.",".OYOYO.",".OOYOO.",".DDBDD.",
              "DWWBWWD","DLLBLLD"]+base[3:]
        for x,pose,label in [(31,base,"IDLE"),(83,fire,"FIRING")]:
            rect(a,x-20,16,42,36,(44,55,56))
            for yy,row in enumerate(reversed(pose)):
                for xx,ch in enumerate(row):
                    if ch in palette:rect(a,x-16+yy*2,26+xx*2,2,2,palette[ch])
            tiny(a,x-len(label)*2,55,label,(172,201,181))
        return a
    if era==90:
        # Historical reconstruction of the weathered menu and its settings plate.
        a=canvas((57,42,32))
        for y in range(0,H,12):
            rect(a,0,y,W,1,(105,77,52))
            for j in range(7):
                rect(a,(y*17+j*21)%W,y+4+(j*7)%6,11+(j%3)*3,1,(77,54,39))
        rect(a,2,2,60,60,(99,69,42));rect(a,4,4,56,56,(50,35,27))
        tiny(a,20,6,"ZOMBIE",(241,218,176));tiny(a,20,13,"ARCADE",(215,140,77))
        for i,name in enumerate(["START","LEVEL","CONTEXT","SETTINGS"]):
            yy=23+i*9
            rect(a,7,yy,50,7,(113,82,49) if i==3 else (75,52,35))
            tiny(a,10,yy+1,name,(241,218,176))
        rect(a,65,2,61,60,(107,83,60));rect(a,67,4,57,56,(42,37,32))
        tiny(a,75,6,"SETTINGS",(241,218,176))
        for i,name in enumerate(["MODE","SOUND","CYCLE","FX","3D","COMBAT"]):
            yy=15+i*7
            tiny(a,70,yy,name,(241,218,176));rect(a,111,yy+2,8,2,(227,169,97))
        return a
    if era==89:
        from sprite_refresh import base_actor,spitter_attack_cells
        a=canvas((27,37,42))
        for i,pix in enumerate([base_actor(50)]+spitter_attack_cells()):
            x=2+i*31
            blit(a,pix,x,15,30,30,0,"SPITTER")
        for x,y in [(106,27),(110,31),(117,32),(122,38)]:
            rect(a,x,y,2,2,(148,230,97))
        rect(a,2,2,124,9,(19,24,30));tiny(a,5,4,"SPITTER REDESIGN",(244,194,109))
        tiny(a,11,55,"CHARGE AND SPORE",(172,201,181))
        return a
    if era==88:
        from sprite_refresh import base_actor
        # Original concept's cream, green and teal palette is preserved in
        # the three animation cells. Show the actual current art in Legacy.
        a=canvas((27,37,42))
        for i in range(3):
            x=15+i*36
            rect(a,x,15,32,32,(43,56,57))
            blit(a,base_actor(41+i),x,15,32,32,0,"NORMAL")
        rect(a,2,2,124,9,(19,24,30))
        tiny(a,5,4,"WALKER REDESIGN",(244,194,109))
        tiny(a,18,55,"FOXYPLAYS610 ART",(172,201,181))
        return a
    if era==87:
        from sprite_refresh import base_actor
        _,atlas=special[67]
        for rr in range(12):
            for cc in range(22):
                blit(a,atlas[3 if rr==0 or cc in (0,21) else 1 if 8<=cc<=13 else 0],cc*6,rr*5,6,5,0)
        for x,y,r in [(37,23,4),(46,34,5),(58,19,4),(64,27,7),(78,34,4),(85,20,4),(91,30,3)]:
            circle(a,x,y,r,(137,50,119));circle(a,x,y,max(1,r-2),(244,104,151))
            rect(a,x,y-1,2,3,(240,182,103))
        blit(a,base_actor(35,historical=True),57,33,14,14,0,"PLAYER")
        rect(a,2,47,124,15,(158,112,71));rect(a,3,48,122,13,(30,25,41))
        tiny(a,7,50,"DUNGEON",(240,188,99));tiny(a,7,56,"THE CURSE RELEASED",(235,229,220))
        return a
    if era==86:
        from sprite_refresh import robe,base_actor
        _,atlas=special[67]
        for rr in range(12):
            for cc in range(22):
                blit(a,atlas[3 if rr==0 or cc in (0,21) else 1 if 8<=cc<=13 else 0],cc*6,rr*5,6,5,0)
        rect(a,6,20,25,17,(115,104,123));rect(a,8,22,21,12,(64,42,83))
        blit(a,robe(0,32,False,True,"josh"),56,15,16,16,0)
        blit(a,base_actor(35,historical=True),57,33,14,14,0,"PLAYER")
        rect(a,77,32,4,6,(212,177,103));rect(a,76,34,6,2,(212,177,103));rect(a,78,33,2,4,(188,116,239))
        rect(a,2,47,124,15,(158,112,71));rect(a,3,48,122,13,(30,25,41))
        tiny(a,7,50,"JOSH", (240,188,99));tiny(a,7,56,"A CITY TO THE NORTH", (235,229,220))
        return a
    if era==85:
        # The v74.6 options screen with the original combat feedback preview.
        rect(a,0,0,128,64,(17,30,35))
        rect(a,4,4,120,56,(31,40,47))
        tiny(a,9,8,"COMBAT EFFECTS",(244,194,109))
        rect(a,7,18,114,12,(72,61,48))
        tiny(a,11,22,"COMBAT EFFECTS ON",(240,213,150))
        rect(a,10,36,108,19,(43,46,51))
        blit(a,art[0],25,35,17,17,0,"PLAYER")
        for x,y in [(73,42),(85,47),(81,39),(91,43)]:
            rect(a,x,y,2,2,(198,78,91))
        circle(a,83,45,2,(240,198,120))
        tiny(a,10,57,"OPTION SAVED",(184,196,184))
        return a
    if era==84:
        from sprite_refresh import robe,base_actor
        _,atlas=special[67]
        for rr in range(12):
            for cc in range(22):
                blit(a,atlas[3 if rr==0 or cc in (0,21) else 1 if 8<=cc<=13 else 0],cc*6,rr*5,6,5,0)
        for yy in range(10,57):
            for xx in range(2,126):
                dd=(xx-64)**2+(yy-31)**2
                if 19**2<=dd<=21**2 or 8**2<=dd<=9**2:p(a,xx,yy,(228,175,99))
        blit(a,robe(0,32,False,False,"josh"),56,23,16,16,0)
        blit(a,base_actor(35,historical=True),89,39,14,14,0,"PLAYER")
        rect(a,28,2,72,8,(43,25,60));tiny(a,33,4,"ECLIPSE RING",(244,196,123))
        return a
    if era==83:
        # Throne-room continuity: occupied altar is visible during Josh's warning.
        from sprite_refresh import altar_scott,robe
        _,atlas=special[67]
        for rr in range(12):
            for cc in range(22):
                blit(a,atlas[3 if rr==0 or cc in (0,21) else 1 if 8<=cc<=13 else 0],cc*6,rr*5,6,5,0)
        rect(a,51,5,26,8,(112,81,59));rect(a,57,7,14,6,(94,46,110))
        rect(a,6,20,25,17,(115,104,123));rect(a,8,22,21,12,(64,42,83))
        blit(a,altar_scott(32),8,19,21,21,0)
        blit(a,robe(0,32,False,False,"josh"),57,23,15,15,0)
        rect(a,2,45,124,17,(158,112,71));rect(a,3,46,122,15,(30,25,41))
        tiny(a,7,48,"JOSH",(240,188,99));tiny(a,7,55,"A WARNING...",(235,229,220))
        return a
    if era==82:
        # Ritual chamber with the relocated west-wall altar and rescue prompt.
        from sprite_refresh import altar_scott,robe,base_actor
        _,atlas=special[67]
        for rr in range(12):
            for cc in range(22):
                blit(a,atlas[3 if rr==0 or cc in (0,21) else 1 if 8<=cc<=13 else 0],cc*6,rr*5,6,5,0)
        rect(a,6,20,25,17,(115,104,123));rect(a,8,22,21,12,(64,42,83))
        blit(a,altar_scott(32),8,19,21,21,0)
        blit(a,robe(0,32,False,False,"josh"),57,16,17,17,0)
        blit(a,base_actor(35,historical=True),59,29,13,13,0,"PLAYER")
        rect(a,2,45,124,17,(158,112,71));rect(a,3,46,122,15,(30,25,41))
        tiny(a,7,48,"JAMES",(240,188,99));tiny(a,7,55,"RESCUE SCOTT?",(235,229,220))
        return a
    if era==81:
        # Overhead throne room with the new field-terminal dialogue panel.
        from sprite_refresh import robe, civilian
        _,atlas=special[67]
        for rr in range(12):
            for cc in range(22):
                blit(a,atlas[3 if rr==0 or cc in (0,21) else 1 if 8<=cc<=13 else 0],cc*6,rr*5,6,5,0)
        rect(a,51,5,26,8,(112,81,59));rect(a,57,7,14,6,(94,46,110))
        blit(a,robe(0,32,False,True,"josh"),57,23,15,15,0)
        for xx in (38,78):blit(a,robe(2,32,True,True,"cult"),xx,28,13,13,0)
        blit(a,civilian("partner",32),79,12,13,13,0)
        rect(a,2,45,124,17,(158,112,71));rect(a,3,46,122,15,(30,25,41))
        tiny(a,7,48,"JOSH",(240,188,99));tiny(a,7,55,"MY LORD, DRAKE.",(235,229,220))
        return a
    if era==80:
        # Final Dungeon patch: real refreshed sprite cells, not mock artwork.
        from sprite_refresh import base_actor,robe
        _,atlas=special[67]
        for rr in range(12):
            for cc in range(22):
                blit(a,atlas[3 if rr==0 or cc in (0,21) else 1 if 8<=cc<=13 else 0],cc*6,rr*5,6,5,0)
        for i,x,y,w in [(29,52,40,21),(41,14,14,19),(44,34,27,17),(47,86,22,24),(50,107,35,18)]:
            blit(a,base_actor(i,historical=True),x,y,w,w,0,"PLAYER" if i==29 else "NORMAL")
        blit(a,robe(0,32,False,False,"josh"),57,13,24,24,0)
        rect(a,2,2,93,9,(19,23,27));tiny(a,5,4,"SPRITE REFRESH",(244,194,109))
        return a
    if era==79:
        # Original miniature of the dungeon's ritual chamber and boss encounter.
        _,atlas=special[67]
        for rr in range(12):
            for cc in range(22):
                tile=3 if rr==0 or cc==0 or cc==21 else 1 if 8<=cc<=13 else 0
                blit(a,atlas[tile],cc*6,rr*5,6,5,0)
        # White robe, purple/gold bands, brown curls and glasses.
        rect(a,60,21,10,14,(234,228,211));rect(a,61,23,2,11,(108,54,143));rect(a,67,23,2,11,(108,54,143))
        rect(a,64,24,2,10,(233,182,75));rect(a,61,15,8,7,(222,177,148));rect(a,60,14,10,3,(103,65,45))
        rect(a,61,18,3,2,(38,31,44));rect(a,66,18,3,2,(38,31,44));rect(a,64,19,2,1,(38,31,44))
        for k in range(8):
            ang=k*math.pi/4
            circle(a,65+round(math.cos(ang)*17),30+round(math.sin(ang)*11),1,(176,85,224))
        blit(a,art[29],60,46,10,10,0,"PLAYER")
        rect(a,97,14,21,26,(50,41,57))
        rect(a,105,21,5,6,(223,180,151));rect(a,102,27,10,10,(117,132,104))
        for k in range(5):rect(a,97+k*5,14,1,26,(162,151,170))
        rect(a,2,2,65,9,(19,23,27));tiny(a,5,4,"THE DUNGEON",(244,194,109))
        return a
    if era==78:
        # Stability release: real cathedral nave layout, with a sample
        # stress-test scene using the existing cathedral sprites.
        grid=maps["67"];mapping,atlas=special[67]
        for rr in range(12):
            for cc in range(22):
                t=grid[13+rr][15+cc]
                blit(a,atlas[mapping.get(t,0)],cc*6,rr*5,6,5,0)
        blit(a,art[29],72,31,9,9,0,"PLAYER")
        for i,(x,y) in enumerate([(14,27),(28,42),(61,18),(85,40),(110,22),(104,50)]):
            blit(a,atlas[11+i%5],x,y,8,9,0,"NORMAL")
        rect(a,2,2,83,9,(19,23,27));tiny(a,5,4,"STABILITY UPDATE",(244,194,109))
        return a
    if era==77:
        # Miniature of the actual approved world-map artwork, with a sample
        # route showing travel from Outskirts to Ground Zero.
        raw=zlib.decompress((root/"assets/traveler_map_preview.zrgb").read_bytes())
        assert len(raw)==W*H*3
        a=[list(raw[i:i+3]) for i in range(0,len(raw),3)]
        points=[(24,46),(29,44),(34,44),(39,47),(46,47),(53,47),(58,46),(64,45),(69,45),
                (69,42),(72,40),(74,38),(73,35),(70,34),(71,32),(75,30),(73,28),(72,26),
                (76,24),(77,23),(76,20),(77,16)]
        for (x,y),(nx,ny) in zip(points,points[1:]):
            steps=max(abs(nx-x),abs(ny-y),1)
            for k in range(steps+1):p(a,round(x+(nx-x)*k/steps),round(y+(ny-y)*k/steps),(255,214,86))
        circle(a,76,14,2,(255,214,86));p(a,76,14,(42,38,20))
        for x in range(88,113,4):p(a,x,15,(188,189,174))
        circle(a,97,15,2,(188,189,174));p(a,97,15,(42,38,20))
        rect(a,85,5,26,7,(20,29,22));tiny(a,87,7,"FOREST",(217,216,195))
        rect(a,3,3,61,9,(20,29,22));tiny(a,6,5,"TRAVELER MAP",(255,222,141))
        return a
    if era==76:
        # Use the archived live dirt-road grid and the real terrain art.
        a=canvas((26,45,39));grid=maps["76"];ox,oy=7,16
        tiles=[t.bytes() for t in dirt.tiles()]
        for rr in range(12):
            for cc in range(22):
                r,c=oy+rr,ox+cc;t=grid[r][c];x,y=cc*6,rr*5
                if t=='n':blit(a,tiles[3],x,y,6,5,1)
                elif t=='m':
                    center=16 if r<9 else 16+(r-9)//3 if r<19 else 19-(r-19)//3 if r<31 else 16
                    delta=abs(c-center)
                    blit(a,tiles[1 if delta==2 else 2 if delta>=4 else 0],x,y,6,5,1)
                else:blit(a,art[{"T":63,"F":62,"#":62,"C":22}.get(t,0)],x,y,6,5,1)
        blit(a,art[35],55,42,9,9,1,"PLAYER")
        blit(a,art[44],79,17,8,9,1,"RUNNER")
        rect(a,4,3,52,10,(20,29,34));tiny(a,8,5,"NORTH EXIT",(255,224,58))
        rect(a,65,5,2,11,(255,224,58));rect(a,62,8,8,2,(255,224,58))
        p(a,66,4,(255,224,58))
        return a
    if era==75:
        # A reconstruction of the real Highway grid, with road markings and
        # actual four-by-two wreck footprints and a visible exit indicator.
        a=canvas((26,45,39));grid=maps["75"];ox,oy=50,4
        for rr in range(12):
            for cc in range(22):
                r,c=oy+rr,ox+cc;t=grid[r][c];x,y=cc*6,rr*5
                if t in "=V>":
                    blit(a,art[4],x,y,6,5,1)
                    if t=='=' and r in (8,13) and c%3!=2:rect(a,x,y+2,6,1,(205,203,173))
                    if t=='=' and r==10:rect(a,x,y+4,6,1,(217,172,73))
                    if t=='>':rect(a,x,y,6,5,(236,188,71))
                else:
                    blit(a,art[{"T":63,"F":62,"#":62,"H":62,"C":22,"s":8}.get(t,0)],x,y,6,5,1)
        for c,r in [(13,7),(26,12),(42,7),(54,12),(63,8)]:
            x,y=(c-ox)*6,(r-oy)*5
            blit(a,art[24],x,y,12,10,1);blit(a,art[25],x+12,y,12,10,1)
        blit(a,art[29],53,29,9,9,1,"PLAYER")
        blit(a,art[44],23,35,8,8,1,"RUNNER")
        rect(a,4,3,63,10,(20,29,34));tiny(a,8,5,"EXIT OPEN",(255,224,58))
        rect(a,51,7,10,2,(255,224,58));p(a,61,6,(255,224,58));p(a,61,8,(255,224,58))
        return a
    if era==74:
        # Original ident's title card miniature, not a claimed hardware screenshot.
        a=canvas((10,17,27))
        for y in range(64):rect(a,0,y,128,1,(10+y//4,17+y//4,27+y//4))
        for i in range(22):p(a,(i*97+17)%127,(i*47+9)%37,(75,91,108))
        circle(a,107,12,5,(76,92,105))
        for i in range(13):
            h=7+(i*23+13)%11;x=i*10-2
            rect(a,x,57-h,9,h+7,(10,16,23));rect(a,x+1,56-h,7,1,(16,24,33))
            if i%3==1:rect(a,x+2,59-h,2,1,(84,67,43))
        rect(a,6,3,116,1,(57,74,84));rect(a,6,60,116,1,(57,74,84))
        tiny(a,52,19,"ZOMBIE",(113,217,220));tiny(a,52,30,"ARCADE",(239,101,78))
        tiny(a,14,43,"SURVIVE THE AFTERMATH",(230,194,137))
        return a
    if era in (63,64,65,66):return menu_preview(era,art)
    if era in (71,72):
        # The PC edition kept the original top/bottom contents side by side.
        a=canvas((10,18,23));panel(a,2,5,84,53);panel(a,88,5,38,30)
        if era==71:
            grid=maps["48"]
            for y in range(10):
                for x in range(16):
                    t=grid[13+y][17+x]
                    artid={"#":10,"W":13,"=":4,"s":8,"i":16,"C":22,"D":21,"F":62,"T":63,"V":24}.get(t,0)
                    blit(a,art[artid],4+x*5,6+y*5,5,5,1)
            blit(a,art[29],39,25,9,9,1,"PLAYER");blit(a,art[41],66,20,8,9,1,"NORMAL")
        else:
            tiny(a,22,19,"ZOMBIE",(90,220,245));tiny(a,22,30,"ARCADE",(255,85,75));tiny(a,20,41,"PC EDITION")
        tiny(a,90,8,"STATUS",(244,194,109));rect(a,91,16,28,3,(167,82,80));rect(a,91,23,23,3,(223,186,113))
        tiny(a,90,38,"WASD");tiny(a,90,45,"MOUSE");tiny(a,90,52,"F11")
        return a
    # Real map grids extracted from historical C snapshots.
    idx=max(int(i) for i in maps if int(i)<=era)
    grid=maps[str(idx)]
    rr,cc=len(grid),len(grid[0])
    grade=2 if era==46 else 3 if era>=53 else 0
    if idx==50:grade=0 if era==50 else grade
    if idx==57:grade=3
    if idx==67:grade=3 if era==70 else 2
    if idx==73:grade=0
    # Frame camera around thematic locations, varying each fixed preview.
    if cc<=20:ox=oy=0
    elif idx==67:ox,oy=18,5
    elif idx==73:ox,oy=53,39
    elif idx==57:ox,oy=(0,1) if era<66 else (34,2)
    elif idx==50:ox,oy=18,12
    elif idx>=47:ox,oy=18+(v%3)*3,12+(v%2)*3
    else:ox,oy=10+(v%3)*3,5+(v%2)*2
    walk=[]
    for r in range(12):
        for col in range(20):
            tr,tc=oy+r,ox+col
            if tr>=rr or tc>=cc:continue
            t=grid[tr][tc];x,y=4+col*6,2+r*5
            if t=="~":rect(a,x,y,6,5,(12,17,24));continue
            if era<44:legacy_tile(a,x,y,t,tr,tc,era)
            else:
                tm,assets=special.get(idx,({},[]))
                if idx==73 and t=="p":blit(a,assets[0],x,y,6,5,grade);blit(a,assets[12],x,y,6,5,grade)
                elif t in tm:blit(a,assets[tm[t]],x,y,6,5,grade)
                else:
                    artid={"#":10,"W":13,"=":4,"s":8,"i":16,"R":19,"C":22,"D":21,"B":59,"S":60,"P":61,"F":62,"T":63,"V":24,"E":21,"A":10}.get(t,(tr+tc)%4)
                    if t=="=":artid=4+(tc%4)
                    blit(a,art[artid],x,y,6,5,grade,"WINDOW" if t=="W" else "FLOOR")
            if t not in "#WCBS PTFVUJKHLNOAbfd~":walk.append((x+3,y+2))
    if not walk:return a
    # Actors placed only on open ground in each recreated view.
    hero=min(walk,key=lambda pos:(pos[0]-64)**2+(pos[1]-32)**2)
    enemies=[q for q in walk if (q[0]-hero[0])**2+(q[1]-hero[1])**2>220]
    rng.shuffle(enemies)
    for k,(x,y) in enumerate(enemies[:5]):
        if era<44:early_actor(a,x,y,False,era,era>=21 and k==0)
        else:
            if idx==67:blit(a,special[67][1][11+k],x-4,y-4,9,9 if k<4 else 11,grade,"NORMAL")
            elif idx==57 and era>=61 and k==0:blit(a,art[53],x-5,y-5,12,12,grade,"BOSS")
            else:blit(a,art[41 if k<2 else [44,50,47][k-2]],x-4,y-4,8,9,grade,"NORMAL")
    x,y=hero
    if era<44:early_actor(a,x,y,True,era)
    else:blit(a,art[29+(v%3)],x-4,y-4,9,9,grade,"PLAYER")
    if era>=51:rect(a,x+2,y,4,2,(161,170,175));p(a,x+6,y,(214,197,144))
    if 53<=era<=56 or era==70:
        # Reconstructed beam appearance; grades progress from hard to soft edge.
        angle=-math.pi/2+.35
        for yy in range(H):
            for xx in range(W):
                dx,dy=xx-x,yy-y;d=math.hypot(dx,dy)
                diff=abs(math.atan2(math.sin(math.atan2(dy,dx)-angle),math.cos(math.atan2(dy,dx)-angle)))
                cone=max(0,min(1,(.57-diff)*8))*max(0,1-d/44)
                if era==53:cone=1.0 if diff<.52 and d<40 else 0.0
                gain=(.39 if era==53 else .62)+cone*.72
                old=a[yy*W+xx];p(a,xx,yy,[min(255,int(v*gain)) for v in old])
        if era>=55:
            for xx,yy in enemies[:5]:p(a,xx-1,yy-1,(239,73,71));p(a,xx+1,yy-1,(239,73,71))
    if era>=61 and idx==57:
        # The fusion update's distinct boss bar.
        rect(a,12,56,104,6,(20,25,30));rect(a,15,58,98,2,(57,61,59));rect(a,15,58,79,2,(168,215,87))
    if era==68:
        # Legacy view miniature: original dot image inset in the archive frame.
        a=canvas((15,25,31));rect(a,8,5,112,54,(43,58,61));rect(a,12,9,104,44,(25,25,35))
        circle(a,64,31,2,(80,140,255))
        for xx,yy in [(25,18),(42,41),(84,18),(102,40)]:circle(a,xx,yy,2,(70,170,70))
        rect(a,10,55,108,1,(171,132,78))
    return a
def build(root,out):
    history=json.loads((root/"assets/legacy_history.json").read_text())
    entries=history["entries"];maps=history["maps"]
    assert entries and entries[0]["version"]==0 and all(a["version"]<b["version"] for a,b in zip(entries,entries[1:]))
    art=load_art(root)
    reactor=[gz.ground(30,(81,87,81)),yard.concrete(31,True),gz.lab(),yard.asphalt(),gz.wall(),gz.wall(True),gz.stripe(),gz.contamination(),gz.vessel(),gz.console(),gz.apparatus(),yard.barrels(),yard.fence(),gz.stripe(True)]
    cathedral=[cat.stone(),cat.carpet(),cat.paving(),cat.wall(),cat.wall(True),cat.pew(),cat.box(),cat.door(),cat.altar(),cat.candle(),cat.lectern()]+[cat.rank(i) for i in range(5)]
    ym=[yard.concrete(2),yard.concrete(3,True),yard.asphalt(),yard.fence(),yard.barrels(),yard.rails()]
    hosp=hospital.tiles()
    special={73:({"h":0,"#":2,"W":3,"b":4,"f":5,"d":6,"S":7,"u":8,"w":9,"D":10,"p":12},[a.bytes() for a in hosp]),50:({"k":0,"j":1,"q":2,"F":3,"L":4,"r":5,"v":5},[a.bytes() for a in ym]),
             57:({"k":0,"j":1,"l":2,"q":3,"#":4,"W":5,"M":6,"n":7,"N":8,"O":9,"H":10,"L":11,"F":12,"D":13},[a.bytes() for a in reactor]),
             67:({"e":0,"a":1,"q":2,"#":3,"W":4,"B":5,"C":6,"D":7,"N":8,"H":9,"O":10},[a.bytes() for a in cathedral])}
    seen=set();pages=[]
    for page in range((len(entries)+63)//64):
        group=entries[page*64:(page+1)*64]
        cols=min(8,1<<(len(group)-1).bit_length())
        nrows=(len(group)+cols-1)//cols
        rows_count=1<<(nrows-1).bit_length()
        width,height=cols*W,rows_count*H
        rows=[bytearray(width*3) for _ in range(height)]
        for i,e in enumerate(group):
            pixels=preview(e,maps,art,special,root)
            raw=bytes(v for rgb in pixels for v in rgb)
            assert len(raw)==W*H*3 and raw not in seen, ("duplicate preview",e["version"])
            seen.add(raw)
            x=(i%cols)*W;y=(i//cols)*H
            for r in range(H):rows[y+r][x*3:(x+W)*3]=raw[r*W*3:(r+1)*W*3]
        raw=b"".join(b"\0"+r for r in rows)
        path=out if page==0 else out.with_name(out.stem+f"_{page}"+out.suffix)
        path.write_bytes(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",width,height,8,2,0,0,0))+chunk(b"IDAT",zlib.compress(raw,9))+chunk(b"IEND",b""))
        pages.append((path,width,height,len(group)))
    print(f"Validated {len(entries)} distinct historical illustrations in {len(pages)} atlas pages.")
    return pages
def main():
    p=argparse.ArgumentParser();p.add_argument("--tex3ds",required=True);p.add_argument("--output",type=pathlib.Path,required=True);p.add_argument("--build-dir",type=pathlib.Path,required=True);a=p.parse_args()
    root=pathlib.Path(__file__).resolve().parent.parent
    a.build_dir.mkdir(parents=True,exist_ok=True)
    pages=build(root,a.build_dir/"legacy.png")
    chunks=["// Generated paged historical preview atlas.\n#pragma once\n"]
    meta=[]
    for n,(png,width,height,count) in enumerate(pages):
        packed=a.build_dir/f"legacy_{n}.t3x"
        subprocess.run([a.tex3ds,"-f","rgb565","-z","none","-o",str(packed),str(png)],check=True)
        data=packed.read_bytes();assert len(data)>=width*height*2
        lines=["    "+",".join(f"0x{b:02x}" for b in data[i:i+24])+"," for i in range(0,len(data),24)]
        name=f"legacyTextureData{n}"
        chunks.append("static const unsigned char "+name+"[] __attribute__((aligned(16)))={\n"+"\n".join(lines)+"\n};\n")
        meta.append("{"+name+",sizeof("+name+"),"+str(width)+","+str(height)+","+str(count)+"}")
    chunks.append("#define LEGACY_ATLAS_COUNT "+str(len(pages))+"\n")
    chunks.append("static const struct {const unsigned char *data;size_t size;int width,height,count;} legacyAtlasData[LEGACY_ATLAS_COUNT]={\n"+",\n".join(meta)+"\n};\n")
    a.output.write_text("".join(chunks))
if __name__=="__main__":main()


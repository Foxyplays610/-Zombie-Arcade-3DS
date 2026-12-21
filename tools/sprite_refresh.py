"""Original 32-bit-style pixel sprites. Nothing here runs in the game loop.
The legacy atlas still reads the historical RLE art, not these replacements.
Geometry is specified in 32-pixel units, with a higher-resolution cast sheet
for the cinematic. No external artwork or rasterizer dependency."""
import math

def shade(c,d):return tuple(max(0,min(255,v+d)) for v in c[:3])
class Canvas:
    def __init__(self,n=32):
        self.n=n;self.s=n/32;self.a=[(0,0,0,0)]*(n*n)
    def p(self,x,y,c):
        if 0<=x<self.n and 0<=y<self.n:self.a[y*self.n+x]=tuple(c)+(255,) if len(c)==3 else tuple(c)
    def poly(self,points,c):
        points=[(x*self.s,y*self.s) for x,y in points]
        for y in range(max(0,int(min(p[1] for p in points))),min(self.n,math.ceil(max(p[1] for p in points)))):
            cross=[]
            for (a,b),(d,e) in zip(points,points[1:]+points[:1]):
                if (b<=y+.5<e) or (e<=y+.5<b):cross.append(a+(d-a)*(y+.5-b)/(e-b))
            cross.sort()
            for l,r in zip(cross[::2],cross[1::2]):
                for x in range(max(0,math.ceil(l-.5)),min(self.n,math.ceil(r-.5))):self.p(x,y,c)
    def rect(self,x,y,w,h,c):self.poly([(x,y),(x+w,y),(x+w,y+h),(x,y+h)],c)
    def line(self,x,y,X,Y,c,w=1):
        dx=X-x;dy=Y-y;l=max(.001,math.hypot(dx,dy));ox=-dy*w/(2*l);oy=dx*w/(2*l)
        self.poly([(x+ox,y+oy),(X+ox,Y+oy),(X-ox,Y-oy),(x-ox,y-oy)],c)
    def oval(self,x,y,rx,ry,c):
        self.poly([(x+math.cos(i*math.pi/8)*rx,y+math.sin(i*math.pi/8)*ry) for i in range(16)],c)
    def bytes(self):return bytes(v for p in self.a for v in p)

INK=(24,28,36);SOLE=(42,49,52);STEEL=(107,139,151);BRASS=(219,177,89)
def boot(t,x,y,stretch=0,coat=(59,67,73)):
    t.poly([(x,y),(x+4,y-.3),(x+5,y+4+stretch),(x+5,y+6+stretch),(x-1,y+6+stretch),(x-1,y+4+stretch)],INK)
    t.poly([(x+.4,y+.5),(x+3.7,y+.3),(x+4,y+4+stretch),(x,y+4+stretch)],coat)
    t.rect(x+.1,y+4+stretch,4,1,shade(coat,22));t.rect(x-1,y+5+stretch,6,1,SOLE)
def plate(t,x,y,w,h,c):
    t.poly([(x,y+1),(x+1,y),(x+w-1,y),(x+w,y+1),(x+w,y+h-1),(x+w-1,y+h),(x+1,y+h),(x,y+h-1)],INK)
    t.poly([(x+.7,y+1.3),(x+1.5,y+.6),(x+w-1,y+.6),(x+w-.6,y+1.5),(x+w-.6,y+h-1),(x+1,y+h-.6),(x+.6,y+h-1)],c)
    t.line(x+1.2,y+1,x+w-1.5,y+1,shade(c,37),.65)
    t.line(x+w-1,y+2,x+w-1,y+h-1,shade(c,-30),.7)
    if w>=5 and h>=4:t.rect(x+1,y+h-1.7,.7,.7,shade(c,60))
def humanoid(kind,frame=0,dir=0,n=32):
    t=Canvas(n);player=kind=='player';broad=kind in ('tank','boss','husk','armored')
    col,skin,trim={
      'player':((62,112,128),(208,162,120),(183,163,108)),
      'walker':((64,99,88),(124,153,105),(131,158,112)),
      'runner':((74,96,65),(157,176,105),(195,174,76)),
      'tank':((116,76,53),(149,142,98),(158,108,72)),
      'spitter':((94,66,123),(119,150,90),(190,160,219)),
      'boss':((113,54,46),(161,132,87),(208,155,78)),
      'screamer':((109,65,115),(140,157,114),(181,114,174)),
      'armored':((70,100,121),(135,157,115),(144,185,195)),
      'leech':((54,107,81),(125,174,94),(159,225,122)),
      'husk':((89,111,106),(141,153,106),(177,177,131)),
    }[kind]
    step={0:0,1:1,2:-1}[frame];back=player and dir==2;side=player and dir in (1,3);flip=dir==1
    # Full silhouettes; distinct leg positions preserve the three-cycle walk.
    boot(t,10,24-step,step*.3,shade(col,-30));boot(t,18,24+step,-step*.3,shade(col,-36))
    left,right=(4,28) if broad else (7,25)
    t.poly([(left,13),(11,11),(21,11),(right,13),(right+1,20),(24,22),(23,26),(9,26),(8,22),(left-1,20)],INK)
    t.poly([(left+2,14),(11,12),(21,12),(right-2,14),(right-1,20),(22,22),(22,24),(10,24),(10,21),(left+1,20)],col)
    t.poly([(11,13),(16,12),(14,19),(11,23),(10,21)],shade(col,23))
    t.poly([(20,13),(23,15),(22,24),(17,24),(18,19)],shade(col,-24))
    # Shoulder seams, articulated gloves and cuff edges instead of block arms.
    if broad:
        plate(t,left,12,7,7,shade(col,17));plate(t,right-7,12,7,7,shade(col,4))
    else:
        t.poly([(left,13),(left+4,13),(left+3,19),(left+1,21),(left-1,20)],shade(col,17))
        t.poly([(right-4,13),(right,13),(right+1,20),(right-2,21),(right-3,19)],shade(col,-15))
    for x,y in ((left-1,20-step*.5),(right-2,20+step*.5)):
        t.poly([(x,y),(x+3,y-1),(x+4,y+1),(x+3,y+5),(x,y+4)],INK)
        t.rect(x+.5,y+.5,2.4,2.8,skin if not player else (179,145,109));t.rect(x+.6,y,2.3,1,shade(skin,22))
    t.rect(10,23,12,2,INK);t.rect(14,23,4,2,trim);t.rect(15,23.4,2,.65,shade(trim,40))
    # Garment details and gear make every class readable at gameplay size.
    if player:
        if back:
            plate(t,10,13,12,11,(92,97,75));plate(t,12,14,8,6,(121,124,92));t.rect(13,20,6,2,(56,63,59))
        else:
            t.line(11,13,12,22,(160,146,106),1.6);t.line(21,13,20,22,(160,146,106),1.3)
            plate(t,12,15,8,5,(49,67,68));t.rect(14,16,4,1,(176,186,154));plate(t,12,20,4,3,(112,112,79));plate(t,17,20,4,3,(112,112,79))
    elif kind in ('armored','husk','boss'):
        plate(t,10,13,12,10,shade(col,8));plate(t,12,15,8,4,shade(col,30));plate(t,12,20,8,3,shade(col,-10))
        for x in (11,20):t.rect(x,17,1,1,trim)
    elif kind=='spitter':
        for x in (11,18):
            t.oval(x+1.5,18,2.6,4.3,INK);t.oval(x+1.5,17.6,1.9,3.6,(69,109,68))
            t.rect(x+1,15,1,4,(182,218,105));t.line(x+1,22,15,23,trim,.7)
    elif kind=='leech':
        for x in (11,16,20):t.line(x,14,x-1,22,trim,1.2);t.rect(x-1,17,2,1,shade(trim,22))
    else:
        t.line(12,14,12,22,trim,.85);t.line(19,15,18,21,shade(col,27),.9)
        t.poly([(12,19),(16,18),(18,19),(17,22),(13,22)],shade(col,-27))
        t.rect(13,19,3,1,shade(col,34));t.rect(20,15,2,2,shade(col,-27))
    # Deliberate eye anchors remain identical to the night-eye system.
    l,r,row=(11,19,8) if kind in ('tank','boss','husk') else (12,18,9) if kind=='armored' else (13,17,7 if kind=='screamer' else 8)
    hx0,hx1=(8,24) if broad else (10,22)
    t.poly([(hx0+2,2),(hx1-2,2),(hx1,5),(hx1,11),(hx1-3,14),(hx0+3,14),(hx0,11),(hx0,5)],INK)
    t.poly([(hx0+3,3),(hx1-3,3),(hx1-1,5),(hx1-1,10),(hx1-4,13),(hx0+4,13),(hx0+1,10),(hx0+1,5)],skin)
    t.poly([(hx0+2,5),(hx0+4,4),(16,4),(15,7),(hx0+2,10)],shade(skin,29))
    t.poly([(19,5),(hx1-1,5),(hx1-1,10),(hx1-4,13),(17,12)],shade(skin,-25))
    if player:
        t.poly([(10,5),(11,2),(14,1),(19,1),(22,3),(23,6),(22,8),(10,8)],INK)
        t.poly([(11,5),(12,3),(15,2),(19,2),(21,4),(22,6),(11,6)],(79,106,107))
        t.line(13,3,19,3,(159,178,162),.9);t.rect(11,6,11,1,(128,152,147));t.rect(12,7,9,1,(34,45,49))
        if back:t.rect(12,7,8,5,(52,72,73));t.rect(14,9,4,2,(102,121,114))
        elif side:t.rect(11 if flip else 19,8,2,1,INK);t.rect(12 if flip else 19,10,2,1,shade(skin,30));t.rect(15,11,3,1,shade(skin,-39))
        else:t.rect(13,8,2,1,INK);t.rect(17,8,2,1,INK);t.rect(15,9,2,1,shade(skin,22));t.rect(14,11,4,1,shade(skin,-42))
    else:
        if kind=='armored':
            plate(t,8,2,16,8,(89,127,143));t.rect(11,7,10,5,(38,61,68));t.rect(11,7,8,1,(158,199,207))
        else:
            t.rect(hx0+3,3,hx1-hx0-6,1,shade(skin,-29));t.rect(hx0+1,6,2,4,shade(skin,-38))
        eye=(255,152,91)
        for x in (l,r):
            t.rect(x-1,row-1,3 if kind!='armored' else 4,3,shade(skin,-65));t.rect(x,row,3 if kind=='armored' else 2,2 if kind in ('screamer','armored') else 1,eye)
        t.rect(14,11,4,1,shade(skin,-65));t.rect(15,11,1,1,(185,188,142))
        if kind=='screamer':t.oval(16,11.3,2.2,2,INK);t.rect(14.8,10.3,2.3,.6,(196,184,142))
    if player and side:
        # Visible hand/shoulder facing the correct aim direction, separate gun quad.
        x=8 if flip else 20;t.line(x,15,x+( -2 if flip else 3),18,shade(col,29),2);t.rect(x-1 if flip else x+2,18,2,3,skin)
    return t.bytes()

def crawler():
    t=Canvas();c=(72,103,76);skin=(143,167,103)
    t.poly([(3,14),(9,12),(16,15),(21,8),(28,9),(30,14),(28,20),(23,21),(19,20),(14,24),(5,25),(2,22)],INK)
    t.poly([(4,15),(9,14),(16,17),(18,20),(13,22),(5,23)],c)
    t.poly([(7,15),(10,15),(15,18),(13,20),(7,19)],shade(c,38))
    t.poly([(14,16),(19,13),(22,16),(20,19),(16,20)],shade(c,16))
    t.poly([(20,10),(26,10),(28,12),(28,17),(25,19),(20,18),(18,15)],skin)
    t.rect(19,13,2,2,(255,159,92));t.rect(24,13,2,2,(255,159,92));t.rect(22,17,4,1,shade(skin,-70))
    for x,y in ((4,23),(15,22),(24,21)):t.rect(x,y,4,3,INK);t.rect(x,y,3,1,shade(c,16))
    return t.bytes()

# Foxyplays610's first hand-drawn Walker (assets/user_sprites/walker_original.png).
# Reinterpreted at the existing 32px scale and overhead three-quarter angle.
# Keep the cream top, green skin, rose hair accent, blue-green pants, black
# shoes and signature reaching pose. Eye pixels match the runtime night anchors.
def player_designed_walker(frame=0):
    t=Canvas()
    step=(0,1,-1)[frame]
    green=(115,173,65);cream=(188,174,149);denim=(39,111,127)
    pink=(205,144,177);eye=(237,99,78)
    # Slender alternating legs; preserve the blue trousers from the drawing.
    for x,dy,dx in ((11,-step,-step),(17,step,step)):
        ankle=28+dy
        t.poly([(x,21),(x+5,21),(x+4+dx,ankle+1),(x-1+dx,ankle+1)],INK)
        t.poly([(x+.8,22),(x+4,22),(x+3.3+dx,ankle),(x+dx,ankle)],denim)
        t.line(x+1,23,x+1+dx,ankle-.3,shade(denim,30),1)
        t.poly([(x-1+dx,ankle),(x+4+dx,ankle),(x+5+dx,ankle+2),(x+5+dx,ankle+3),(x-1+dx,ankle+3)],INK)
        t.rect(x+dx,ankle+1,4,1,(57,65,70))
    # Loose, faded cream shirt, small shoulders and a tucked hem.
    t.poly([(11,12),(14,11),(19,11),(22,13),(23,17),(21,20),(20,23),(12,23),(10,20),(9,17)],INK)
    t.poly([(12,13),(15,12),(19,12),(21,14),(22,17),(20,20),(19,22),(13,22),(11,20),(10,17)],cream)
    t.poly([(12,14),(15,13),(15,17),(13,21),(12,20),(11,17)],shade(cream,29))
    t.poly([(19,13),(21,14),(22,17),(20,20),(19,22),(17,22),(18,18)],shade(cream,-43))
    t.line(13,21,19,21,shade(cream,-26),.8)
    t.line(16,17,14,19,shade(cream,-23),.9)
    t.rect(12,22,8,1,shade(denim,-22))
    # Reach toward the camera: green hands in front of the shoulders,
    # staggered rather than simply dangling at each side.
    for side,dy in ((-1,step*.7),(1,-step*.7)):
        sx=11 if side<0 else 21
        ex=8 if side<0 else 24
        sy=14;ey=18+dy
        t.line(sx,sy,ex,ey,INK,5.5)
        t.line(sx,sy+.5,ex,ey,shade(cream,-17 if side>0 else 11),3.6)
        t.line(ex,ey-1,ex-side*1.5,ey+4,INK,5.5)
        t.line(ex,ey-.5,ex-side*1.5,ey+3.5,green,3.7)
        t.line(ex-.7,ey+.2,ex-side*1.5-.7,ey+2.8,shade(green,30),1)
        t.rect(ex-side*1.5-1.6,ey+2.8,3,1.5,shade(green,-24))
    # Lopsided head, pink crown, green skin and red eyes from the drawing.
    t.poly([(12,2),(18,2),(21,4),(22,7),(21,11),(19,14),(13,14),(10,11),(10,5)],INK)
    t.poly([(12,3),(18,3),(20,4),(21,7),(20,11),(18,13),(13,13),(11,10),(11,5)],green)
    t.poly([(12,4),(15,4),(15,7),(13,10),(12,10),(11,8)],shade(green,31))
    t.poly([(19,5),(20,6),(21,8),(20,11),(18,13),(16,12),(18,9)],shade(green,-35))
    t.poly([(12,3),(14,2),(18,3),(18,5),(16,6),(14,5),(12,5)],pink)
    t.rect(13,3,3,1,shade(pink,35));t.rect(16,4,2,1,shade(pink,-30))
    for x in (13,17):
        t.rect(x-1,7,3,3,shade(green,-67));t.rect(x,8,2,1,eye)
    t.rect(15,9,1,2,shade(green,24))
    t.rect(14,11,4,1,INK);t.rect(15,11,1,1,shade(cream,18))
    return t.bytes()

# Creator's second sprite: a round green Spitter, turquoise trousers,
# a brown belt and brass buckle. Attack poses share the normal 32px anchor.
def player_designed_spitter(frame=0,pose=0):
    t=Canvas()
    green=(115,173,65);teal=(64,181,181);pink=(205,144,177)
    eye=(237,99,78);dark=(25,34,35);step=(0,1,-1)[frame] if pose==0 else 0
    for x,dy,dx in ((11,-step,-step),(17,step,step)):
        ankle=28+dy
        t.poly([(x,23),(x+5,23),(x+4+dx,ankle+1),(x-1+dx,ankle+1)],INK)
        t.poly([(x+1,24),(x+4,24),(x+3+dx,ankle),(x+dx,ankle)],teal)
        t.line(x+1,25,x+1+dx,ankle-.2,shade(teal,-35),1)
        t.rect(x-1+dx,ankle,6,3,INK);t.rect(x+dx,ankle+1,4,1,(59,67,71))
    # The torso expands/contracts in place without changing collision.
    rx=(7.8,10.3,5.6,6.6)[pose]
    t.oval(16,18.8,rx+1,7,INK)
    t.oval(16,18.8,rx,6.1,shade(green,-17))
    t.oval(15,18.2,rx*.82,5.5,green)
    t.oval(14,17,rx*.57,3.2,shade(green,20))
    t.line(16+rx*.65,16.4,16+rx*.47,21.6,shade(green,-42),1.3)
    t.rect(11,23,10,2,(88,63,27))
    t.rect(15,23,3,2,(218,169,65));t.rect(16,23,1,1,(255,224,126))
    # Thin arms against the round body; shoulders remain narrower than a Tank.
    for x,side,dy in ((9,-1,-step*.7),(23,1,step*.7)):
        hx=x+side*(1 if pose==1 else 0)
        t.line(x,13,hx,20+dy,INK,5)
        t.line(x,13.5,hx,19.7+dy,shade(green,4 if side<0 else -21),3)
        t.oval(hx,21+dy,2.4,2.6,INK)
        t.oval(hx,21+dy,1.5,1.6,green)
    # Tilt the head toward the sky for each charge pose.
    lift=2 if pose==3 else 1 if pose else 0
    def poly(points,c):t.poly([(x,y-lift) for x,y in points],c)
    def rect(x,y,w,h,c):t.rect(x,y-lift,w,h,c)
    poly([(12,3),(19,3),(22,6),(22,11),(20,14),(12,14),(10,11),(10,6)],INK)
    poly([(12,4),(19,4),(21,6),(21,11),(19,13),(13,13),(11,10),(11,6)],green)
    poly([(12,4),(15,4),(17,6),(16,7),(13,6),(12,7)],pink)
    rect(12,4,3,1,shade(pink,30));rect(20,6,1,5,shade(green,-32))
    for x in (13,17):
        rect(x-1,7,3,3,shade(green,-65));rect(x,8,2,1,eye)
    rect(15,9,1,1,shade(green,23))
    # A simple dark cartoon mouth, wider on release. No injury details.
    if pose:
        rect(13,10,6,3,dark);rect(15,12,2,1,(139,225,103))
        if pose==3:rect(14,11,4,2,(173,240,118))
    else:
        rect(13,11,6,2,dark);rect(14,11,3,1,(184,203,153))
    return t.bytes()

def spitter_attack_cells():
    return [player_designed_spitter(0,p) for p in (1,2,3)]

def spitter_attack_xy(grade,pose):
    # 4 unused pickup cells + 8 unused cells next to larger cast poses.
    i=(pose-1)*4+grade
    return ((i+4)*32,160) if i<4 else ((4+(i-4)%4)*32,192+((i-4)//4)*32)

# Foxyplays610's original James (assets/user_sprites/player_original.png).
# Adapt the reference's white buttoned shirt, gray pack, blue trousers, brown
# hair and boots to four directions with the existing 32px cell anchor.
def player_designed_james(frame=0,dir=0):
    t=Canvas()
    step=(0,1,-1)[frame]
    white=(244,242,229);shade_white=(182,182,187);highlight=(255,255,244)
    skin=(255,222,167);skin_shadow=(207,162,111)
    hair=(87,67,45);hair_light=(133,99,62);hair_shadow=(61,46,35)
    navy=(30,59,105);navy_light=(55,85,133);navy_shadow=(23,43,78)
    leather=(106,66,29);boot_light=(149,100,45)
    pack=(75,67,60);pack_light=(129,118,106);pack_shadow=(48,45,44)
    eye=(46,98,176)
    side=dir in (1,3);back=dir==2
    # Legs and low brown boots -- the steps alternate without moving the cell.
    for x,dy,dx in ((11,-step,-step),(17,step,step)):
        ankle=28+dy
        t.poly([(x,21),(x+5,21),(x+4+dx,ankle+1),(x-1+dx,ankle+1)],INK)
        t.poly([(x+.7,22),(x+4,22),(x+3.4+dx,ankle),(x+dx,ankle)],navy)
        t.line(x+1,23,x+1+dx,ankle-.3,navy_light,1)
        toe=1 if side else 0
        t.poly([(x-1+dx,ankle),(x+4+dx,ankle),(x+5+dx+toe,ankle+2),(x+5+dx+toe,ankle+3),(x-1+dx,ankle+3)],INK)
        t.rect(x+dx,ankle+.5,4+toe,1.6,leather)
        t.rect(x+dx,ankle+.6,3,1,boot_light)
    # Reference's dark shoulder pack peeks behind the shirt at the left.
    if side:
        t.poly([(7,11),(12,10),(14,13),(13,21),(9,23),(5,20),(4,15)],INK)
        t.poly([(7,12),(12,11),(13,14),(12,21),(8,22),(6,19),(5,15)],pack)
        t.poly([(7,13),(9,12),(10,16),(8,19),(6,18)],pack_light)
        t.rect(6,20,5,1,pack_shadow)
    elif not back:
        t.poly([(7,12),(11,11),(13,14),(11,22),(7,22),(5,19),(5,15)],INK)
        t.poly([(7,13),(10,12),(12,15),(10,21),(7,21),(6,18),(6,15)],pack)
        t.rect(7,14,2,5,pack_light)
    # Tailored white shirt; dark belt and blue pants match the source's colors.
    t.poly([(12,11),(20,11),(24,13),(25,18),(23,21),(22,24),(10,24),(9,21),(8,17),(9,13)],INK)
    t.poly([(12,12),(20,12),(23,14),(24,18),(22,21),(21,23),(11,23),(10,20),(9,17),(10,14)],white)
    t.poly([(12,13),(15,13),(14,19),(12,22),(11,21),(10,17)],highlight)
    t.poly([(20,13),(23,14),(24,18),(22,21),(21,23),(18,23),(20,18)],shade_white)
    t.rect(11,22,10,2,leather);t.rect(15,22,3,2,(161,126,59));t.rect(16,22,1,1,(222,185,99))
    # White sleeves and visible hands; slight opposing arm swing.
    if side:
        t.line(19,14,23,18+step,INK,5.2)
        t.line(19,14,23,18+step,shade_white,3.4)
        t.line(23,18+step,24,20+step,skin_shadow,3.1)
        t.rect(23,19+step,2,2,skin)
        t.line(11,14,10,18-step,INK,4.5)
        t.line(11,14,10,18-step,white,2.8)
        t.rect(9,18-step,2,3,skin)
    else:
        for x,outer,dy in ((11,7,-step),(21,25,step)):
            t.line(x,14,outer,19+dy,INK,5.1)
            t.line(x,14,outer,19+dy,white if outer<16 else shade_white,3.5)
            t.line(outer,19+dy,outer,21+dy,skin_shadow,3.2)
            t.rect(outer-1,19+dy,2,2,skin)
    if back:
        # The gray pack is fully visible from the rear.
        t.poly([(12,12),(20,12),(23,15),(23,21),(21,23),(11,23),(9,20),(9,15)],INK)
        t.poly([(12,13),(20,13),(22,15),(22,20),(20,22),(12,22),(10,20),(10,15)],pack)
        t.poly([(12,14),(18,14),(19,16),(18,19),(12,19),(11,17)],pack_light)
        t.rect(12,19,8,2,pack_shadow);t.rect(15,19,3,1,(170,145,99))
        t.line(11,13,10,19,shade_white,1)
        t.line(21,13,22,19,shade_white,1)
    else:
        # Dark buttons and folded white collar visible in the drawing.
        t.poly([(13,12),(16,14),(15,16),(12,13)],shade_white)
        t.poly([(19,12),(16,14),(17,16),(20,13)],highlight)
        bx=18 if side else 15
        for yy in (15,18,21):t.rect(bx,yy,1,1,(58,54,51))
        if side:t.line(12,12,13,20,pack_shadow,1.6)
        else:t.line(10,13,12,21,pack_shadow,1.3)
    # Brown side-swept hair and blue eyes. Rear view has only hair/neck.
    hx=17 if side else 16
    t.poly([(hx-5,2),(hx+3,2),(hx+6,5),(hx+6,9),(hx+3,12),(hx-3,12),(hx-6,9),(hx-6,5)],INK)
    t.poly([(hx-4,3),(hx+3,3),(hx+5,5),(hx+5,9),(hx+2,11),(hx-3,11),(hx-5,9),(hx-5,5)],skin)
    t.poly([(hx-4,3),(hx+3,3),(hx+5,5),(hx+5,6),(hx+2,5),(hx-1,7),(hx-4,8),(hx-5,6)],hair)
    t.line(hx-3,3.5,hx+2,3.5,hair_light,.9)
    t.poly([(hx-5,5),(hx-2,5),(hx-3,8),(hx-4,9),(hx-5,8)],hair_shadow)
    if back:
        t.poly([(hx-5,4),(hx+3,3),(hx+5,5),(hx+5,9),(hx+2,11),(hx-3,11),(hx-5,9)],hair)
        t.line(hx-3,4,hx+2,4,hair_light,1)
        t.rect(hx-2,10,4,2,skin_shadow)
    elif side:
        t.rect(hx+2,6,2,2,eye);t.rect(hx+3,6,1,1,(127,184,235))
        t.rect(hx+4,8,1,1,skin_shadow);t.rect(hx+1,10,3,1,(78,58,46))
        t.rect(hx-3,8,1,2,skin_shadow)
    else:
        for x in (hx-3,hx+2):
            t.rect(x,7,2,1,eye);t.rect(x,7,1,1,(127,184,235))
        t.rect(hx,8,1,2,skin_shadow);t.rect(hx-1,10,3,1,(78,58,46))
    # Left-facing art is an exact mirror of the right-facing pose.
    if dir==1:
        return bytes(v for y in range(32) for x in reversed(range(32)) for v in t.a[y*32+x])
    return t.bytes()

def base_actor(i,historical=False):
    if 41<=i<=43 and not historical:return player_designed_walker(i-41)
    if 50<=i<=52 and not historical:return player_designed_spitter(i-50)
    if 29<=i<=40:return humanoid('player',(i-29)%3,(i-29)//3) if historical else player_designed_james((i-29)%3,(i-29)//3)
    if 41<=i<=55:return humanoid(('walker','runner','tank','spitter','boss')[(i-41)//3],(i-41)%3)
    if i==56:return crawler()
    if i==57:return humanoid('screamer')
    if i==58:return humanoid('armored')
    return None

def robe(rank,n=32,hood=True,kneel=False,kind='cult'):
    t=Canvas(n)
    purples=[(92,54,129),(107,64,153),(118,53,132),(76,47,113),(130,66,162)]
    trims=[(153,108,185),(186,203,218),(214,87,103),(221,168,78),(248,205,115)]
    c=purples[rank] if kind=='cult' else (225,224,212) if kind=='josh' else (69,35,103)
    trim=trims[rank] if kind=='cult' else (120,62,159) if kind=='josh' else (188,91,244)
    off=4 if kneel else 0
    # Tailored silhouette, pleated fabric, metal embroidery, hood shadows.
    def poly(p,col):t.poly([(x,y+off) for x,y in p],col)
    def rect(x,y,w,h,col):t.rect(x,y+off,w,h,col)
    def line(x,y,X,Y,col,w=1):t.line(x,y+off,X,Y+off,col,w)
    poly([(12,2),(20,2),(24,6),(25,13),(23,15),(25,17),(28,24),(29,27-off),(3,27-off),(4,23),(7,16),(6,13),(7,7)],INK)
    poly([(12,3),(19,3),(23,7),(24,13),(21,15),(24,18),(27,25-off),(26,26-off),(6,26-off),(7,22),(9,16),(8,13),(9,7)],c)
    poly([(12,3),(16,3),(12,8),(10,13),(12,16),(10,23-off),(7,25-off),(7,21),(9,14),(8,10)],shade(c,32))
    poly([(20,4),(23,8),(24,13),(21,15),(24,20),(26,25-off),(20,25-off),(19,18)],shade(c,-35))
    for x in (10,14,18,22):
        line(x,16,x-1 if x<16 else x+1,25-off,shade(c,-28),1)
        line(x+.7,17,x if x<16 else x+2,24-off,shade(c,21),.6)
    poly([(9,15),(12,14),(13,18),(10,21),(7,20),(7,17)],shade(c,-21))
    poly([(23,15),(20,14),(19,18),(22,21),(25,20),(25,17)],shade(c,-25))
    for x in (8,22):rect(x,19,3,1,trim)
    line(12,14,13,24-off,trim,2);line(20,14,19,24-off,trim,2)
    line(14,15,15,24-off,BRASS if kind!='cult' else shade(trim,20),.7);line(18,15,17,24-off,BRASS if kind!='cult' else shade(trim,20),.7)
    rect(7,25-off,18,1.3,trim);rect(8,24-off,16,.5,shade(trim,35))
    if hood:
        poly([(12,4),(19,4),(22,7),(22,12),(20,15),(12,15),(10,12),(10,8)],shade(c,-44))
        poly([(13,6),(19,6),(21,8),(21,12),(19,14),(13,14),(11,12),(11,8)],(28,22,38))
        line(11,7,13,5,shade(c,37),.8);line(13,5,20,5,shade(c,22),.8)
        for x in (13,17):rect(x,8,2,1,(255,151,93) if kind=='cult' else (152,143,163))
    else:
        poly([(11,4),(13,2),(19,2),(21,4),(21,11),(18,14),(14,14),(11,11)],INK)
        poly([(12,5),(20,5),(20,10),(18,13),(14,13),(12,10)],(225,182,147))
        poly([(12,5),(12,3),(14,2),(17,3),(19,2),(21,4),(20,6),(17,5),(15,6),(13,5)],(91,58,38))
        for x,y in [(12,3),(15,2),(18,3),(20,4)]:rect(x,y,1.5,.9,(147,100,64))
        rect(12,8,3,1.8,(42,37,48));rect(17,8,3,1.8,(42,37,48));rect(15,8.4,2,.5,(42,37,48))
        rect(13,8.3,1,.65,(208,225,221));rect(18,8.3,1,.65,(208,225,221));rect(15,11,2,.6,(146,94,75))
    if rank>=2 or kind!='cult':
        poly([(15,15),(17,15),(18,16),(16,18),(14,16)],BRASS);rect(15.4,15.7,1.2,1.2,(255,225,145))
    if rank>=3:
        for x in (7,21):rect(x,14,4,2,trim);rect(x+.5,14,3,.6,shade(trim,35))
    if rank==4 or kind=='ascended':
        for x,y in [(10,3),(15,0),(21,3)]:
            poly([(x-1,y+5),(x,y),(x+2,y+4),(x+2,y+6)],BRASS if kind=='cult' else (196,102,244))
        if kind=='ascended':
            for x in (13,17):rect(x,8,2,1,(255,224,125))
            for x in (4,26):poly([(x-2,15),(x+1,8),(x+2,17),(x,21)],(156,80,222))
    if kneel:
        t.poly([(7,22),(14,22),(15,27),(11,30),(7,29)],INK);t.poly([(8,23),(13,23),(13,27),(10,28),(8,27)],shade(c,-20))
        t.poly([(16,23),(21,22),(24,25),(24,29),(18,29),(17,27)],shade(c,15))
    return t.bytes()

def civilian(kind,n=64,kneel=False):
    t=Canvas(n);skin=(222,179,147)
    hair=(199,101,158) if kind=='partner' else (98,74,55)
    c=(42,44,59) if kind=='partner' else (100,119,104)
    boot(t,10,24,0,(65,61,63));boot(t,18,24,0,(65,61,63))
    t.poly([(9,12),(13,11),(19,11),(24,13),(26,19),(22,21),(24,25),(8,25),(10,21),(6,19)],INK)
    t.poly([(10,13),(14,12),(18,12),(23,14),(24,19),(21,20),(22,24),(10,24),(11,20),(8,19)],c)
    t.line(11,13,10,20,shade(c,35),1.2);t.line(21,15,22,23,shade(c,-25),1.3)
    if kind=='partner':
        t.poly([(12,14),(20,14),(19,19),(21,23),(11,23),(13,19)],(237,232,221));t.rect(11,23,10,1,(182,185,190))
        t.poly([(13,12),(16,14),(19,12),(19,15),(16,16),(13,15)],(234,227,217));t.rect(15,14,2,1,(139,64,122))
    else:
        plate(t,11,15,4,4,(81,94,83));plate(t,17,15,4,4,(81,94,83));t.line(15,13,15,23,(151,156,132),.8);t.rect(9,23,11,1,(74,84,75))
    for x in (7,22):t.rect(x,19,3,3,skin);t.rect(x,19,3,1,shade(c,32))
    t.poly([(11,3),(14,1),(18,1),(21,3),(23,8),(22,13),(19,14),(13,14),(10,11),(10,6)],INK)
    t.poly([(12,4),(20,4),(21,7),(20,11),(18,13),(14,13),(12,11),(11,7)],skin)
    t.poly([(11,6),(11,3),(14,2),(19,2),(21,4),(22,8),(20,8),(18,5),(15,5),(13,7)],hair)
    if kind=='partner':
        t.poly([(11,5),(13,6),(12,14),(10,14),(9,10)],hair);t.poly([(20,5),(22,6),(23,11),(21,14),(20,12)],shade(hair,-28))
        t.rect(13,2,6,1,(244,232,223));t.rect(14,1.4,4,1,(245,235,221));t.line(12,4,17,3,shade(hair,42),.8)
    else:t.rect(13,10,6,2,shade(hair,-15));t.rect(14,10,4,.7,shade(hair,24));t.rect(12,3,5,1,shade(hair,45))
    for x in (13,17):t.rect(x,8,1.5,.8,INK)
    t.rect(15,10,2,.6,shade(skin,-40))
    return t.bytes()

def material_finish(pixels,n=32,seed=0,actor=False):
    """Edge bevels and small material highlights, confined to existing opaque
    pixels (keeps animation, transparent outlines, and weapon pivots intact)."""
    a=[tuple(pixels[i:i+4]) for i in range(0,len(pixels),4)];out=a[:]
    def get(x,y):return a[y*n+x] if 0<=x<n and 0<=y<n else (0,0,0,0)
    def lum(p):return (p[0]*3+p[1]*6+p[2])/10
    for y in range(n):
      for x in range(n):
        i=y*n+x;p=a[i]
        if p[3]<160:continue
        v=lum(p);u,l,d,r=get(x,y-1),get(x-1,y),get(x,y+1),get(x+1,y)
        # Keep eye/emissive pixels and dark contours unchanged.
        if v<34 or (p[0]>200 and p[0]>p[1]*1.35):continue
        delta=0
        if u[3]>160 and abs(v-lum(u))>18 and v>lum(u):delta+=12
        if l[3]>160 and abs(v-lum(l))>20 and v>lum(l):delta+=7
        if d[3]>160 and lum(d)>v+20:delta-=9
        if r[3]>160 and lum(r)>v+20:delta-=5
        if all(q[3]>160 and abs(v-lum(q))<8 for q in (u,l,d,r)):
            # Sparse 2-pixel clusters instead of noisy single-pixel dithering.
            k=(x//2*31+y//2*19+seed*17)%13
            delta += 10 if k==0 else -8 if k==5 else 0
        if delta:out[i]=shade(p,delta)+(p[3],)
    return bytes(v for p in out for v in p)

def fallen_cultist():
    t=Canvas(64);dark=(38,28,50);cloth=(102,58,132);trim=(182,116,143)
    t.oval(16,20,13,8,(35,29,47,150))
    t.poly([(3,14),(7,10),(12,10),(15,13),(21,12),(29,15),(30,22),(24,24),(15,22),(11,24),(6,22),(3,19)],dark)
    t.poly([(12,14),(20,13),(28,16),(28,21),(23,23),(16,21),(12,22)],cloth)
    t.poly([(15,15),(21,14),(27,17),(22,19),(15,18)],(132,78,160))
    t.poly([(16,19),(22,19),(28,21),(23,23),(16,21)],(68,38,98))
    t.oval(8,16,5,5,dark);t.oval(8,15,4,4,(112,68,143))
    t.line(13,14,13,21,trim,1.3);t.line(26,16,26,22,trim,1.1)
    t.line(15,17,22,16,(155,95,174),.7)
    return t.bytes()

def altar_scott(n=64):
    # Original clothed civilian sprite in an overhead horizontal pose.
    # A simple muted cloth band conveys captivity without injury detail.
    raw=civilian('scott',n);t=Canvas(n)
    for y in range(n):
        for x in range(n):
            q=((n-1-x)*n+y)*4
            t.p(x,y,tuple(raw[q:q+4]))
    t.rect(15,9,2.0,14,(95,76,57))
    t.rect(15.4,9,1.0,14,(167,139,91))
    return t.bytes()

def dungeon_cells():
    # IDs match old actor numbers plus kneeling and revealed variants.
    return [robe(0,64,True,False,'josh'),robe(0,64,False,False,'josh'),
            robe(2,64,True,False,'cult'),civilian('partner'),civilian('scott'),
            robe(4,64,True,False,'ascended'),robe(0,64,False,True,'josh'),
            robe(2,64,True,True,'cult'),fallen_cultist(),altar_scott()]

# The 12 collectible icons keep the game's established color/key mapping.
PICKUP_COLORS=((255,160,0),(0,220,255),(255,60,200),(90,140,255),(120,255,120),(255,255,255),(170,230,255),(255,220,60),(255,110,30),(190,190,205),(190,120,255),(255,80,80))
def pickup_icon(i):
    t=Canvas();c=PICKUP_COLORS[i]
    plate(t,3,3,26,26,(42,51,65))
    plate(t,5,5,22,22,shade(c,-84));t.rect(8,7,16,1,c)
    t.rect(7,24,18,1,shade(c,-15))
    t.rect(6,6,2,2,(236,237,218));t.rect(24,24,2,2,shade(c,32))
    p=shade(c,12);dark=(34,41,52)
    if i==0:
        for dx in (-6,0,6):t.line(16,22,16+dx,11,p,3)
    elif i==1:
        t.poly([(17,8),(10,18),(15,18),(12,25),(23,14),(17,14),(20,8)],p)
    elif i==2:
        t.oval(16,18,7,7,p);t.line(18,11,21,8,p,2);t.rect(23,7,2,2,(255,230,148))
    elif i==3:
        t.poly([(8,9),(16,7),(24,9),(23,18),(16,25),(9,18)],p);t.poly([(11,11),(16,10),(20,11),(20,17),(16,21),(12,17)],dark)
    elif i==4:
        t.poly([(9,13),(15,7),(21,13),(17,14),(17,19),(22,19),(23,23),(11,24),(10,20),(13,18),(13,13)],p)
    elif i==5:
        t.line(9,22,23,9,p,3);t.line(23,9,23,16,p,2);t.line(23,9,16,9,p,2)
    elif i==6:
        for a in range(0,360,60):
            q=a*math.pi/180;t.line(16,16,16+math.cos(q)*9,16+math.sin(q)*9,p,2)
        t.oval(16,16,3,3,p)
    elif i==7:
        t.line(9,10,16,10,p,2);t.line(16,10,16,15,p,2);t.line(16,15,9,15,p,2);t.line(9,15,9,22,p,2);t.line(9,22,16,22,p,2);t.line(19,14,24,21,p,2);t.line(24,14,19,21,p,2)
    elif i==8:
        t.poly([(16,7),(19,13),(22,11),(25,18),(22,24),(16,26),(10,23),(8,18),(12,12),(13,18)],p);t.poly([(16,15),(19,20),(17,24),(13,23),(13,20)],(255,229,136))
    elif i==9:
        t.line(10,22,23,9,p,3);t.line(10,17,15,22,p,2)
    elif i==10:
        t.oval(16,16,9,9,p);t.oval(16,16,7,7,dark);t.line(16,16,16,11,p,2);t.line(16,16,21,18,p,2)
    else:
        t.rect(13,8,6,16,p);t.rect(8,13,16,6,p);t.rect(14,9,2,14,(255,221,196))
    return t.bytes()

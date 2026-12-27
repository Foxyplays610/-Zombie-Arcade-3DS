/* Original editable weapon atlas and presentation-only animation.
 * Included by main.c after game types, math and lighting helpers. */
enum { WS_PISTOL,WS_SHOTGUN,WS_SMG,WS_PISTOL_SUP,WS_SHOTGUN_SUP,WS_SMG_SUP,
       WS_KNIFE,WS_SWORD,WS_MACE,WS_SHIELD,WS_FLASH,WS_PUFF,WS_COMBO,WS_BIG_FLASH,WS_SHOTGUN_FIRE,WS_SHOTGUN_FLASH };
static C3D_Tex weaponTexture;
// Store vertically mirrored cells explicitly. Avoid negative-sized GPU quads.
static Tex3DS_SubTexture weaponSub[2][4][16];
static bool weaponArtReady=false;
static bool initWeaponArt(void){
    Tex3DS_Texture sheet=Tex3DS_TextureImport(weaponTextureData,sizeof(weaponTextureData),&weaponTexture,NULL,false);
    if(!sheet)return false;
    const Tex3DS_SubTexture *whole=Tex3DS_GetSubTexture(sheet,0);
    if(!whole||whole->width!=512||whole->height!=256){Tex3DS_TextureFree(sheet);C3D_TexDelete(&weaponTexture);return false;}
    float du=whole->right-whole->left,dv=whole->bottom-whole->top;
    for(int flip=0;flip<2;flip++)for(int grade=0;grade<4;grade++)for(int i=0;i<16;i++){
        float ox=(float)(flip*8+(grade%2)*4+i%4)/16.0f;
        float oy=(float)((grade/2)*4+i/4)/8.0f;
        weaponSub[flip][grade][i]=(Tex3DS_SubTexture){.width=32,.height=32,.left=whole->left+du*ox,.right=whole->left+du*(ox+.0625f),.top=whole->top+dv*oy,.bottom=whole->top+dv*(oy+.125f)};
    }
    Tex3DS_TextureFree(sheet);C3D_TexSetFilter(&weaponTexture,GPU_NEAREST,GPU_NEAREST);C3D_TexSetWrap(&weaponTexture,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);
    return true;
}
static int gunSprite(int gun,bool suppressed){return gun+(suppressed?WS_PISTOL_SUP:WS_PISTOL);}
static int meleeSprite(Weapon w,bool icon){
    switch(w){case W_KNIFE:return WS_KNIFE;case W_SWORD:case W_EMBER:return WS_SWORD;case W_MACE:return WS_MACE;case W_SHIELD:return icon?WS_COMBO:WS_SWORD;default:return -1;}
}
static void weaponGradeDraw(int grade,int id,float x,float y,float depth,float angle,float scale,float pivotX,float pivotY,bool flip,float alpha){
    if(!weaponArtReady||id<0||id>=16||alpha<=0.0f)return;
    C2D_Image im={.tex=&weaponTexture,.subtex=&weaponSub[flip?1:0][fxGrade(grade)][id]};
    C2D_DrawParams p={{x,y,scale*32.0f,scale*32.0f},{pivotX*scale,(flip?32.0f-pivotY:pivotY)*scale},depth,angle};
    C2D_ImageTint tint;const C2D_ImageTint *tp=NULL;
    if(alpha<.999f){C2D_AlphaImageTint(&tint,alpha);tp=&tint;}
    C2D_DrawImage(im,&p,tp);
}
static void weaponWorldDraw(int id,float x,float y,float depth,float angle,float scale,float pivotX,bool flip,float alpha){
    if(id==WS_FLASH||id==WS_PUFF||id==WS_BIG_FLASH||id==WS_SHOTGUN_FLASH){
        weaponGradeDraw(0,id,x,y,depth,angle,scale,pivotX,16,flip,alpha);return;
    }
    if(alpha<.999f||fxGrade(lightA)==fxGrade(lightB)||lightMix<.01f||lightMix>.99f){
        weaponGradeDraw(lightMix<.5f?lightA:lightB,id,x,y,depth,angle,scale,pivotX,16,flip,alpha);return;
    }
    weaponGradeDraw(lightA,id,x,y,depth,angle,scale,pivotX,16,flip,1);
    weaponGradeDraw(lightB,id,x,y,depth+.0002f,angle,scale,pivotX,16,flip,lightMix);
}
typedef struct{float x,y,angle,scale,tipx,tipy,depth;} WeaponPose;
static WeaponPose gunPose(float bob){
    const float barrels[6]={26,30,28,31,32,32};
    const float scales[3]={.78f,.90f,.83f};
    float a=g.face;
    if(g.reloadT>0){float progress=1.0f-clampf(g.reloadT/GUNS[g.gun].reload,0,1);a+=sinf(progress*PI_F)*.62f;}
    float dx=cosf(a),dy=sinf(a),kick=clampf(g.gunKick/.105f,0,1)*(g.gun==G_SHOTGUN?3.2f:2.1f);
    float scale=scales[g.gun],reach=(barrels[gunSprite(g.gun,g.silencer)]-10.0f)*scale;
    float x=g.px+dx*(7-kick)-dy*2.0f,y=g.py+dy*(7-kick)+dx*2.0f-bob*.4f;
    // All facing directions share a visible foreground layer above the survivor.
    // This keeps long barrels and stocks visible on sideways/diagonal turns.
    return (WeaponPose){x,y,a,scale,x+dx*reach,y+dy*reach,.575f};
}
static void drawHeldWeapon(float bob){
    if(!weaponArtReady)return;
    bool swing=g.weapon!=W_NONE&&g.swingT>0;
    if(g.weapon==W_SHIELD){
        float a=swing?g.swingAngle:g.face,dx=cosf(a),dy=sinf(a);
        float x=g.px+dx*9+dy*7,y=g.py+dy*9-dx*7-bob*.4f;
        if(eggs.skin&&eggHas(&eggs,E_HERO)){
            u32 rim=eggColor(177,188,200),navy=eggColor(35,58,102),gold=eggColor(238,193,66);
            C2D_DrawTriangle(x-7,y-6,rim,x+7,y-6,rim,x,y+9,rim,.578f);
            C2D_DrawTriangle(x-5,y-5,navy,x+5,y-5,navy,x,y+6,navy,.579f);
            C2D_DrawTriangle(x,y-4,gold,x-3,y+2,gold,x+3,y+2,gold,.58f);
        }else weaponWorldDraw(WS_SHIELD,x,y,.578f,a,.58f,16,false,1);
    }
    if(swing){
        const float p=clampf(1.0f-g.swingT/SWING_TIME,0,1);
        float arc=WEAPONS[g.weapon].half,scale=g.weapon==W_KNIFE?.83f:g.weapon==W_MACE?1.0f:1.05f;
        float a=g.swingAngle-arc+2*arc*p;
        if(g.weapon==W_EMBER||(g.weapon==W_SHIELD&&eggs.skin&&eggHas(&eggs,E_HERO))){
            float dx=cosf(a),dy=sinf(a),x=g.px+dx*7,y=g.py+dy*7-bob*.4f;
            if(g.weapon==W_EMBER){
                C2D_DrawLine(x,y,eggColor(97,62,43),x+dx*23,y+dy*23,eggColor(97,62,43),3,.58f);
                C2D_DrawLine(x+dx*23,y+dy*23,eggColor(255,165,66),x+dx*25-dy*10,y+dy*25+dx*10,eggColor(255,212,105),4,.581f);
                C2D_DrawLine(x+dx*25-dy*10,y+dy*25+dx*10,eggColor(255,162,65),x+dx*19-dy*13,y+dy*19+dx*13,eggColor(255,112,49),2,.582f);
            }else{
                C2D_DrawLine(x,y,eggColor(140,106,183),x+dx*7,y+dy*7,eggColor(140,106,183),4,.58f);
                C2D_DrawLine(x+dx*7-dy*5,y+dy*7+dx*5,eggColor(140,106,183),x+dx*7+dy*5,y+dy*7-dx*5,eggColor(140,106,183),2,.581f);
                C2D_DrawLine(x+dx*8,y+dy*8,eggColor(201,223,232),x+dx*28,y+dy*28,eggColor(220,238,245),4,.582f);
                C2D_DrawCircleSolid(x+dx*5,y+dy*5,.583f,2,eggColor(71,199,173));
            }return;
        }
        for(int i=2;i>=1;i--){
            float tp=p-i*.13f;if(tp<0)continue;
            float ta=g.swingAngle-arc+2*arc*tp;
            weaponWorldDraw(meleeSprite(g.weapon,false),g.px+cosf(ta)*8,g.py+sinf(ta)*8-bob*.4f,.565f+i*.0003f,ta,scale,10,cosf(ta)<0,.16f/i);
        }
        weaponWorldDraw(meleeSprite(g.weapon,false),g.px+cosf(a)*8,g.py+sinf(a)*8-bob*.4f,.580f,a,scale,10,cosf(a)<0,1);
        return;
    }
    if(g.gun==G_RIFT){drawRiftWeapon(g.px+cosf(g.face)*9,g.py+sinf(g.face)*9-bob*.4f,g.face,.58f);return;}
    WeaponPose p=gunPose(bob);
    // Keep the same visibility guard for both the firing pose and its flash.
    // This is presentation only: the simulation's shot event and collider
    // positions, timing and suppressed variants are unchanged.
    bool flashVisible=g.muzzleT>0&&g.reloadT<=0&&!bulletHitsWall(g.px,g.py,p.tipx,p.tipy);
    bool customFire=flashVisible&&!g.silencer&&g.gun==G_SHOTGUN;
    bool flip=cosf(p.angle)<0;
    int heldSprite=customFire?WS_SHOTGUN_FIRE:gunSprite(g.gun,g.silencer);
    weaponWorldDraw(heldSprite,p.x,p.y,p.depth,p.angle,p.scale,10,flip,1);
    if(flashVisible){
        float dx=cosf(p.angle),dy=sinf(p.angle);
        int id=customFire?WS_SHOTGUN_FLASH:g.silencer?WS_PUFF:WS_FLASH;
        float scale=customFire?p.scale:g.silencer?.43f:.57f;
        float alpha=clampf(g.muzzleT/(g.silencer?.055f:.045f),0,1);
        float offset=customFire?0:3;
        weaponWorldDraw(id,p.tipx+dx*offset,p.tipy+dy*offset,.59f,p.angle,scale,16,customFire&&flip,alpha);
    }
}

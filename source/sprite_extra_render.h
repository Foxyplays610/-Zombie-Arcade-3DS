/* Shared, static sprite atlas. One quad per cast actor or pickup; the
 * larger cinematic cells replace the old multi-rectangle renderer. */
static C3D_Tex spriteExtraTexture;
static Tex3DS_SubTexture spriteCastSub[10],spritePickupSub[12],spitterAttackSub[3][4];
static bool spriteExtraReady=false;
static bool initSpriteExtra(void){
    Tex3DS_Texture sheet=Tex3DS_TextureImport(spriteExtraTextureData,sizeof(spriteExtraTextureData),&spriteExtraTexture,NULL,false);
    if(!sheet)return false;
    const Tex3DS_SubTexture *whole=Tex3DS_GetSubTexture(sheet,0);
    if(!whole||whole->width!=256||whole->height!=256){Tex3DS_TextureFree(sheet);C3D_TexDelete(&spriteExtraTexture);return false;}
    float du=whole->right-whole->left,dv=whole->bottom-whole->top;
    for(int i=0;i<10;i++){
        float x=(i%4)*.25f,y=i<8?(i/4)*.25f:.75f;
        spriteCastSub[i]=(Tex3DS_SubTexture){.width=64,.height=64,.left=whole->left+du*x,.right=whole->left+du*(x+.25f),.top=whole->top+dv*y,.bottom=whole->top+dv*(y+.25f)};
    }
    for(int i=0;i<12;i++){
        float x=(i%8)*.125f,y=.5f+(i/8)*.125f;
        spritePickupSub[i]=(Tex3DS_SubTexture){.width=32,.height=32,.left=whole->left+du*x,.right=whole->left+du*(x+.125f),.top=whole->top+dv*y,.bottom=whole->top+dv*(y+.125f)};
    }
    for(int p=0;p<3;p++)for(int grade=0;grade<4;grade++){
        int i=p*4+grade;
        float x=(i<4?i+4:4+(i-4)%4)*.125f;
        float y=(i<4?5:6+(i-4)/4)*.125f;
        spitterAttackSub[p][grade]=(Tex3DS_SubTexture){.width=32,.height=32,.left=whole->left+du*x,.right=whole->left+du*(x+.125f),.top=whole->top+dv*y,.bottom=whole->top+dv*(y+.125f)};
    }
    Tex3DS_TextureFree(sheet);C3D_TexSetFilter(&spriteExtraTexture,GPU_NEAREST,GPU_NEAREST);
    C3D_TexSetWrap(&spriteExtraTexture,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);return true;
}
static void spriteCastDraw(int id,float x,float y,float z,float size){
    C2D_Image im={.tex=&spriteExtraTexture,.subtex=&spriteCastSub[id]};
    C2D_DrawImageAt(im,x,y,z,NULL,size/64.f,size/64.f);
}
static void spritePickupDraw(int id,float x,float y,float z){
    if(id<0||id>=12)return;
    C2D_Image im={.tex=&spriteExtraTexture,.subtex=&spritePickupSub[id]};
    C2D_DrawImageAt(im,x-9,y-9,z,NULL,18.f/32,18.f/32);
}

static void spitterGradeDraw(int grade,int pose,float x,float y,float z,float size,const C2D_ImageTint *tint){
    C2D_Image im={.tex=&spriteExtraTexture,.subtex=&spitterAttackSub[pose-1][fxGrade(grade)]};
    C2D_DrawImageAt(im,x,y,z,tint,size/32.f,size/32.f);
}
static void spitterAttackDraw(int pose,float x,float y,float z,float size,const C2D_ImageTint *tint){
    x-=size*.5f;y-=size*.5f+2.f;
    if(tint){spitterGradeDraw(lightMix<.5f?lightA:lightB,pose,x,y,z,size,tint);return;}
    if(fxGrade(lightA)==fxGrade(lightB)||lightMix<.01f){spitterGradeDraw(lightA,pose,x,y,z,size,NULL);return;}
    if(lightMix>.99f){spitterGradeDraw(lightB,pose,x,y,z,size,NULL);return;}
    C2D_ImageTint blend;C2D_AlphaImageTint(&blend,lightMix);
    spitterGradeDraw(lightA,pose,x,y,z,size,NULL);
    spitterGradeDraw(lightB,pose,x,y,z+.0002f,size,&blend);
}

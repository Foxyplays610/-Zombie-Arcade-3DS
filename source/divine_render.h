/* Two approved celestial sprites in one 256x128 RGBA8 sheet (128 KiB).
 * Slot 0 Tung Tung, slot 1 Drake Berry. Menu and world share the texture. */
static C3D_Tex divineTexture;
static Tex3DS_SubTexture divineSub[2];
static bool divineArtReady=false;
static bool initDivineArt(void){
    Tex3DS_Texture sheet=Tex3DS_TextureImport(divineTextureData,sizeof(divineTextureData),&divineTexture,NULL,false);
    if(!sheet)return false;
    const Tex3DS_SubTexture *whole=Tex3DS_GetSubTexture(sheet,0);
    if(!whole||whole->width!=256||whole->height!=128){
        Tex3DS_TextureFree(sheet);C3D_TexDelete(&divineTexture);return false;
    }
    float du=whole->right-whole->left;
    for(int i=0;i<2;i++)divineSub[i]=(Tex3DS_SubTexture){.width=128,.height=128,
        .left=whole->left+du*i*.5f,.right=whole->left+du*(i+1)*.5f,.top=whole->top,.bottom=whole->bottom};
    Tex3DS_TextureFree(sheet);C3D_TexSetFilter(&divineTexture,GPU_NEAREST,GPU_NEAREST);
    C3D_TexSetWrap(&divineTexture,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);return true;
}
static void divineDraw(int id,float x,float y,float depth,float size,const C2D_ImageTint *tint){
    if(!divineArtReady||id<0||id>=2)return;
    C2D_Image im={.tex=&divineTexture,.subtex=&divineSub[id]};
    C2D_DrawImageAt(im,x,y,depth,tint,size/128.f,size/128.f);
}

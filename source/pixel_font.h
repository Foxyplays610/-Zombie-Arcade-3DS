/* Original 5x7 ASCII bitmap font, uploaded as a single small atlas.
 * One nearest-filtered sprite per glyph; no per-pixel draw calls. */
#include "pixel_font_texture.h"
static C3D_Tex pixelFontTexture;
static Tex3DS_SubTexture pixelFontSub[95];
static bool pixelFontReady=false;
static bool initPixelFont(void){
    Tex3DS_Texture sheet=Tex3DS_TextureImport(pixelFontTextureData,sizeof(pixelFontTextureData),&pixelFontTexture,NULL,false);
    if(!sheet)return false;
    const Tex3DS_SubTexture *whole=Tex3DS_GetSubTexture(sheet,0);
    if(!whole||whole->width!=128||whole->height!=64){
        Tex3DS_TextureFree(sheet);C3D_TexDelete(&pixelFontTexture);return false;
    }
    const float du=whole->right-whole->left,dv=whole->bottom-whole->top;
    for(int i=0;i<95;i++){
        const int x=(i%16)*8+1,y=(i/16)*8,w=pixelFontWidths[i];
        pixelFontSub[i]=(Tex3DS_SubTexture){.width=w,.height=7,
            .left=whole->left+du*x/128.f,.right=whole->left+du*(x+w)/128.f,
            .top=whole->top+dv*y/64.f,.bottom=whole->top+dv*(y+7)/64.f};
    }
    Tex3DS_TextureFree(sheet);
    C3D_TexSetFilter(&pixelFontTexture,GPU_NEAREST,GPU_NEAREST);
    C3D_TexSetWrap(&pixelFontTexture,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);
    return true;
}
static int pixelFontScale(float scale){
    int size=(int)(scale*2.6f+.5f);
    return size<1?1:size;
}
static unsigned pixelFontGlyph(unsigned char ch){
    return (ch>=32&&ch<=126)?ch-32:'?'-32;
}
static int pixelTextWidth(const char *s,float scale){
    int width=0,size=pixelFontScale(scale);
    for(;*s;s++)width+=(pixelFontWidths[pixelFontGlyph((unsigned char)*s)]+1)*size;
    return width>0?width-size:0;
}
static void pixelText(const char *s,float x,float y,float scale,u32 color){
    const int size=pixelFontScale(scale);
    const float depth=fxWorld?.255f:.8f;
    x=roundf(x);y=roundf(y);
    C2D_ImageTint tint;C2D_PlainImageTint(&tint,color,1.0f);
    for(;*s;s++){
        unsigned char c=(unsigned char)*s;
        if(c=='\n')break;
        unsigned i=pixelFontGlyph(c);
        if(c!=' '){
            C2D_Image img={.tex=&pixelFontTexture,.subtex=&pixelFontSub[i]};
            C2D_DrawImageAt(img,x,y,depth,&tint,size,size);
        }
        x+=(pixelFontWidths[i]+1)*size;
    }
}

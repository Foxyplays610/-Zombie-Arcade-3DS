/* Render-only settings and compact stereo layer transforms.
 * The world simulation/collision grid is never shifted. */
static bool enhancedGraphics=false, stereoEnabled=false;
static bool fxWorld=false, fxRaisedTile=false;
static float fxEye=0.0f, fxNightAmount=0.0f;
static float fxPlane(float z){
    if(!fxWorld)return 0.0f;
    float plane;
    if(fxRaisedTile)plane=.55f;
    else if(z<.175f)plane=-1.25f; // ground/base shadows
    else if(z<.35f)plane=.55f;    // raised scenery and loot
    else if(z<.60f)plane=1.9f;    // survivors, infected, weapons
    else plane=2.5f;              // near particles
    return fxEye*plane;
}
/* Continuous walls and pew rows remain on the ground plane. Small
 * freestanding objects are still lifted, as are characters and weapons. */
static bool fxRaisedProp(char tile){
    return tile=='C'||tile=='T'||tile=='S'||tile=='P'||tile=='H'||tile=='L';
}
static int fxGrade(int grade){
    // The darkness mesh supplies the actual night shading; illuminated
    // pixels reveal the warm neutral texture instead of a dim night texture.
    return fxWorld&&fxNightAmount>.001f&&grade==3?0:grade;
}
static inline bool fxRect(float x,float y,float z,float w,float h,u32 color){
    return C2D_DrawRectSolid(x+fxPlane(z),y,z,w,h,color);
}
static inline bool fxGradient(float x,float y,float z,float w,float h,u32 a,u32 b,u32 c,u32 d){
    return C2D_DrawRectangle(x+fxPlane(z),y,z,w,h,a,b,c,d);
}
static inline bool fxCircle(float x,float y,float z,float r,u32 color){
    return C2D_DrawCircleSolid(x+fxPlane(z),y,z,r,color);
}
static inline bool fxEllipse(float x,float y,float z,float w,float h,u32 color){
    return C2D_DrawEllipseSolid(x+fxPlane(z),y,z,w,h,color);
}
static inline bool fxLine(float x1,float y1,u32 c1,float x2,float y2,u32 c2,float width,float depth){
    float shift=fxPlane(depth);
    return C2D_DrawLine(x1+shift,y1,c1,x2+shift,y2,c2,width,depth);
}
static inline bool fxImageAt(C2D_Image im,float x,float y,float z,const C2D_ImageTint *t,float sx,float sy){
    return C2D_DrawImageAt(im,x+fxPlane(z),y,z,t,sx,sy);
}
static inline bool fxImage(C2D_Image im,const C2D_DrawParams *p,const C2D_ImageTint *t){
    C2D_DrawParams q=*p;q.pos.x+=fxPlane(q.depth);
    return C2D_DrawImage(im,&q,t);
}
#define C2D_DrawRectSolid fxRect
#define C2D_DrawRectangle fxGradient
#define C2D_DrawCircleSolid fxCircle
#define C2D_DrawEllipseSolid fxEllipse
#define C2D_DrawLine fxLine
#define C2D_DrawImageAt fxImageAt
#define C2D_DrawImage fxImage

/* Kept separate from the high-score save: old saves remain compatible. */
#define GRAPHICS_PREFS ZA_SAVE_PATH("zombiearcade.graphics")
static void loadGraphicsPrefs(bool isNew){
    enhancedGraphics=isNew;stereoEnabled=false;
    FILE *f=fopen(GRAPHICS_PREFS,"rb");
    if(f){unsigned char p[4];if(fread(p,1,sizeof p,f)==sizeof p&&p[0]=='Z'&&p[1]=='G'&&p[2]<=1&&p[3]<=1){
        enhancedGraphics=p[2]!=0;stereoEnabled=p[3]!=0;
    }fclose(f);}
}
static void saveGraphicsPrefs(void){
    ZA_SAVE_DIR();
    FILE *f=fopen(GRAPHICS_PREFS,"wb");
    if(f){unsigned char p[4]={'Z','G',enhancedGraphics?1:0,stereoEnabled?1:0};fwrite(p,1,sizeof p,f);fclose(f);}
}


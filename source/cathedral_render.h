/* Original Hollow Cathedral atlas: 16 tiles/sprites in each of four lighting
 * quadrants. Like the yard atlas, all artwork uses the actual collision tiles. */
static C3D_Tex catTexture;
static Tex3DS_SubTexture catSub[4][16];
static bool catArtReady=false;
static bool initCathedralArt(void){
    Tex3DS_Texture sheet=Tex3DS_TextureImport(cathedralTextureData,sizeof(cathedralTextureData),&catTexture,NULL,false);
    if(!sheet)return false;
    const Tex3DS_SubTexture *whole=Tex3DS_GetSubTexture(sheet,0);
    if(!whole||whole->width!=256||whole->height!=256){
        Tex3DS_TextureFree(sheet);C3D_TexDelete(&catTexture);return false;
    }
    float du=whole->right-whole->left,dv=whole->bottom-whole->top;
    for(int grade=0;grade<4;grade++)for(int i=0;i<16;i++){
        float ox=(float)((grade%2)*4+i%4)/8,oy=(float)((grade/2)*4+i/4)/8;
        catSub[grade][i]=(Tex3DS_SubTexture){.width=32,.height=32,.left=whole->left+du*ox,.right=whole->left+du*(ox+.125f),.top=whole->top+dv*oy,.bottom=whole->top+dv*(oy+.125f)};
    }
    Tex3DS_TextureFree(sheet);C3D_TexSetFilter(&catTexture,GPU_NEAREST,GPU_NEAREST);
    C3D_TexSetWrap(&catTexture,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);return true;
}
static void catGradeDraw(int grade,int id,float x,float y,float z,float size,const C2D_ImageTint *tint){
    C2D_Image im={.tex=&catTexture,.subtex=&catSub[fxGrade(grade)][id]};
    C2D_DrawImageAt(im,x,y,z,tint,size/32,size/32);
}
static void catDraw(int id,float x,float y,float z,float size,const C2D_ImageTint *tint){
    if(tint){catGradeDraw(lightMix<.5f?lightA:lightB,id,x,y,z,size,tint);return;}
    if(lightA==lightB||lightMix<.01f){catGradeDraw(lightA,id,x,y,z,size,NULL);return;}
    if(lightMix>.99f){catGradeDraw(lightB,id,x,y,z,size,NULL);return;}
    C2D_ImageTint tr;C2D_AlphaImageTint(&tr,lightMix);
    catGradeDraw(lightA,id,x,y,z,size,NULL);catGradeDraw(lightB,id,x,y,z+.0002f,size,&tr);
}
static int catTile(char t){switch(t){
case 'e':return 0;case 'a':return 1;case 'q':return 2;case '#':return 3;case 'W':return 4;
case 'B':return 5;case 'D':return 7;case 'N':return 8;case 'H':return 9;case 'O':return 10;default:return -1;}}
static void catDrawAltar(void){
    if(!onScreen(560,130,120))return;
    if(divineArtReady){divineDraw(1,490,92,.23f,55,NULL);divineDraw(0,575,92,.23f,55,NULL);}
}
static void catDrawLabels(void){
    const struct {int x,y;const char *name;} signs[]={{24,4,"TWIN ALTAR"},{23,30,"HOLLOW CATHEDRAL"},{2,3,"WEST CLOISTER"},{48,3,"EAST CLOISTER"}};
    for(int i=0;i<4;i++)if(onScreen(signs[i].x*20+20,signs[i].y*20,75))drawText(signs[i].name,signs[i].x*20,signs[i].y*20+1,.40f,C2D_Color32(233,194,159,255));
}

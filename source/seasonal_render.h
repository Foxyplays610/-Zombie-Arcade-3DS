/* Tiny, untextured seasonal pixel motifs. They are purely decorative, never
 * map tiles, pick-ups, light sources or gameplay RNG calls. */
static unsigned seasonHash(int col,int row,int map){
    unsigned h=(unsigned)col*0x9e3779b1u^(unsigned)row*0x85ebca6bu^(unsigned)map*0xc2b2ae35u;
    h^=h>>16;h*=0x7feb352du;h^=h>>15;return h;
}
static bool seasonOutdoorTile(int map,char tile){
    return map!=3&&map!=DUNGEON_MAP&&(tile=='.'||tile=='s'||tile=='='||tile==DIRT_TILE||tile=='v'||tile=='r');
}
static void seasonPixel(float x,float y,float z,float w,float h,unsigned r,unsigned g1,unsigned b,unsigned a){
    C2D_DrawRectSolid(x,y,z,w,h,C2D_Color32(r,g1,b,a));
}
#define SP(dx,dy,w,h,r,g1,b) seasonPixel(x+(dx)*s,y+(dy)*s,z,(w)*s,(h)*s,r,g1,b,255)
static void seasonMotif(SeasonTheme theme,float x,float y,float z,float s,unsigned variant){
    switch(theme){
    case SEASON_CHRISTMAS: /* evergreen, snowy tips, tiny bulbs */
        SP(5,10,2,3,125,77,49);SP(5,0,2,3,220,239,242);
        SP(3,2,6,3,42,111,72);SP(2,5,8,3,31,95,64);SP(0,8,12,3,26,79,56);
        SP(3,2,6,1,184,215,218);SP(2,5,3,1,207,227,229);
        SP(6,6,2,2,245,190,74);SP(3,8,2,2,234,86,75);SP(9,9,2,2,92,190,236);break;
    case SEASON_NEW_YEAR: /* brightly lit banner */
        SP(0,1,12,8,71,49,81);SP(1,2,10,1,249,209,112);SP(1,7,10,1,249,209,112);
        SP(2,4,2,2,116,197,231);SP(5,3,2,3,255,224,154);SP(8,4,2,2,205,122,224);break;
    case SEASON_VALENTINE:
        SP(1,2,4,3,239,114,151);SP(7,2,4,3,239,114,151);SP(1,5,10,3,207,72,113);
        SP(3,8,6,2,207,72,113);SP(5,10,2,2,207,72,113);SP(2,3,2,1,255,197,211);break;
    case SEASON_ST_PATRICK:
        SP(4,0,4,5,78,175,94);SP(0,4,5,4,61,150,82);SP(7,4,5,4,81,181,94);
        SP(4,5,4,4,60,140,70);SP(5,8,2,4,57,111,64);SP(5,1,2,2,166,224,132);break;
    case SEASON_EASTER:
        if(variant&1){SP(2,7,8,2,66,144,75);SP(5,3,2,8,61,121,60);
            SP(2,0,8,5,235,174,205);SP(4,1,4,3,251,222,126);}
        else {SP(4,0,4,2,228,216,168);SP(2,2,8,3,227,184,223);SP(1,5,10,5,136,187,211);
            SP(2,10,8,2,227,184,223);SP(3,6,6,1,248,229,179);}break;
    case SEASON_INDEPENDENCE:
        SP(0,0,12,8,247,230,211);SP(0,0,12,2,184,57,58);SP(0,4,12,2,184,57,58);
        SP(0,0,5,5,53,86,148);SP(1,1,1,1,245,237,219);SP(3,3,1,1,245,237,219);break;
    case SEASON_HALLOWEEN: case SEASON_THANKSGIVING:
        if(theme==SEASON_THANKSGIVING&&(variant&1)){
            SP(5,0,2,3,216,151,60);SP(2,3,8,4,192,113,51);SP(0,6,12,3,165,79,40);
            SP(4,9,4,2,198,111,45);SP(5,5,1,8,111,68,35);
        }else{
            SP(5,0,3,3,87,114,53);SP(2,3,8,8,211,104,35);SP(0,5,12,4,211,104,35);
            SP(4,4,1,6,248,151,53);SP(8,4,1,6,173,74,28);
            if(theme==SEASON_HALLOWEEN){SP(2,5,2,2,63,37,31);SP(8,5,2,2,63,37,31);SP(4,8,4,1,63,37,31);}
        }break;
    default:break;
    }
}
#undef SP
static void seasonDrawWorld(int c0,int c1,int r0,int r1){
    if(seasonActive==SEASON_NONE)return;
    int budget=enhancedGraphics?16:10;
    if(fxEye!=0)budget=10;
    /* Snow dust and leaf canopies use their own modest draw budget. */
    int terrain=enhancedGraphics&&fxEye==0?24:14;
    if(seasonActive==SEASON_CHRISTMAS||seasonActive==SEASON_HALLOWEEN||seasonActive==SEASON_THANKSGIVING)
        for(int row=r0;row<r1&&terrain>0;row++)for(int col=c0;col<c1&&terrain>0;col++){
            char t=MAPS[currentMap][row][col];unsigned h=seasonHash(col,row,currentMap);
            float x=col*20.f,y=row*20.f;
            if(t=='T'){
                if(seasonActive==SEASON_CHRISTMAS){
                    seasonPixel(x+4,y+3,.19f,12,5,223,236,240,200);
                    seasonPixel(x+1,y+6,.19f,15,3,201,219,224,200);
                }else{
                    seasonPixel(x+5,y+2,.19f,10,5,202,132,48,230);
                    seasonPixel(x+2,y+7,.19f,16,6,180,94,38,218);
                    seasonPixel(x+5,y+13,.19f,10,3,157,82,38,215);
                }
                terrain--;
            }else if(seasonOutdoorTile(currentMap,t)&&h%7==0&&seasonActive==SEASON_CHRISTMAS){
                seasonPixel(x+1,y+2,.16f,13,4,218,232,238,128);
                seasonPixel(x+6,y+6,.16f,12,3,194,214,222,112);terrain--;
            }
        }
    for(int row=r0;row<r1&&budget>0;row++)for(int col=c0;col<c1&&budget>0;col++){
        char tile=MAPS[currentMap][row][col];
        unsigned hash=seasonHash(col,row,currentMap);
        bool outside=seasonOutdoorTile(currentMap,tile),wall=tile=='#'||tile=='W',tree=tile=='T';
        if(!outside&&!wall&&!tree)continue;
        if(hash%(tree?5u:wall?9u:17u)!=0)continue;
        float x=col*20.f+4,y=row*20.f+3;
        /* Keep doorway, loot and contaminated tiles visually distinct. */
        if(outside&&seasonActive==SEASON_CHRISTMAS){
            seasonPixel(x-2,y+12,.16f,15,3,206,225,232,155);
            seasonPixel(x+2,y+10,.16f,7,2,206,225,232,100);
        }
        if(wall&&(seasonActive==SEASON_CHRISTMAS||seasonActive==SEASON_NEW_YEAR||seasonActive==SEASON_VALENTINE||seasonActive==SEASON_ST_PATRICK)){
            unsigned r=seasonActive==SEASON_ST_PATRICK?85:255,b=seasonActive==SEASON_VALENTINE?172:112;
            seasonPixel(x-2,y-1,.18f,16,14,r,seasonActive==SEASON_ST_PATRICK?225:140,b,35);
        }
        /* Decorations on existing scenery, not collision geometry. */
        seasonMotif(seasonActive,x,y,wall||tree?.19f:.16f,.9f,hash>>5);
        budget--;
    }
}
static void seasonDrawHat(float x,float y,float s){
    if(seasonActive==SEASON_CHRISTMAS){
        seasonPixel(x-5*s,y+3*s,.415f,10*s,2*s,236,237,224,255);
        seasonPixel(x-4*s,y,.415f,8*s,3*s,179,48,56,255);
        seasonPixel(x-2*s,y-3*s,.415f,5*s,3*s,219,67,66,255);
        seasonPixel(x+2*s,y-4*s,.415f,3*s,3*s,244,242,224,255);
    }else if(seasonActive==SEASON_HALLOWEEN){
        seasonPixel(x-6*s,y+3*s,.415f,12*s,2*s,48,34,64,255);
        seasonPixel(x-3*s,y,.415f,7*s,3*s,104,68,133,255);
        seasonPixel(x-1*s,y-4*s,.415f,4*s,4*s,68,47,93,255);
        seasonPixel(x-1*s,y+1*s,.416f,3*s,2*s,220,155,67,255);
    }
}
static void seasonDrawAir(void){
    if(seasonActive!=SEASON_CHRISTMAS&&seasonActive!=SEASON_NEW_YEAR&&seasonActive!=SEASON_HALLOWEEN&&seasonActive!=SEASON_THANKSGIVING)return;
    int col=(int)(g.px/20),row=(int)(g.py/20);
    if(col<0||row<0||col>=mapCols()||row>=mapRows()||!seasonOutdoorTile(currentMap,MAPS[currentMap][row][col]))return;
    int n=enhancedGraphics&&fxEye==0?18:10;
    for(int i=0;i<n;i++){
        float x=fmodf(i*83.3f+g.runTime*(seasonActive==SEASON_CHRISTMAS?8:18),404)-2;
        float y=fmodf(i*73.7f+g.runTime*(seasonActive==SEASON_CHRISTMAS?20:12),244)-2;
        if(seasonActive==SEASON_CHRISTMAS)seasonPixel(x,y,.60f,2,2,229,239,244,150);
        else if(seasonActive==SEASON_NEW_YEAR)seasonPixel(x,y,.60f,2,3,i%2?237:110,i%2?184:201,220,170);
        else seasonPixel(x,y,.60f,3,2,208,i%2?126:171,61,120);
    }
    if(seasonActive==SEASON_HALLOWEEN)seasonPixel(0,0,.60f,400,240,144,140,168,10);
}

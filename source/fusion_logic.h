/* Ground Zero fusion simulation: no graphics, no map changes, one entity
 * survives in the existing zombie pool, and wave accounting remains intact. */
#define GZ_FUSION_DELAY .60f
#define TITAN_PULSE_RADIUS 52.0f
#define TITAN_DASH_SPEED 144.0f
#define TITAN_DASH_TIME .60f
enum { TITAN_IDLE, TITAN_PULSE_WARN, TITAN_PULSE_RECOVER, TITAN_DASH_WARN, TITAN_DASH, TITAN_RECOVER };

static bool gzFusionEligible(const Zombie *z){
    return z->active&&z->hp>0&&!z->boss&&z->kind!=Z_CONFLUX&&z->kind!=Z_TITAN;
}
static bool gzAttract(Zombie *z,float chase,float dt){
    if(!gzFusionEligible(z))return false;
    // Wandering infected are attracted only to a nearby, visible pool.
    // Alerted infected still follow the normal stealth/pathfinding system.
    if(gzPoolAt(z->x,z->y)>=0)return true;
    float tx=0,ty=0,best=82*82;
    for(int p=0;p<GZ_POOL_COUNT;p++){
        float x,y;gzPoolCenter(p,&x,&y);
        float d=dist2(x,y,z->x,z->y);
        if(d<best&&lineOfSight(z->x,z->y,x,y)){best=d;tx=x;ty=y;}
    }
    if(best>=82*82)return false;
    float d=sqrtf(best);if(d<.01f)return true;
    float step=fminf(d,chase*.52f*dt);
    if(z->kind==Z_TANK)step*=.72f;
    float nx=z->x+(tx-z->x)*step/d,ny=z->y+(ty-z->y)*step/d;
    float oldX=z->x,oldY=z->y;
    if(!mapBlockedBody(nx,z->y,7))z->x=nx;
    if(!mapBlockedBody(z->x,ny,7))z->y=ny;
    return dist2(oldX,oldY,z->x,z->y)>.000001f;
}
/* Wave 3 offers a discoverable opportunity: two existing wave slots become
 * Tanks on clear road near one outdoor pool, never spawned inside liquid. */
static bool gzFindTankSpawn(float *x,float *y){
    if(g.wave!=3)return false;
    refreshPaths(0);
    int bestPool=-1;float bx=0,by=0,best=1e30f;
    for(int p=2;p<GZ_POOL_COUNT;p++){
        if(g.fusionSeedPool>=0&&p!=g.fusionSeedPool)continue;
        const GzPoolRegion *a=&gzPools[p];float px,py;gzPoolCenter(p,&px,&py);
        for(int r=a->r0-2;r<=a->r1+2;r++)for(int c=a->c0-2;c<=a->c1+2;c++){
            if(!validSpawnTile(c,r))continue;
            float cx=c*20+10,cy=r*20+10,d=dist2(cx,cy,px,py);
            if(d>75*75||!lineOfSight(cx,cy,px,py))continue;
            bool occupied=false;
            for(int j=0;j<MAX_ZOMBIES;j++)if(g.zombies[j].active&&dist2(cx,cy,g.zombies[j].x,g.zombies[j].y)<18*18){occupied=true;break;}
            if(occupied)continue;
            if(d<best){best=d;bestPool=p;bx=cx;by=cy;}
        }
    }
    if(bestPool<0)return false;
    g.fusionSeedPool=bestPool;*x=bx;*y=by;return true;
}
static bool gzMerge(int p,int ai,int bi){
    if(ai<0||ai>=MAX_ZOMBIES||bi<0||bi>=MAX_ZOMBIES||ai==bi)return false;
    Zombie *a=&g.zombies[ai],*b=&g.zombies[bi];
    if(!gzFusionEligible(a)||!gzFusionEligible(b)||gzPoolAt(a->x,a->y)!=p||gzPoolAt(b->x,b->y)!=p)return false;
    bool titan=a->kind==Z_TANK&&b->kind==Z_TANK;
    float x=(a->x+b->x)*.5f,y=(a->y+b->y)*.5f;
    if(mapBlockedBody(x,y,7)){x=a->x;y=a->y;}
    if(mapBlockedBody(x,y,7))return false;
    int missing=(a->maxHp-a->hp)+(b->maxHp-b->hp);
    if(missing<0)missing=0;
    int maximum=a->maxHp+b->maxHp+(titan?18+g.wave*3:3+g.wave/2);
    if(titan&&maximum<60)maximum=60;
    int health=maximum-missing;if(health<1)health=1;
    bool alerted=a->alerted||b->alerted;
    // No phantom kills, extra waves, or scores. The resulting enemy takes
    // both parents' existing damage, and cannot fuse again.
    *a=(Zombie){.active=true,.x=x,.y=y,.kind=titan?Z_TITAN:Z_CONFLUX,
        .boss=titan,.hp=health,.maxHp=maximum,.armor=titan?4:1,
        .alerted=alerted,.alertTimer=alerted?5.0f:0,.groanCd=.4f,.specialCd=1.6f,.spitCd=1.2f};
    b->active=false;
    g.fusionPools[p].flash=.85f;
    if(dist2(x,y,g.px,g.py)<210*210&&lineOfSight(g.px,g.py,x,y)){
        g.fusionNotice=2.5f;g.fusionBossNotice=titan;audioPlaySfx(SFX_LEVEL);
    }
    return true;
}
static void gzUpdateFusions(float dt){
    if(g.fusionNotice>0)g.fusionNotice=fmaxf(0,g.fusionNotice-dt);
    for(int p=0;p<GZ_POOL_COUNT;p++){
        FusionPool *f=&g.fusionPools[p];
        if(f->flash>0)f->flash=fmaxf(0,f->flash-dt);
        int a=-1,b=-1,ta=-1,tb=-1;
        for(int i=0;i<MAX_ZOMBIES;i++){
            Zombie *z=&g.zombies[i];
            if(!gzFusionEligible(z)||gzPoolAt(z->x,z->y)!=p)continue;
            if(a<0)a=i;else if(b<0)b=i;
            if(z->kind==Z_TANK){if(ta<0)ta=i;else if(tb<0)tb=i;}
        }
        // Prefer two Tanks if a crowd is in the same pool.
        if(tb>=0){a=ta;b=tb;}
        if(a<0||b<0){f->a=f->b=-1;f->elapsed=0;continue;}
        if(f->a!=a||f->b!=b){f->a=a;f->b=b;f->elapsed=0;}
        f->elapsed+=dt;
        if(f->elapsed>=GZ_FUSION_DELAY){
            gzMerge(p,a,b);
            f->a=f->b=-1;f->elapsed=0;
        }
    }
}
static void gzTitanHit(const Zombie *z){
    if(g.invuln>0||!lineOfSight(z->x,z->y,g.px,g.py))return;
    float dx=z->x-g.px,dy=z->y-g.py;
    if(g.weapon==W_SHIELD&&dist2(z->x,z->y,g.px,g.py)>.001f&&angDiff(atan2f(dy,dx),g.face)<1.2f){
        g.invuln=.5f;return;
    }
    if(g.shield){g.shield=false;g.invuln=1;return;}
    g.lives--;g.combo=0;g.invuln=1.7f;g.damageFlash=.6f;audioPlaySfx(SFX_HURT);
    if(g.lives<=0)endGame();
}
/* True means the Titan's special state owns its movement for this tick.
 * Windups lock direction/position. Pulse and dash check real collision/LOS. */
static bool gzTitanStep(Zombie *z,float dt,float chase){
    if(z->kind!=Z_TITAN)return false;
    if(g.confuse>0){z->special=TITAN_IDLE;z->specialCd=1.6f;return false;}
    if(chase<=0)return true;
    float d2=dist2(z->x,z->y,g.px,g.py);
    if(z->special==TITAN_IDLE){
        z->specialCd=fmaxf(0,z->specialCd-dt);
        if(!z->alerted||z->specialCd>0||d2>145*145||!lineOfSight(z->x,z->y,g.px,g.py))return false;
        bool pulse=d2<76*76&&(z->specialNext==0||d2<35*35);
        z->special=pulse?TITAN_PULSE_WARN:TITAN_DASH_WARN;
        z->specialNext=pulse?1:0;
        z->specialT=pulse?1.05f:.85f;
        z->specialAngle=atan2f(g.py-z->y,g.px-z->x);
        audioPlaySfx(SFX_ZOMBIE_BRUTE);
        return true;
    }
    z->specialT-=dt;
    switch(z->special){
    case TITAN_PULSE_WARN:
        if(z->specialT<=0){
            if(d2<TITAN_PULSE_RADIUS*TITAN_PULSE_RADIUS)gzTitanHit(z);
            z->special=TITAN_PULSE_RECOVER;z->specialT=.60f;
            audioPlaySfx(SFX_MELEE);
        }return true;
    case TITAN_DASH_WARN:
        if(z->specialT<=0){z->special=TITAN_DASH;z->specialT=TITAN_DASH_TIME;}
        return true;
    case TITAN_DASH:{
        float step=TITAN_DASH_SPEED*dt;
        float nx=z->x+cosf(z->specialAngle)*step,ny=z->y+sinf(z->specialAngle)*step;
        if(mapBlockedBody(nx,ny,7)||bulletHitsWall(z->x,z->y,nx,ny))z->specialT=0;
        else {z->x=nx;z->y=ny;}
        if(dist2(z->x,z->y,g.px,g.py)<19*19)gzTitanHit(z);
        if(z->specialT<=0){z->special=TITAN_RECOVER;z->specialT=.65f;}
        return true;}
    case TITAN_PULSE_RECOVER:case TITAN_RECOVER:
        if(z->specialT<=0){z->special=TITAN_IDLE;z->specialCd=2.1f;}
        return true;
    default:z->special=TITAN_IDLE;return false;
    }
}

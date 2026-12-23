/* Ground Zero fusion simulation: no graphics, no map changes, one entity
 * survives in the existing zombie pool, and wave accounting remains intact. */
#define GZ_FUSION_DELAY .60f
#define TITAN_PULSE_RADIUS 52.0f
#define TITAN_DASH_SPEED 144.0f
#define TITAN_DASH_TIME .60f
enum { TITAN_IDLE, TITAN_PULSE_WARN, TITAN_PULSE_RECOVER, TITAN_DASH_WARN, TITAN_DASH, TITAN_RECOVER };

static bool gzIsFusion(const Zombie *z){return z->kind==Z_CONFLUX||z->kind==Z_TITAN;}
static bool gzFusionEligible(const Zombie *z){
    return z->active&&z->hp>0&&!z->boss&&(unsigned)z->kind<FUSION_PARENT_COUNT;
}
static float gzPulseRadius(const Zombie *z){return z->kind==Z_TITAN?TITAN_PULSE_RADIUS:23+fusionDef(z->fusionId)->body*10;}
static float gzDashSpeed(const Zombie *z){return z->kind==Z_TITAN?TITAN_DASH_SPEED:88+fusionDef(z->fusionId)->speed*32;}
static float gzDashTime(const Zombie *z){return z->kind==Z_TITAN?TITAN_DASH_TIME:.38f;}
static float gzPulseWarn(const Zombie *z){return z->kind==Z_TITAN?1.05f:.85f;}
static float gzDashWarn(const Zombie *z){return z->kind==Z_TITAN?.85f:.70f;}
static void gzFusionRegen(Zombie *z,float dt){
    const FusionDef *d=fusionDef(z->fusionId);
    if(!(d->flags&FF_REGEN)||z->alerted||z->burn>0||gzPoolAt(z->x,z->y)<0||z->hp>=z->maxHp){z->regenCd=0;return;}
    z->regenCd+=dt;
    if(z->regenCd>=d->cooldown){
        int hp=z->hp+((d->flags&FF_REGEN_PLUS)?2:1);
        z->hp=hp<z->maxHp?hp:z->maxHp;z->regenCd=0;
    }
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
/* From wave 3, two existing wave slots form a discoverable pairing on
 * clear road near one outdoor pool, never spawned inside liquid. */
static bool gzFindTankSpawn(float *x,float *y){
    if(g.wave<3)return false;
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
    int id=fusionRecipeIndex(a->kind,b->kind);
    if(id<0)return false;
    const FusionDef *def=fusionDef(id);
    bool titan=id==FUSION_TITAN_ID;
    float x=(a->x+b->x)*.5f,y=(a->y+b->y)*.5f;
    if(mapBlockedBody(x,y,7)){x=a->x;y=a->y;}
    if(mapBlockedBody(x,y,7))return false;
    int missing=(a->maxHp-a->hp)+(b->maxHp-b->hp);
    if(missing<0)missing=0;
    int maximum=a->maxHp+b->maxHp+def->hpBonus+(titan?g.wave*3:g.wave/2);
    if(titan&&maximum<60)maximum=60;
    int health=maximum-missing;if(health<1)health=1;
    bool alerted=a->alerted||b->alerted;
    // No phantom kills, extra waves, or scores. The resulting enemy takes
    // both parents' existing damage, and cannot fuse again.
    *a=(Zombie){.active=true,.x=x,.y=y,.kind=titan?Z_TITAN:Z_CONFLUX,
        .boss=titan,.hp=health,.maxHp=maximum,.armor=def->armor,.fusionId=id,
        .alerted=alerted,.alertTimer=alerted?5.0f:0,.groanCd=.4f,.specialCd=1.6f,.spitCd=1.2f};
    b->active=false;
    g.fusionPools[p].flash=.85f;
    if(dist2(x,y,g.px,g.py)<210*210&&lineOfSight(g.px,g.py,x,y)){
        g.fusionNotice=2.5f;g.fusionBossNotice=titan;g.fusionNoticeRecipe=id;audioPlaySfx(SFX_LEVEL);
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
    loseLife();g.combo=0;g.invuln=1.7f;g.damageFlash=.6f;audioPlaySfx(SFX_HURT);
    if(g.lives<=0)endGame();
}
/* True means the Titan's special state owns its movement for this tick.
 * Windups lock direction/position. Pulse and dash check real collision/LOS. */
static bool gzTitanStep(Zombie *z,float dt,float chase){
    if(!gzIsFusion(z))return false;
    const FusionDef *def=fusionDef(z->fusionId);
    bool titan=z->kind==Z_TITAN;
    unsigned flags=titan?(FF_PULSE|FF_LUNGE):def->flags;
    if(!(flags&(FF_PULSE|FF_LUNGE)))return false;
    if(g.confuse>0){z->special=TITAN_IDLE;z->specialCd=1.6f;return false;}
    if(chase<=0)return true;
    float d2=dist2(z->x,z->y,g.px,g.py);
    if(z->special==TITAN_IDLE){
        z->specialCd=fmaxf(0,z->specialCd-dt);
        float pulseReach=gzPulseRadius(z)+24;
        float dashReach=titan?145:95;
        bool canPulse=(flags&FF_PULSE)&&d2<pulseReach*pulseReach;
        bool canDash=(flags&FF_LUNGE)&&d2<dashReach*dashReach;
        if(!z->alerted||z->specialCd>0||(!canPulse&&!canDash)||!lineOfSight(z->x,z->y,g.px,g.py))return false;
        bool pulse=canPulse&&(!canDash||z->specialNext==0||d2<35*35);
        z->special=pulse?TITAN_PULSE_WARN:TITAN_DASH_WARN;
        z->specialNext=pulse?1:0;
        z->specialT=pulse?gzPulseWarn(z):gzDashWarn(z);
        z->specialAngle=atan2f(g.py-z->y,g.px-z->x);
        audioPlaySfx(titan?SFX_ZOMBIE_BRUTE:SFX_ZOMBIE_RUNNER);
        return true;
    }
    z->specialT-=dt;
    switch(z->special){
    case TITAN_PULSE_WARN:
        if(z->specialT<=0){
            float radius=gzPulseRadius(z);if(d2<radius*radius)gzTitanHit(z);
            z->special=TITAN_PULSE_RECOVER;z->specialT=.60f;
            audioPlaySfx(SFX_MELEE);
        }return true;
    case TITAN_DASH_WARN:
        if(z->specialT<=0){z->special=TITAN_DASH;z->specialT=gzDashTime(z);}
        return true;
    case TITAN_DASH:{
        float step=gzDashSpeed(z)*dt;
        float nx=z->x+cosf(z->specialAngle)*step,ny=z->y+sinf(z->specialAngle)*step;
        if(mapBlockedBody(nx,ny,7)||bulletHitsWall(z->x,z->y,nx,ny))z->specialT=0;
        else {z->x=nx;z->y=ny;}
        float reach=titan?19:13;if(dist2(z->x,z->y,g.px,g.py)<reach*reach)gzTitanHit(z);
        if(z->specialT<=0){z->special=TITAN_RECOVER;z->specialT=.65f;}
        return true;}
    case TITAN_PULSE_RECOVER:case TITAN_RECOVER:
        if(z->specialT<=0){z->special=TITAN_IDLE;z->specialCd=titan?2.1f:def->cooldown;}
        return true;
    default:z->special=TITAN_IDLE;return false;
    }
}

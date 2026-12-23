#pragma once
/* Shared 3DS / PC simulation. No heap allocations or per-frame projectiles. */
static void joshClearAttacks(void){
    joshReset(&g.joshAttack,false);
    for(int i=0;i<MAX_BULLETS;i++)if(g.bullets[i].hostile)g.bullets[i].active=false;
}
static bool joshCombatStep(Zombie *z,float dt,float chase){
    JoshAttack *a=&g.joshAttack;
    if(g.dungeon.phase!=DUNGEON_FIGHT1&&g.dungeon.phase!=DUNGEON_FIGHT2)return false;
    if(chase<=0||g.confuse>0)return true;
    bool ready=dist2(z->x,z->y,g.px,g.py)<155.f*155.f&&lineOfSight(z->x,z->y,g.px,g.py);
    int event=joshTick(a,dt,ready,z->x,z->y,g.px,g.py);
    if(event==JOSH_EVENT_WARN)audioPlaySfx(SFX_MENU);
    if(event==JOSH_EVENT_CAST){
        JoshMoveDef d=joshProfile(a->move,a->ascended);
        audioPlaySfx(SFX_LEVEL);
        if(d.bolts){
            for(int i=0;i<d.bolts;i++){
                float aim=joshBoltAngle(a,i);
                for(int k=0;k<MAX_BULLETS;k++)if(!g.bullets[k].active){
                    g.bullets[k]=(Bullet){.x=a->x,.y=a->y,.vx=cosf(aim)*d.speed,.vy=sinf(aim)*d.speed,.active=true,.hostile=true};
                    break;
                }
            }
        }else if(g.invuln<=0&&joshAreaContains(a,g.px,g.py)&&lineOfSight(a->x,a->y,g.px,g.py)){
            if(g.shield){g.shield=false;g.invuln=.8f;}
            else{loseLife();g.damageFlash=.6f;g.combo=0;g.invuln=1.5f;audioPlaySfx(SFX_HURT);if(g.lives<=0)endGame();}
        }
    }
    // Movement and contact attacks are disabled during the telegraph and recovery.
    return a->stage!=JOSH_IDLE;
}

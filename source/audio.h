#pragma once
#include <stdbool.h>
enum {
 SFX_SHOOT, SFX_MELEE, SFX_HURT, SFX_LEVEL, SFX_MENU, SFX_KILL,
 SFX_ZOMBIE_NORMAL, SFX_ZOMBIE_RUNNER, SFX_ZOMBIE_TANK,
 SFX_ZOMBIE_SPITTER, SFX_ZOMBIE_BRUTE, SFX_MENU_CONFIRM, SFX_MAGIC_BOOM, SFX_SPORE_POP, SFX_WIND, SFX_CREAK, SFX_STEP
};
void audioInit(void);
void audioFini(void);
void audioSetEnabled(bool enabled);
void audioPlaySfx(int kind);

typedef enum { MUSIC_MENU, MUSIC_OUTSKIRTS, MUSIC_PAUSE, MUSIC_YARD, MUSIC_BOOT, MUSIC_RUSH, MUSIC_COUNT } MusicMode;
void audioSetMusic(MusicMode mode);
void audioUpdateMusic(float dt);


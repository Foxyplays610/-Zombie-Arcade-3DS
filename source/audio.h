#pragma once
#include <stdbool.h>
enum { SFX_SHOOT, SFX_MELEE, SFX_HURT, SFX_LEVEL, SFX_MENU, SFX_KILL };
void audioInit(void);
void audioFini(void);
void audioSetEnabled(bool enabled);
void audioPlaySfx(int kind);

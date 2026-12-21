#pragma once
#include <stdbool.h>
static inline int waveEnemyCount(int wave,int level,bool survival){return 6+wave*3+level*2+(survival?4:0);}
static inline int tankHealth(int base){return (base*9+1)/2;} /* 50% above former 3x multiplier */
static inline bool shotRequested(bool pistol,bool held,bool pressed){return held&&(!pistol||pressed);}

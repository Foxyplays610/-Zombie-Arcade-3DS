#pragma once
#include <stdbool.h>
static inline int waveEnemyCount(int wave,int level,bool survival){return 6+wave*3+level*2+(survival?4:0);}
static inline int tankHealth(int base){return (((base*9+1)/2)*5+1)/2;} /* 150% increase over v79 */
static inline int armoredHealth(int base){return (base+3)*4;}
static inline bool rushWave(int wave){return wave>=5&&wave<=7;}
static inline int difficultyHealth(int hp,int difficulty){return difficulty==0?(hp*4+4)/5:difficulty==2?(hp*6+4)/5:hp;}
static inline int increasedCapacity(int cap){return (cap*6+2)/5;}
static inline bool shotRequested(bool pistol,bool held,bool pressed){return held&&(!pistol||pressed);}
/* Retain one out of ten candidates that already passed the v80 loot roll.
 * Use for random healing only; never apply to starter gear or chosen rewards. */
static inline bool keepHealingSpawn(unsigned roll){return roll%10u==0u;}

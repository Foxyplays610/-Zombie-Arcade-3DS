#include <assert.h>
#include <stdio.h>
#include "../source/context_archive.h"
#include "../source/divine_profiles.h"
int main(void){
    ContextArchive a={0};assert(divineFound(&a)==0);
    assert(!divineUnlocked(&a,-1)&&!divineUnlocked(&a,2));
    assert(contextUnlock(&a,0)&&divineFound(&a)==0);
    assert(contextUnlock(&a,3)&&divineUnlocked(&a,0)&&!divineUnlocked(&a,1)&&divineFound(&a)==1);
    assert(contextUnlock(&a,4)&&divineFound(&a)==2);
    puts("Both celestial profiles unlock from their existing lore IDs, not unrelated notes.");
}

/* Host regression: cc tools/test_bestiary.c -o /tmp/bestiary-test && /tmp/bestiary-test */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../source/fusion_recipes.h"
#include "../source/bestiary.h"
int main(void){
    for(int fusions=0;fusions<=1;fusions++){
        int count=fusions?FUSION_RECIPE_COUNT:BESTIARY_BASE_COUNT;
        int pages=bestiaryPageCount(fusions),seen=0;
        assert(pages==(fusions?23:5));
        assert(bestiaryPageStep(0,fusions,-1)==pages-1);
        assert(bestiaryPageStep(pages-1,fusions,1)==0);
        for(int p=0;p<pages;p++)for(int j=0;j<BESTIARY_PER_PAGE;j++){
            int i=bestiaryEntry(p,j,fusions);
            if(i<0){assert(p==pages-1&&j==1&&fusions);continue;}
            assert(i==seen++);
            const BestiaryNotes *n=fusions?&fusionNotes[i]:&baseNotes[i];
            assert(strlen(n->moves)>0&&strlen(n->moves)<=41);
            assert(strlen(n->lore1)>0&&strlen(n->lore1)<=41);
            assert(strlen(n->lore2)>0&&strlen(n->lore2)<=41);
            // 6px maximum per 1x glyph, 251px available at x57..308.
            assert(strlen(n->moves)*6<=251&&strlen(n->lore1)*6<=251&&strlen(n->lore2)*6<=251);
            if(fusions){
                const FusionDef *d=fusionDef(i);
                assert(fusionRecipeIndex(d->a,d->b)==i);
                assert(strlen(d->name)*12+36<=251);
            }
        }
        assert(seen==count);
    }
    puts("55 bestiary entries: text bounds, recipe mapping, navigation and final page passed.");
}

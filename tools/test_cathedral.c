#include <assert.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#define MAP_COLS 56
#define MAP_ROWS 36
#define TILE_SIZE 20
static char MAPS[4][MAP_ROWS][MAP_COLS+1];
static void mapRect(int m,int a,int b,int c,int d,char t){for(int y=b;y<=d;y++)for(int x=a;x<=c;x++)MAPS[m][y][x]=t;}
#include "../source/ground_zero_map.h"
#include "../source/cathedral_map.h"
#define BESTIARY_PER_PAGE 2
typedef struct {const char *moves,*lore1,*lore2;} BestiaryNotes;
#include "../source/cathedral_ranks.h"
static bool blocked(int x,int y){return x<0||x>=MAP_COLS||y<0||y>=MAP_ROWS||strchr("#WCBS PTFVUJKHLNOA",MAPS[3][y][x])!=NULL;}
int main(void){
  for(int y=0;y<MAP_ROWS;y++)for(int x=0;x<MAP_COLS;x++)MAPS[3][y][x]=(x==0||y==0||x==MAP_COLS-1||y==MAP_ROWS-1)?'#':'.';
  buildCathedral();bool seen[MAP_ROWS][MAP_COLS]={0};
  int q[MAP_ROWS*MAP_COLS],head=0,tail=0;assert(!blocked(27,31));q[tail++]=31*MAP_COLS+27;seen[31][27]=true;
  int dx[]={1,-1,0,0},dy[]={0,0,1,-1};
  while(head<tail){int pos=q[head++],x=pos%MAP_COLS,y=pos/MAP_COLS;for(int d=0;d<4;d++){int a=x+dx[d],b=y+dy[d];if(!blocked(a,b)&&!seen[b][a]){seen[b][a]=true;q[tail++]=b*MAP_COLS+a;}}}
  for(int y=1;y<MAP_ROWS-1;y++)for(int x=1;x<MAP_COLS-1;x++){if(!blocked(x,y))assert(seen[y][x]);if(MAPS[3][y][x]=='O'||MAPS[3][y][x]=='C'){bool access=false;for(int d=0;d<4;d++)access|=seen[y+dy[d]][x+dx[d]];assert(access);}}
  for(int i=0;i<CAT_LOG_COUNT;i++){assert(cathedralLogs[i].archiveId==GZ_LOG_COUNT+i);assert(MAPS[3][cathedralLogs[i].r][cathedralLogs[i].c]=='O');}
  for(int w=1;w<20;w++){int cap=w>4?4:w;assert(cultRankForWave(w,0,false,true)==cap);for(int r=0;r<100;r++){int rank=cultRankForWave(w,r,false,false);assert(rank>=1&&rank<=cap);}assert(cultRankForWave(w,0,true,false)==5);}
  printf("Cathedral: %d connected walkable tiles, every note and crate reachable, five ranks passed.\n",tail);
}

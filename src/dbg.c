#include "game.c"
static uint32_t fb[SW*SH]; static Input in;
static void step(int n){for(int i=0;i<n;i++){game_frame(&in,1/60.f,fb);memset(in.pressed,0,256);in.lmbp=in.rmbp=0;}}
static void click(int x,int y){in.mx=x;in.my=y;in.lmb=1;in.lmbp=1;step(1);in.lmb=0;step(1);}
int main(){ srand(9); game_init(); newGame(1); step(5);
 int px=(int)S.px,py=(int)S.py; S.obj[py-1][px+1]=O_CAULDRON;
 addItem(I_BOTTLE,5); addItem(I_BERRY,9); addItem(I_MUSHROOM,3);
 printf("station %d mats %d\n", stationOk(ST_CAULDRON), hasMats(&RC[0]));
 int list[32]; int n=recipesIn(C_MAGIC,list); printf("magic n=%d first=%s\n", n, IT[RC[list[0]].out].name);
 printf("mats heal %d\n", hasMats(&RC[list[0]]));
 catSelPending=C_MAGIC; openInventory(0); step(3); printf("catSel %d recSel %s\n", catSel, IT[RC[recSel].out].name);
 click(320, DET_Y+104); printf("craftLeft %d\n", craftLeft); step(120); printf("heal %d\n", countItem(I_POT_HEAL)); }

#include "game.c"
static uint32_t fb[SW*SH]; static Input in;
int main(){ remove(SAVEFILE); srand(9); game_init(); for(int i=0;i<20;i++) game_frame(&in,1/60.f,fb);
 newGame(1); for(int i=0;i<10;i++) game_frame(&in,1/60.f,fb);
 memset(S.inv,0,sizeof S.inv); addItem(I_KINGSWORD,1); S.sel=0; printf("dmg %d tool %d\n", weaponDmg(I_KINGSWORD), IT[I_KINGSWORD].tool);
 Mob *b=spawnBoss(S.px+1.2f,S.py); S.hp=50; float h=b->hp; doAttack(b); printf("hit: %.0f -> %.0f, hp %.1f\n",h,b->hp,S.hp);}

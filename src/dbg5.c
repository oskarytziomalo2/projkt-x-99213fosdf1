#include "game.c"
static uint32_t fb[SW*SH]; static Input in;
int main(){ remove(SAVEFILE); srand(9); game_init(); for(int i=0;i<20;i++) game_frame(&in,1/60.f,fb);
 newGame(1); for(int i=0;i<10;i++) game_frame(&in,1/60.f,fb); S.hp=0;
 for(int i=0;i<5;i++){ game_frame(&in,1/60.f,fb); printf("f%d mode %d hp %.1f dead %.1f sleep %.2f\n",i,mode,S.hp,playerDeadT,sleepFade);} 
 int g=0; for(int k=0;k<MAXGRAVE;k++) g+=S.graves[k].used; printf("graves %d\n",g);
 for(int i=0;i<60*6;i++) game_frame(&in,1/60.f,fb); printf("after mode %d hp %.0f dead %.1f\n",mode,S.hp,playerDeadT);}

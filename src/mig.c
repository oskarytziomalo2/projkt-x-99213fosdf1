#include "game.c"
static uint32_t fb[SW*SH]; static Input in;
int main(){ game_init(); checkSave(); printf("hasSave=%d\n", hasSave); int ok = loadGame();
 int ents=0,vil=0,isl=0; for(int y=0;y<SURF;y++)for(int x=0;x<WW;x++) if(S.obj[y][x]==O_CAVEDOWN) ents++;
 for(int k=0;k<S.nst;k++){ if(S.st[k].type==SR_VILLAGE)vil++; if(S.st[k].type==SR_ISLAND)isl++; }
 int ks=0; for(int i=0;i<NINV;i++) if(S.inv[i].item==I_KINGSWORD) ks=1;
 printf("load=%d day=%d quest=%d (%s) pos %.1f %.1f level %d bed %d kingsword %d entrances %d villages %d islands %d msg=%s\n", ok, S.day, S.quest, S.quest < NQ ? QS[S.quest].text : "-", S.px, S.py, S.level, S.hasBed, ks, ents, vil, isl, msg);
 mode = MODE_PLAY; for(int i=0;i<300;i++) game_frame(&in,1/60.f,fb); saveGame(); memset(&S,0,sizeof S); ok=loadGame(); printf("resave/load=%d day=%d\n", ok, S.day); }

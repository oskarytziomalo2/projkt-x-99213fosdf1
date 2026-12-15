#include "game.c"
static uint32_t fb[SW*SH]; static Input in;
int main(){ remove(SAVEFILE); srand(9); game_init(); for(int i=0;i<20;i++) game_frame(&in,1/60.f,fb);
 newGame(1); S.time=0.3f; memset(S.inv,0,sizeof S.inv); addItem(I_MAP,1);
 for(int k=0;k<400;k++){ in.down['D']=k<200; in.down['S']=k>=200; game_frame(&in,1/60.f,fb);} memset(in.down,0,sizeof in.down);
 for(int k=0;k<5;k++) game_frame(&in,1/60.f,fb);
 FILE*f=fopen("/tmp/hud.ppm","wb"); fprintf(f,"P6 %d %d 255\n",SW,SH); for(int i=0;i<SW*SH;i++){unsigned char c[3]={fb[i]>>16,fb[i]>>8,fb[i]}; fwrite(c,3,1,f);} fclose(f);
 in.pressed['M']=1; game_frame(&in,1/60.f,fb); in.pressed['M']=0; game_frame(&in,1/60.f,fb);
 f=fopen("/tmp/map.ppm","wb"); fprintf(f,"P6 %d %d 255\n",SW,SH); for(int i=0;i<SW*SH;i++){unsigned char c[3]={fb[i]>>16,fb[i]>>8,fb[i]}; fwrite(c,3,1,f);} fclose(f);}

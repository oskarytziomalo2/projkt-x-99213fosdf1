#include "game.c"
#include <time.h>
static uint32_t fb[SW*SH]; static Input in;
static double now(){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
int main(){ srand(1); game_init(); newGame(1); 
 int px=(int)S.px,py=(int)S.py; for(int k=0;k<20;k++){int x=px-10+k,y=py+3; S.obj[y][x]=O_TORCH;} S.obj[py-3][px]=O_CAMPFIRE;
 for(int k=0;k<30;k++) spawnMob(M_ZOMBIE,S.px+5+k%6,S.py-5+k/6);
 const char*lab[2]={"day","night"};
 for(int n=0;n<2;n++){ S.time=n?0.8f:0.3f; double t0=now(); for(int f=0;f<300;f++){ in.down['D']=f%60<30; game_frame(&in,1/60.f,fb);} printf("%s: %.2f ms/frame\n",lab[n],(now()-t0)/300*1000);} 
 S.rain=1; double t0=now(); for(int f=0;f<300;f++) game_frame(&in,1/60.f,fb); printf("night+rain: %.2f ms/frame\n",(now()-t0)/300*1000);
 in.pressed['C']=1; game_frame(&in,1/60.f,fb); t0=now(); for(int f=0;f<300;f++) game_frame(&in,1/60.f,fb); printf("inventory: %.2f ms/frame\n",(now()-t0)/300*1000);}

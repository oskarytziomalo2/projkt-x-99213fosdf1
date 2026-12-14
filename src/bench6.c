#include "game.c"
#include <time.h>
static uint32_t fb[SW*SH]; static Input in;
static double now(){ struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return t.tv_sec+t.tv_nsec*1e-9; }
int main(){ srand(1); game_init(); newGame(1);
 int best=-1,bx=0,by=0; for(int y=CAVE0+10;y<WH-10;y+=3)for(int x=10;x<WW-10;x+=3){ int c=0; for(int j=-10;j<=10;j+=2)for(int i=-18;i<=18;i+=2) if(S.ground[y+j][x+i]==G_LAVA) c++; if(c>best&&S.obj[y][x]!=O_CAVEROCK){best=c;bx=x;by=y;} }
 S.px=bx+.5f; S.py=by+.5f; mode=MODE_PLAY; for(int i=0;i<9;i++) if(!S.inv[i].item){S.inv[i].item=I_TORCH;S.inv[i].cnt=9;S.sel=i;break;}
 for(int i=0;i<60;i++) game_frame(&in,1/60.f,fb);
 double t0=now(), worst=0; for(int i=0;i<600;i++){ double a=now(); game_frame(&in,1/60.f,fb); double d=now()-a; if(d>worst)worst=d; }
 printf("cave lava(%d) avg %.2f ms worst %.2f ms\n", best, (now()-t0)/600*1000, worst*1000);
 S.px=S.spawnX; S.py=S.spawnY; S.time=0.8f; for(int i=0;i<60;i++) game_frame(&in,1/60.f,fb);
 t0=now(); worst=0; for(int i=0;i<600;i++){ double a=now(); game_frame(&in,1/60.f,fb); double d=now()-a; if(d>worst)worst=d; }
 printf("surface night avg %.2f ms worst %.2f ms\n", (now()-t0)/600*1000, worst*1000);
 S.px=bx+.5f; S.py=by+.5f; S.time=0.3f; for(int i=0;i<30;i++) game_frame(&in,1/60.f,fb);
 FILE *f=fopen("shots/bench_lava.ppm","wb"); fprintf(f,"P6 %d %d 255\n",SW,SH); for(int i=0;i<SW*SH;i++){unsigned char c[3]={fb[i]>>16,fb[i]>>8,fb[i]}; fwrite(c,3,1,f);} fclose(f); }

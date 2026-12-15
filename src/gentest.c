#include "game.c"
int main(){ genTextures(); for(int s=1;s<=4;s++){ S.rng=s; genWorld(s*7919); int c[G_COUNT]={0}; for(int y=0;y<WH;y++)for(int x=0;x<WW;x++)c[S.ground[y][x]]++;
 int land=0; for(int g=0;g<G_COUNT;g++) if(walkGround(g)) land+=c[g];
 printf("seed %d land %d%% grass %d forest %d sand %d desert %d snow %d stone %d | ", s, land*100/(WW*WH), c[0],c[1],c[2],c[3],c[4],c[5]);
 int oc[O_COUNT]={0}; for(int y=0;y<WH;y++)for(int x=0;x<WW;x++)oc[S.obj[y][x]]++; printf("iron %d gold %d dia %d\n", oc[O_IRON],oc[O_GOLD],oc[O_DIAMOND]); } }

#include "game.c"
#include <time.h>
static uint32_t fb[SW*SH]; static Input in;
static void shot(const char*n){char p[128];snprintf(p,128,"/tmp/t58/%s.ppm",n);FILE*f=fopen(p,"wb");fprintf(f,"P6 %d %d 255\n",SW,SH);for(int i=0;i<SW*SH;i++){unsigned char c[3]={fb[i]>>16,fb[i]>>8,fb[i]};fwrite(c,3,1,f);}fclose(f);}
static void fr(int n){for(int i=0;i<n;i++){if(mode==MODE_PLAY)S.hp=maxHp();game_frame(&in,1/60.f,fb);memset(in.pressed,0,sizeof in.pressed);in.lmbp=in.rmbp=0;in.ntext=0;}}
static double now(){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static int ngen(){int n=0;for(int j=0;j<NREG;j++)for(int i=0;i<NREG;i++)n+=S.regionGen[j][i];return n;}
static void mapPpm(const char*n){ FILE*f=fopen(n,"wb"); int D=4; fprintf(f,"P6 %d %d 255\n",WW/D,SURF/D); for(int y=0;y<SURF;y+=D)for(int x=0;x<WW;x+=D){uint32_t c=S.regionGen[y/RS][x/RS]?GCOL[S.ground[y][x]]:0x101010; unsigned char b[3]={c>>16,c>>8,c}; fwrite(b,3,1,f);} fclose(f);}
int main(int argc,char**argv){ srand(3); game_init();
 double t0=now(); newGame(1); double t1=now();
 printf("new world: %.0f ms, regions=%d spawn=%.0f,%.0f ground=%s nst=%d\n",(t1-t0)*1000,ngen(),S.spawnX,S.spawnY,GNAME[S.ground[(int)S.py][(int)S.px]],S.nst);
 fr(5); S.weatherT=9999; S.meteorCd=9999; for(int i=0;i<MAXMOB;i++)S.mob[i].type=0;
 /* time generating each region */
 double worst=0; for(int ry=0;ry<NREG;ry++)for(int rx=0;rx<NREG;rx++) if(!S.regionGen[ry][rx]){ double a=now(); genRegion(rx,ry); double b=now(); if(b-a>worst)worst=b-a; }
 printf("all regions: %d, worst region gen %.0f ms, nst=%d\n",ngen(),worst*1000,S.nst);
 int chests=0; for(int i=0;i<MAXCHEST;i++)chests+=S.chest[i].used; int cnt[32]={0}; for(int k=0;k<S.nst;k++)cnt[S.st[k].type]++;
 printf("chests=%d villages=%d dungeons=%d ships=%d islands=%d\n",chests,cnt[SR_VILLAGE],cnt[SR_DUNGEON],cnt[SR_SHIP],cnt[SR_ISLAND]);
 int g[G_COUNT]={0}; for(int y=0;y<SURF;y+=2)for(int x=0;x<WW;x+=2)g[S.ground[y][x]]++; int land=0,tot=0; for(int k=0;k<G_COUNT;k++){tot+=g[k]; if(walkGround(k))land+=g[k];} printf("land %.0f%%\n",land*100.0/tot);
 int caveOpen=0; for(int y=CAVE0;y<WH;y+=2)for(int x=0;x<WW;x+=2) caveOpen+=S.obj[y][x]!=O_CAVEROCK; printf("cave open %.0f%%\n",caveOpen*100.0/(1000*1000));
 /* seam check: cave rock across region border x=1200 */
 int seam=0; for(int y=CAVE0+800;y<CAVE0+1200;y++) if(S.obj[y][1199]!=O_CAVEROCK && S.obj[y][1200]!=O_CAVEROCK) seam++; printf("open cave tiles crossing border x=1200: %d\n",seam);
 mapPpm("/tmp/t58/world.ppm");
 /* save / load */
 S.day=33; S.px=1500.5f; S.py=700.5f; double a=now(); saveGame(); double b=now(); FILE*f=fopen(curSave,"rb"); fseek(f,0,SEEK_END); long sz=ftell(f); fclose(f);
 uint8_t g0=S.ground[700][1500], o0=S.obj[CAVE0+900][300]; int nst0=S.nst;
 memset(&S,0,sizeof S); double c=now(); int ok=loadGame(); double d=now();
 printf("save %.0f ms size %.1f MB, load ok=%d %.0f ms day=%d regions=%d nst=%d/%d tiles %d %d\n",(b-a)*1000,sz/1048576.0,ok,(d-c)*1000,S.day,ngen(),S.nst,nst0,S.ground[700][1500]==g0,S.obj[CAVE0+900][300]==o0);
 /* fresh world: walk east and see region appear */
 newGame(1); fr(3); for(int i=0;i<MAXMOB;i++)S.mob[i].type=0; int before=ngen();
 S.px=1180; fr(2); printf("walk to x=1180: regions %d -> %d (east gen=%d)\n",before,ngen(),S.regionGen[2][3]);
 S.px=1250; S.py=1000; fr(30); shot("east"); mode=MODE_PLAY; addItem(I_MAP,1); in.pressed['M']=1; fr(2); shot("map0"); in.wheel=-1; fr(1); in.wheel=0; fr(1); in.wheel=-1; fr(1); in.wheel=0; fr(1); shot("map2"); in.pressed[K_ESC]=1; fr(2);
 /* frame time */
 double fa=now(); fr(120); printf("frame %.2f ms\n",(now()-fa)*1000/120);
 return 0; }

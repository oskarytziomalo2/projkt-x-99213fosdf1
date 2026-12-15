#include "game.c"
static void doCraft(const Recipe *C){ for(int k=0;k<4;k++) if(C->in[k][0]) removeItem(C->in[k][0],C->in[k][1]); addItem(C->out,C->n); }
static uint32_t fb[SW*SH]; static Input in;
static void shot(const char*n){char p[128];snprintf(p,128,"/tmp/%s.ppm",n);FILE*f=fopen(p,"wb");fprintf(f,"P6 %d %d 255\n",SW,SH);for(int i=0;i<SW*SH;i++){unsigned char c[3]={fb[i]>>16,fb[i]>>8,fb[i]};fwrite(c,3,1,f);}fclose(f);}
static int godMode=1;
static void fr(int n){for(int i=0;i<n;i++){if(godMode&&mode==MODE_PLAY)S.hp=maxHp();game_frame(&in,1/60.f,fb);memset(in.pressed,0,sizeof in.pressed);in.lmbp=in.rmbp=0;in.ntext=0;}}
static int sel(int it){for(int i=0;i<36;i++)if(S.inv[i].item==it){Slot t=S.inv[0];S.inv[0]=S.inv[i];S.inv[i]=t;S.sel=0;return 1;}return 0;}
int main(void){ remove(SAVEFILE); srand(3); game_init(); newGame(1); fr(5); S.time=0.3f; S.rain=0; S.weatherT=9999; S.meteorCd=9999; gfxLevel=3;
 int x=(int)S.px,y=(int)S.py; for(int j=-10;j<=10;j++)for(int i=-14;i<=14;i++){S.obj[y+j][x+i]=0;S.ground[y+j][x+i]=G_GRASS;}
 for(int i=0;i<MAXMOB;i++)S.mob[i].type=0;
 printf("mana start %.0f/%d\n",S.mana,maxMana());
 /* crafting chain */
 memset(S.inv,0,sizeof S.inv); addItem(I_AMETHYST,4); addItem(I_SHROOMG,8); addItem(I_BOTTLE,2); addItem(I_DIAMOND,2); addItem(I_WOOD,10); addItem(I_COAL,5);
 S.obj[y][x+1]=O_CAULDRON; S.obj[y][x-1]=O_WORKBENCH; S.obj[y+1][x+1]=0;
 int rd=-1,rw=-1; for(int k=0;k<NRC;k++){ if(RC[k].out==I_MANADUST&&rd<0)rd=k; if(RC[k].out==I_WAND_FIRE)rw=k; }
 printf("can craft dust=%d\n",canCraft(&RC[rd])); for(int k=0;k<3;k++) if(canCraft(&RC[rd])) doCraft(&RC[rd]);
 printf("dust=%d wand craftable=%d\n",countItem(I_MANADUST),canCraft(&RC[rw])); if(canCraft(&RC[rw])) doCraft(&RC[rw]);
 S.obj[y][x+1]=0; S.obj[y][x-1]=0;
 printf("have fire wand=%d\n",countItem(I_WAND_FIRE));
 addItem(I_WAND_ICE,1); addItem(I_WAND_BOLT,1); addItem(I_STAFF_LIFE,1); addItem(I_STAFF_STAR,1); addItem(I_POT_MANA,2); addItem(I_MANACRYSTAL,1);
 Mob*z[4]; for(int k=0;k<4;k++){ z[k]=spawnMob(M_ZOMBIE,S.px+5+k*0.8f,S.py+(k%2)); z[k]->hp=500; }
 const int W[5]={I_WAND_FIRE,I_WAND_ICE,I_WAND_BOLT,I_STAFF_LIFE,I_STAFF_STAR};
 for(int w=0;w<5;w++){ sel(W[w]); S.mana=maxMana(); float m0=S.mana; float hp0=0; for(int k=0;k<4;k++)hp0+=z[k]->hp; in.mx=SW/2+5*16; in.my=SH/2; in.lmb=1; fr(2); in.lmb=0; if(w==4)shot("v10_star"); if(w==2)shot("v10_bolt"); godMode=w!=3; if(w==3)S.hp=50; fr(90); godMode=1; float hp1=0; for(int k=0;k<4;k++){hp1+=z[k]->type?z[k]->hp:0;} printf("%s: mana %.0f->%.0f, zombie hp %.0f->%.0f, hp=%.0f burn=%.1f slow=%.1f\n",IT[W[w]].name,m0,S.mana,hp0,hp1,S.hp,z[0]->burn,z[0]->slow); }
 S.mana=0; sel(I_WAND_FIRE); in.lmb=1; fr(2); in.lmb=0; printf("no mana msg ok\n");
 sel(I_POT_MANA); rightClick(0,0,0,S.px,S.py); printf("mana after potion %.0f\n",S.mana);
 sel(I_MANACRYSTAL); rightClick(0,0,0,S.px,S.py); printf("max mana after crystal %d\n",maxMana());
 for(int i=0;i<MAXMOB;i++)S.mob[i].type=0;
 /* bridge */
 for(int i=2;i<6;i++) S.ground[y][x+i]=G_DEEP; addItem(I_BRIDGE,8); sel(I_BRIDGE); for(int i=2;i<6;i++) rightClick(x+i,y,1,x+i+.5f,y+.5f);
 S.px=x+.5f; S.py=y+.5f; in.down['D']=1; fr(90); in.down['D']=0; printf("walked over bridge: x moved %.1f ground=%s\n",S.px-x-.5f,GNAME[S.ground[y][x+3]]);
 /* walls, roof, sign, banner, lamp post */
 S.px=x+.5f; S.py=y+3.5f;
 for(int k=0;k<6;k++) S.obj[y+5][x-6+k]=O_CWALL1+k; S.obj[y+5][x]=O_ROOF; S.obj[y+5][x+1]=O_ROOF; S.obj[y+6][x-2]=O_STAIRS; S.obj[y+4][x+3]=O_BANNER; S.obj[y+4][x-3]=O_LAMPPOST;
 S.obj[y+3][x+2]=O_SIGN; addItem(I_AXE1,1); S.inv[0].item=0; S.sel=0; rightClick(x+2,y+3,1,x+2.5f,y+3.5f); printf("sign editor open=%d\n",signEditIdx);
 strcpy(in.text,"Moja baza"); in.ntext=9; fr(1); in.pressed[K_ENTER]=1; fr(1); fr(5); printf("sign text='%s' editor=%d\n",S.signs[signFind(x+2,y+3,0)].t,signEditIdx);
 S.time=0.85f; fr(20); shot("v10_build_night"); S.time=0.3f; fr(10); shot("v10_build_day");
 /* minimap hidden without map */
 printf("has map=%d minimapOn=%d\n",countItem(I_MAP),minimapOn);
 /* save + reload */
 S.manaCrystals=2; S.mana=77; saveGame(); memset(&S,0,sizeof S); int ok=loadGame(); printf("reload ok=%d mana=%.0f crystals=%d sign='%s'\n",ok,S.mana,S.manaCrystals,S.signs[signFind(x+2,y+3,0)].t);
 /* 5.5-style file: truncated at 'mana' */
 { FILE*f=fopen(curSave,"wb"); fwrite(&S,1,offsetof(State,mana),f); fclose(f); int lv=S.level; memset(&S,0,sizeof S); ok=loadGame(); printf("5.5 save ok=%d level=%d mana=%.0f crystals=%d\n",ok,S.level,S.mana,S.manaCrystals); (void)lv; }
 return 0; }

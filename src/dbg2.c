#include "game.c"
static uint32_t fb[SW*SH]; static Input in;
static void step(int n){for(int i=0;i<n;i++){game_frame(&in,1/60.f,fb);memset(in.pressed,0,256);in.lmbp=in.rmbp=0;}}
static void selectItem(int it){for(int i=0;i<NINV;i++) if(S.inv[i].item==it){ if(i>=9){Slot t=S.inv[8];S.inv[8]=S.inv[i];S.inv[i]=t;S.sel=8;} else S.sel=i; return;}}
int main(){ srand(9); game_init(); newGame(1); step(5);
 addItem(I_POT_SPEED,1); addItem(I_ACC_WIND,1); addItem(I_POT_NIGHT,1);
 in.mx=SW/2+60; in.my=SH/2-60;
 selectItem(I_POT_SPEED); in.rmbp=1; step(2); printf("mode %d speed %.0f\n", mode, S.eff[EF_SPEED]);
 selectItem(I_ACC_WIND); in.rmbp=1; step(2); printf("acc %s\n", IT[S.acc.item].name);
 selectItem(I_POT_NIGHT); in.rmbp=1; step(2); printf("night %.0f bottles %d\n", S.eff[EF_NIGHT], countItem(I_BOTTLE)); }

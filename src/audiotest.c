#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "audio.c"
int main(){ FILE*f=fopen("shots/music.wav","wb"); int secs=0; int moods[4]={1,2,3,0}; int total=AR*20*4;
 int hdr[11]; fwrite("RIFF",1,4,f); int sz=36+total*2; fwrite(&sz,4,1,f); fwrite("WAVEfmt ",1,8,f); int v=16; fwrite(&v,4,1,f); short s=1; fwrite(&s,2,1,f); fwrite(&s,2,1,f); v=AR; fwrite(&v,4,1,f); v=AR*2; fwrite(&v,4,1,f); s=2; fwrite(&s,2,1,f); s=16; fwrite(&s,2,1,f); fwrite("data",1,4,f); v=total*2; fwrite(&v,4,1,f);
 int16_t buf[1024]; for(int m=0;m<4;m++){ musicMood=moods[m]; double sq=0; int pk=0; for(int k=0;k<AR*20/1024;k++){ audio_render(buf,1024); for(int i=0;i<1024;i++){ sq+=buf[i]*(double)buf[i]; if(abs(buf[i])>pk)pk=abs(buf[i]);} fwrite(buf,2,1024,f);} printf("mood %d rms %.0f peak %d\n",moods[m],sqrt(sq/(AR*20/1024*1024)),pk);} fclose(f);(void)hdr;(void)secs;}

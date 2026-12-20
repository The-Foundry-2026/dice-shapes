// IDLA as a "shape test" for PRNGs. Same internal-DLA process as idla.c; the step
// direction comes from 2 bits of a chosen generator. Usage: ./gallery GEN N out.ppm [SEED]
// A walk longer than CAP steps is declared stuck and the run stops there.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define L 2400
#define CAP 50000000L
static unsigned char occ[L*L], rot[L*L];
static unsigned long long s64=88172645463325252ULL; static unsigned int s32=12345; static unsigned long long j48;
static int gen;
static const char*names[]={"xorshift64-high","glibc-rand_r-low2","lcg32-NR-low2","lcg32-NR-high2","java-nextInt-low2","randu-high2","minstd-high2","lcg32-bits16-17","java-nextInt(4)"};
static int dir(void){
  switch(gen){
  case 0: s64^=s64<<13;s64^=s64>>7;s64^=s64<<17; return (s64>>32)&3;
  case 1: return rand_r(&s32)&3;
  case 2: s32=s32*1664525u+1013904223u; return s32&3;
  case 3: s32=s32*1664525u+1013904223u; return s32>>30;
  case 4: j48=(j48*0x5DEECE66DULL+0xBULL)&((1ULL<<48)-1); return (int)(j48>>16)&3; // (int)(seed>>>16) & 3
  case 5: s32=(s32*65539u)&0x7fffffffu; return (s32>>29)&3;           // RANDU, top 2 of 31 bits
  case 6: s32=(unsigned)(((unsigned long long)s32*16807ULL)%2147483647ULL); return (s32>>29)&3; // MINSTD
  case 7: s32=s32*1664525u+1013904223u; return (s32>>16)&3;
  case 8: j48=(j48*0x5DEECE66DULL+0xBULL)&((1ULL<<48)-1); return (int)(j48>>46)&3; // nextInt(4): top 2 bits of next(31)
  } return 0;
}
int main(int argc,char**argv){
  gen=atoi(argv[1]); long N=atol(argv[2]); int dx[4]={1,0,-1,0}, dy[4]={0,1,0,-1}, c=L/2;
  j48=(12345ULL^0x5DEECE66DULL)&((1ULL<<48)-1); if(gen==5||gen==6) s32=12345;
  if(argc>4){ unsigned v=(unsigned)atol(argv[4]); s32=v|1; s64^=(unsigned long long)v*0x9E3779B97F4A7C15ULL; j48=((unsigned long long)v^0x5DEECE66DULL)&((1ULL<<48)-1); }
  double rout2=0; long n, stuck=0; int R=0;
  for(n=1;n<=N;n++){
    int x=c,y=c; long steps=0;
    while(occ[y*L+x]){ int i=y*L+x,d=dir(); rot[i]=d; x+=dx[d]; y+=dy[d];
      if(x<1||y<1||x>=L-1||y>=L-1){stuck=-1;break;} if(++steps>CAP){stuck=1;break;} }
    if(stuck) break;
    occ[y*L+x]=1; double d2=(double)(x-c)*(x-c)+(double)(y-c)*(y-c); if(d2>rout2) rout2=d2;
  }
  n--; R=(int)sqrt(rout2)+2; double rin2=1e18;
  for(int j=c-R;j<=c+R;j++)for(int k=c-R;k<=c+R;k++) if(!occ[j*L+k]){double e=(double)(j-c)*(j-c)+(double)(k-c)*(k-c); if(e<rin2) rin2=e;}
  int xmin=L,xmax=0,ymin=L,ymax=0; for(int j=c-R;j<=c+R;j++)for(int k=c-R;k<=c+R;k++) if(occ[j*L+k]){if(k<xmin)xmin=k;if(k>xmax)xmax=k;if(j<ymin)ymin=j;if(j>ymax)ymax=j;}
  double area_box=(double)(xmax-xmin+1)*(ymax-ymin+1);
  printf("%-20s n=%ld %s r=%.1f rin=%.1f rout=%.1f width=%.1f fill_of_bbox=%.3f (disk=0.785, square=1)\n",names[gen],n,
    stuck==1?"STUCK":stuck==-1?"ESCAPED-GRID":"ok", sqrt(n/M_PI),sqrt(rin2),sqrt(rout2),sqrt(rout2)-sqrt(rin2), n/area_box);
  if(argc>3){ FILE*f=fopen(argv[3],"wb"); int W=2*R+1; fprintf(f,"P6 %d %d 255\n",W,W);
    unsigned char pal[5][3]={{14,14,22},{232,90,60},{240,200,80},{60,140,200},{120,200,140}};
    for(int j=c+R;j>=c-R;j--)for(int k=c-R;k<=c+R;k++){int i=j*L+k; fwrite(occ[i]?pal[1+rot[i]]:pal[0],1,3,f);} fclose(f);}
}

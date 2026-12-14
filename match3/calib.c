#include <stdio.h>
#include <stdlib.h>
#include "logic.h"
static void resolve(Game *g){Mask m;int c=1;while(lg_phase(g,c++,m)>0)lg_gravity(g);}
static int play(Game *g,int greedy){int bx=-1,by=0,bx2=0,by2=0,best=-1,x,y,d;
 for(y=0;y<BH;y++)for(x=0;x<BW;x++)for(d=0;d<2;d++){int x2=x+(d==0),y2=y+(d==1);Game t;if(x2>=BW||y2>=BH)continue;t=*g;t.rng=1;
 if(!lg_swap(&t,x,y,x2,y2))continue;resolve(&t);{int sc=greedy?t.score:rand();if(sc>best){best=sc;bx=x;by=y;bx2=x2;by2=y2;}}}
 if(bx<0)return 0;lg_swap(g,bx,by,bx2,by2);resolve(g);return 1;}
int main(void){int nt,mv,mode;for(nt=5;nt<=6;nt++)for(mv=20;mv<=25;mv+=5)for(mode=0;mode<2;mode++){
 int i,N=300,s[300];long tot=0;for(i=0;i<N;i++){Game g;lg_start_level(&g,1,99+i*7);g.ntypes=nt;g.moves_left=mv;g.target=1<<30;
 while(g.moves_left>0){if(!lg_find_move(&g,NULL))lg_shuffle(&g);play(&g,mode);}s[i]=g.score;tot+=g.score;}
 {int j,k;for(j=1;j<N;j++){int v=s[j];k=j-1;while(k>=0&&s[k]>v){s[k+1]=s[k];k--;}s[k+1]=v;}
 printf("%d Farben %d Zuege %-7s: Median %5d  P25 %5d  P75 %5d\n",nt,mv,mode?"gierig":"zufall",s[N/2],s[N/4],s[3*N/4]);}}}

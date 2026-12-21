#include "api.h"
#include "../timing.h"
#include "net.h"
int main(void){
 reset();
 History a={0},b={0};
 a.count=16;
 for(int i=0;i<16;i++){
  a.runs[i].enc=10000+i;
  a.runs[i].boss[2].points[4]=1999999999;
 }
 if(encode(&a)>9000||!decode(out,&b)||b.count!=16||b.runs[15].boss[2].points[4]!=1999999999)return 1;
 if(decode("1,2,3;",&b)||decode("abc",&b)||decode("2000000000,",&b))return 2;
 int delay=500;
 for(int i=0;i<8;i++)if(retry(&delay,0,0)!=(i<4?500<<i:8000))return 3;
 if(retry(&delay,1,0)!=450||delay!=500||retry(&delay,2,0)!=1500)return 4;
 if(summarize(&hist).best!=NONE)return 5;
 hist.count=4;
 for(int i=0;i<4;i++){
  Run*r=hist.runs+i;
  r->enc=i?9000000+i*500000:100;
  for(int j=0;j<3;j++){r->boss[j].result=1;r->boss[j].points[j?5:3]=1;}
  r->boss[2].end=r->enc+450000+i*1000;
 }
 hist.runs[3].boss[2].result=2;
 Summary s=summarize(&hist);
 if(s.attempts!=3||s.full!=2||s.caps[0]!=3||s.caps[2]!=2||s.best!=466000||s.average!=466500)return 6;
 return 0;
}

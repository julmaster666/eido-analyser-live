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
 return 0;
}

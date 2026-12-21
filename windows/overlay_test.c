#include <string.h>
typedef unsigned D;
#define OK 0xc3e457u
#define WHITE 0xf9f6f1u
#include "mask.h"
int main(void){
 static D pixels[HW*HH];
 const int center=HW*17+10;
 pixels[center]=0xffffff;
 compose(pixels);
 for(int i=0;i<HW*HH;i++){
  int x=i%HW,y=i/HW;
  if((x<9||x>11||y<16||y>18)&&pixels[i])return 1;
 }
 return pixels[center]>>24!=255||pixels[center+1]>>24!=195;
}

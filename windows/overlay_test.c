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
 if(pixels[center]!=0xffffffffu)return 2;
 int bottom=HW*35+10;
 memset(pixels,0,sizeof pixels);pixels[bottom]=0xffffff;
 compose(pixels);
 if(pixels[bottom]!=0xffffe69du)return 3;
 if(pixels[bottom+1]>>24!=235)return 4;
 static D dest[HW*HH*2];
 pixels[0]=0xffffffffu;pixels[HW*HH-1]=0xffabcdef;
 for(int k=0;k<4;k++){
  int w=HW*scales[k]/100,h=HH*scales[k]/100;
  dest[w*h]=123;
  resizeHud(dest,pixels,w,h);
  if(dest[0]!=pixels[0]||dest[w*h-1]!=pixels[HW*HH-1]||dest[w*h]!=123)return 5;
  if(!k&&memcmp(dest,pixels,sizeof pixels))return 6;
 }
 return 0;
}

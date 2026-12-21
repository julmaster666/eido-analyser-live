// Grayscale glyph mask -> premultiplied BGRA, transparent outside the text.
#define HW 364
#define HH 108
static unsigned char mask[HW*HH];
static void compose(D*p){
 for(int i=0;i<HW*HH;i++)mask[i]=(unsigned char)(p[i]&255);
 memset(p,0,HW*HH*4);
 for(int y=1;y<HH-1;y++)for(int x=1;x<HW-1;x++){
  int i=y*HW+x,v=mask[i],outline=0;
  for(int j=-1;j<=1;j++)for(int k=-1;k<=1;k++){
   int m=mask[i+j*HW+k];if(m>outline)outline=m;
  }
  if(!outline)continue;
  unsigned a=v+((255-v)*outline*235)/(255*255);
  D tint=(y<29|| (y>=53&&y<79))?0xffffffu:0x9de6ffu;
  unsigned red=(tint&255)*v/255,green=((tint>>8)&255)*v/255,blue=((tint>>16)&255)*v/255;
  p[i]=(a<<24)|(red<<16)|(green<<8)|blue;
 }
}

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
// Interpolate premultiplied BGRA, preserving transparent edges.
static const int scales[]={100,120,140,80};
static D mixPixel(D a,D b,D w){
 const D rb=0x00ff00ff;
 return ((((a&rb)*(256-w)+(b&rb)*w)>>8)&rb) |
  (((a>>8&rb)*(256-w)+(b>>8&rb)*w)&0xff00ff00);
}
static void resizeHud(D*dst,const D*src,int width,int height){
 for(int y=0;y<height;y++){
  int v=y*(HH-1)*256/(height-1),row=(v>>8)*HW;
  int next=row+(row<(HH-1)*HW?HW:0);
  for(int x=0;x<width;x++){
   int u=x*(HW-1)*256/(width-1),i=u>>8,j=i+(i<HW-1);
   dst[y*width+x]=mixPixel(mixPixel(src[row+i],src[row+j],u&255),
      mixPixel(src[next+i],src[next+j],u&255),v&255);
  }
 }
}

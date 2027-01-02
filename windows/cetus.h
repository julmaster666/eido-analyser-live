// Adapted from the dashboard SVG. The EXE contains two indexed landscapes
// and 48 cropped alpha masks of one articulated four-second stride.
enum { SCENE_W=576, SCENE_H=169, LAND_SIZE=768+SCENE_W*SCENE_H, SCENE_X=521, SCENE_Y=105 };
extern const unsigned char cetusArt[];
static const unsigned char *strides[48];
static D landscape[SCENE_H][SCENE_W],inks[256],sceneTint;
static int sceneReady,sceneDay,walkTimer;
static D blendSky(D a,D b,int amount){
 D result=0;
 for(int k=0;k<=16;k+=8)
  result|=((((a>>k)&255)*(255-amount)+((b>>k)&255)*amount+127)/255)<<k;
 return result;
}
static void prepareScene(int day,D sky){
 if(sceneReady&&day==sceneDay&&sky==sceneTint)return;
 if(!sceneReady){
  const unsigned char *row=cetusArt+2*LAND_SIZE;
  for(int n=0;n<48;n++){
   strides[n]=row;
   for(int y=0;y<64;y++)row+=2+row[1];
  }
 }
 sceneReady=1;sceneDay=day;sceneTint=sky;
 D paper=((sky&255)<<16)|(sky&0xff00)|((sky>>16)&255);
 const unsigned char *colors=cetusArt+(day?0:LAND_SIZE);
 for(int i=0;i<256;i++)inks[i]=colors[i*3]*65536u+colors[i*3+1]*256u+colors[i*3+2];
 for(int y=0;y<SCENE_H;y++)for(int x=0;x<SCENE_W;x++){
  int fade=x<300?x*255/300:255;
  if(x>539)fade=fade*(SCENE_W-1-x)/36;
  if(y<8)fade=fade*y/8;
  if(y>151)fade=fade*(168-y)/17;
  landscape[y][x]=blendSky(paper,inks[colors[768+y*SCENE_W+x]],fade);
 }
}
static void strideFrame(U now){
 // Restore only the band traversed by the silhouette. No allocations per step.
 const unsigned char *source=cetusArt+LAND_SIZE+768;
 for(int y=52;y<121;y++)for(int x=318;x<484;x++)
  landscape[y][x]=inks[source[y*SCENE_W+x]];
 int time=(int)(now%56000),flip=time>=28000,t=flip?56000-time:time;
 int distance=t*168/28000;
 int x=353+distance*9/16;
 int y=85+(distance<85?distance*10/85:(168-distance)*10/83);
 int opacity=t<2800?t*255/2800:t>25200?(28000-t)*255/2800:255;
 const unsigned char *row=strides[(now%4000)*48/4000];
 for(int j=0;j<64;j++){
  int left=*row++,count=*row++,py=y+j-32;
  for(int i=0;i<count;i++){
   int u=left+i,px=x+(flip?31-u:u-32);
   // Lower legs pass behind the near bank, above the waterline.
   int bank=116-(px<401?(401-px)*11/48:(px-401)*12/48);
   if(py<bank)landscape[py][px]=blendSky(landscape[py][px],0x0c1427,row[i]*opacity/255);
  }
  row+=count;
 }
}
static void drawLandscape(H dc){
 D header[10]={40,SCENE_W,(D)-SCENE_H,0x200001};
 prepareScene(phase.day,mix(SURFACE,OK,1));
 if(!phase.day){
  strideFrame(GetTickCount64()+12000);
  if(!walkTimer&&!hidden&&!IsIconic(win)&&!hunting)walkTimer=SetTimer(win,9,83,NULL)!=0;
 }
 StretchDIBits(dc,SCENE_X,SCENE_Y,SCENE_W,SCENE_H,0,0,SCENE_W,SCENE_H,landscape,header,0,0xcc0020);
}
static void stepWalker(void){
 if(!wideHome()||hidden||IsIconic(win)||phase.day||hunting){
  KillTimer(win,9);walkTimer=0;return;
 }
 int area[]={px(pageX()+SCENE_X+316),px(pageY()+SCENE_Y+50),
             px(pageX()+SCENE_X+486),px(pageY()+SCENE_Y+123)};
 InvalidateRect(win,area,0);
}
static int paintWalker(H dc){
 int r[4];
 if(!wideHome()||phase.day||!sceneReady||GetClipBox(dc,r)!=2)return 0;
 int x=pageX()+SCENE_X,y=pageY()+SCENE_Y;
 if(r[0]!=px(x+316)||r[1]!=px(y+50)||r[2]!=px(x+486)||r[3]!=px(y+123))return 0;
 // Use the same filter and pixel origin as the full banner. Only the
 // small moving rectangle is allocated and copied on animation ticks.
 int width=r[2]-r[0],height=r[3]-r[1],ok=0;
 H back=CreateCompatibleDC(dc);
 H image=back?CreateCompatibleBitmap(dc,width*samples(),height*samples()):NULL;
 H old=image?SelectObject(back,image):NULL;
 if(old){
  int state=SaveDC(back);
  if(state){
   mapUi(back);
   SetViewportOrgEx(back,raster(pageX())-r[0]*samples(),raster(pageY())-r[1]*samples(),NULL);
   drawLandscape(back);
   RestoreDC(back,state);
   ok=presentUi(dc,r[0],r[1],width,height,back);
  }
  SelectObject(back,old);
 }
 if(image)DeleteObject(image);
 if(back)DeleteDC(back);
 return ok;
}

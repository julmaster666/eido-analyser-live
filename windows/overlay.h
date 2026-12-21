#include "mask.h"
static H hudFont,hudSmall,hudDigits;
static U reveal;
static int revealX,revealY;
static void crescent(H dc,int x,int y,D color,int shift){
 for(int i=-8;i<=8;i++)for(int k=-8;k<=8;k++)
  if(i*i+k*k<=64&&(i-shift)*(i-shift)+(k+3)*(k+3)>54)SetPixelV(dc,x+i,y+k,color);
}
static void drawOverlay(H target){
 int preview=target!=NULL||placing;
 if(!preview&&(!shown||!hud))return;
 H dc=CreateCompatibleDC(NULL);if(!dc)return;
 D header[11]={40,HW,(D)-HH,0x200001,0};
 H memory=NULL,bmp=CreateDIBSection(dc,header,0,&memory,NULL,0);
 if(!bmp||!memory){if(bmp)DeleteObject(bmp);DeleteDC(dc);return;}
 H saved=SelectObject(dc,bmp);
 if(!saved){DeleteObject(bmp);DeleteDC(dc);return;}
 memset(memory,0,HW*HH*4);SetBkMode(dc,1);
 char s[48];
 int waiting=!preview&&!hunting;
 int ready=(!mode||state==1)&&(mode==2||(local&&fileState==1));
 if(waiting){
  char*statusLabel=mode&&state!=1?(state==2?T("Hôte absent","Host offline"):T("Connexion...","Connecting...")):
   mode==2?T("Connecté","Connected"):fileState==2?T("Lecture...","Reading..."):
   !ready?T("EE.log absent","No EE.log"):mode?T("Hôte","Hosting"):T("Prêt","Ready");
  if(mode&&ready&&online){
   sprintf(s,"%s %d%s",statusLabel,online,online<=4?"/4":"");
   statusLabel=s;
  }
  label(dc,22,4,hudSmall,0xffffff,statusLabel);
  if(showClock){
   sprintf(s,"%s%s %s",phase.observed?"":"~ ",phase.day?T("Nuit dans","Night in"):T("Jour dans","Dawn in"),countdown);
   label(dc,146,4,hudSmall,0xffffff,s);
  }
 }else if(preview||hist.count){
  Run*r=preview?NULL:hist.runs+hist.count-1;
  int j=preview?1:r->boss[2].spawn?2:r->boss[1].spawn?1:0;
  Boss*b=preview?NULL:r->boss+j;
  int values[7]={669,12,45,81,23,52,-14};
  if(!preview){
   values[0]=water(b);
   for(int i=1;i<6;i++)values[i]=limb(b,i);
   values[6]=cap(b,j,1);
   static int prevRun,prevBoss,previous[7];
   int changed=prevRun!=r->enc||prevBoss!=j;
   prevRun=r->enc;prevBoss=j;
   if(changed)reveal=0;
   for(int i=0;i<7;i++){
    if(!changed&&previous[i]==NONE&&values[i]!=NONE){
     revealX=i==0?91:i==6?271:5+(i-1)*71;
     revealY=i==0?30:i==6?30:55;
     reveal=GetTickCount64();SetTimer(win,3,20,NULL);
    }
    previous[i]=values[i];
   }
  }
  label(dc,5,3,hudFont,0xffffff,name(j));
  sprintf(s,"Run #%d",preview?4:hist.count-firstRun(&hist));
  label(dc,151,5,hudSmall,0xffffff,s);
  if(showClock&&(preview||!phase.day)){
   crescent(dc,265,14,0xffffff,6);
   label(dc,281,5,hudDigits,0xffffff,preview?"18:42":countdown);
  }
  label(dc,5,30,hudSmall,0xffffff,"Water");
  label(dc,91,30,hudDigits,0xffffff,fmt(values[0]));
  for(int i=1;i<(j?6:4);i++){
   int x=5+(i-1)*71,clip[]={x,55,x+70,77};
   SelectObject(dc,hudDigits);SetTextColor(dc,0xffffff);
   DrawTextA(dc,fmt(values[i]),-1,clip,32|0x8000);
  }
  label(dc,187,30,hudSmall,0xffffff,"Capshot");
  label(dc,271,30,hudDigits,0xffffff,fmt(values[6]));
  if(showLast){
   label(dc,5,80,hudSmall,0xffffff,"Last Limb");
   label(dc,91,80,hudDigits,0xffffff,fmt(preview?242272:lastLimbTime(r,j)));
  }
  if(showShrine&&j){
   int x=showLast?187:5;
   label(dc,x,80,hudSmall,0xffffff,T("Autel","Shrine"));
   label(dc,x+65,80,hudDigits,0xffffff,fmt(preview?10473:shrineTime(r,j)));
  }
 }else label(dc,5,3,hudSmall,0xffffff,T("En attente de la chasse","Waiting for hunt"));
 GdiFlush();compose(memory);
 if(waiting){
  D*p=memory;
  for(int y=-5;y<=5;y++)for(int x=-5;x<=5;x++){
   int d=x*x+y*y;
   if(d<=25)p[(14+y)*HW+11+x]=d>16?0xff10151c:(ready?0xff65e7ac:0xffffbf63);
  }
 }
 if(placing&&!target){
  D*p=memory;for(int i=0;i<HW*HH;i++)if(!p[i])p[i]=0x03000000;
 }
 if(!preview&&reveal){
  U elapsed=GetTickCount64()-reveal;
  if(elapsed<140){
   D gain=124+(D)elapsed*131/140;
   for(int y=revealY;y<revealY+23;y++)for(int x=revealX;x<revealX+70;x++){
    unsigned char*p=(unsigned char*)memory+4*(y*HW+x);
    for(int k=0;k<4;k++)p[k]=(unsigned char)(p[k]*gain/255);
   }
  }
 }
 if(target)GdiAlphaBlend(target,172,433,HW,HH,dc,0,0,HW,HH,0x01000000u|((D)alpha<<16));
 else{
  int size[2]={HW,HH},origin[2]={0,0};unsigned char blend[]={0,0,(unsigned char)alpha,1};
  H scaled=NULL;
  if(scaleIndex){
   int width=HW*scales[scaleIndex]/100,height=HH*scales[scaleIndex]/100;
   header[1]=width;header[2]=(D)-height;
   H pixels=NULL;
   scaled=CreateDIBSection(dc,header,0,&pixels,NULL,0);
   if(scaled&&pixels){
    resizeHud(pixels,memory,width,height);
    if(SelectObject(dc,scaled)){size[0]=width;size[1]=height;}
   }
  }
  UpdateLayeredWindow(hud,NULL,NULL,size,dc,origin,0,blend,2);
  if(scaled){SelectObject(dc,bmp);DeleteObject(scaled);}
 }
 SelectObject(dc,saved);DeleteObject(bmp);DeleteDC(dc);
}
static void renderHud(void){drawOverlay(NULL);}

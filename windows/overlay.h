#include "mask.h"
static H hudFont,hudSmall;
static void renderHud(void){
 if(!shown||!hud)return;
 H dc=CreateCompatibleDC(NULL);if(!dc)return;
 D header[11]={40,HW,(D)-HH,0x200001,0};
 H memory=NULL,bmp=CreateDIBSection(dc,header,0,&memory,NULL,0);
 if(!bmp||!memory){if(bmp)DeleteObject(bmp);DeleteDC(dc);return;}
 H saved=SelectObject(dc,bmp);
 memset(memory,0,HW*HH*4);SetBkMode(dc,1);
 char s[192];
 if(hist.count){
  Run*r=hist.runs+hist.count-1;int j=r->boss[2].spawn?2:r->boss[1].spawn?1:0;
  Boss*b=&r->boss[j];int n=0;while(n<6&&b->points[n])n++;
  int t=b->result?cap(b,j,site):n>1?limb(b,n-1):water(b);
  char part[32]="Water limb";if(b->result)sprintf(part,"Capshot");else if(n>1)sprintf(part,"Limb %d",n);
  if(t==NONE)sprintf(s,"%s   ·   %s",name(j),b->result?result(b->result):T("En attente","Waiting"));
  else sprintf(s,"%s   ·   %s   %s s",name(j),part,fmt(t));
  char row[240];sprintf(row,"#%d   %s",hist.count-firstRun(&hist),s);label(dc,5,5,hudFont,0xffffff,row);
 }else label(dc,5,5,hudFont,0xffffff,T("En attente de la chasse","Waiting for hunt"));
 if(mode&&state!=1)label(dc,5,32,hudSmall,0xffffff,state==2?T("Hôte absent","Host offline"):T("Reconnexion...","Reconnecting..."));
 else if(showClock&&!phase.day){
  sprintf(s,"%s   %s",T("Aube dans","Dawn in"),countdown);
  label(dc,5,32,hudSmall,0xffffff,s);
 }
 GdiFlush();compose(memory);
 int size[2]={HW,HH},origin[2]={0,0};unsigned char blend[]={0,0,(unsigned char)alpha,1};
 UpdateLayeredWindow(hud,NULL,NULL,size,dc,origin,0,blend,2);
 SelectObject(dc,saved);DeleteObject(bmp);DeleteDC(dc);
}

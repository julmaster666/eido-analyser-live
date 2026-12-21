#include "api.h"
#include "../timing.h"
#include "tail.h"
#include "net.h"
static H win,hud,inst,box,buttons[42],font,big,mono;
static int local,english=1,placing,standby=1,saveRuns,theme,shown,autoHud=1,hunting,alpha=255,locked,view=-1,lastSeen,netok;
static int showLast=1,showShrine=1,scaleIndex,online,state,rtt,pendingSummary;
static char info[200];
#define T(a,b) (english?(b):(a))
#define WHITE 0xf9f6f1
static const D colors[5][6]={
 {0x190e09,0x2b1b11,0x412b1b,0x58412a,0xdee674,0xc4ae97},
 {0x121407,0x22250e,0x343c16,0x4a552b,0xb7f16b,0xb5be9b},
 {0x200f14,0x331b23,0x492838,0x674056,0xffb2e3,0xccabbb},
 {0x0d0b0b,0x191717,0x212426,0x314753,0x8bd5f6,0xaebfc7},
 {0x0f1216,0x1d2028,0x253140,0x324962,0x7ec1ff,0xaab9cb}};
#define BASE colors[theme][0]
#define SURFACE colors[theme][1]
#define PANEL colors[theme][2]
#define EDGE colors[theme][3]
#define OK colors[theme][4]
#define DIM colors[theme][5]
#define GOLD 0x7ccaff
static void renderHud(void);
static void redraw(void){InvalidateRect(win,NULL,0);if(shown)renderHud();}
static char* fmt(int t){
 static char strings[24][40];static unsigned at;
 char*s=strings[at++%24];if(t==NONE)return "--";
 int x=t<0?-t:t;
 if(x>=60000)sprintf(s,"%s%d:%02d.%03d",t<0?"-":"",x/60000,x/1000%60,x%1000);
 else sprintf(s,"%s%d.%03d",t<0?"-":"",x/1000,x%1000);
 return s;
}
static void rect(H dc,int x,int y,int w,int h,D color){
 int r[]={x,y,x+w,y+h};H b=CreateSolidBrush(color);FillRect(dc,r,b);DeleteObject(b);
}
static void label(H dc,int x,int y,H f,D color,char*s){
 SelectObject(dc,f);SetTextColor(dc,color);TextOutA(dc,x,y,s,(int)strlen(s));
}
static char* name(int j){return j==0?"Teralyst":j==1?"Gantulyst":"Hydrolyst";}
static char* result(int n){return n==1?"Capture":n==2?T("Abattu","Kill"):T("En cours","In progress");}
#include "../cycle.h"
#include "session.h"
static Phase phase;
static char countdown[32];
static H tiny,medium;
static U copied;
static int copiedId,compact=1,joining,canRead,showClock=1;
#include "desktop.h"
#include "archive.h"
#include "overlay.h"
#include "chrome.h"
#include "panels.h"
typedef struct {D type,id,item,action,flags;H child,dc;int r[4];U data;} DrawItem;
static void button(DrawItem*b){
 int i=b->id,w=b->r[2],h=b->r[3],down=b->flags&1,disabled=b->flags&4;
 int active=(i==40&&showLast)||(i==41&&showShrine)||(i==38&&standby)||(i==8&&placing)||(i==37&&saveRuns)||(i==5&&autoHud)||(i==13&&locked)||(i==19&&showClock)||(i==23&&autoNight)||(i==24&&toTray)||(i==25&&diagnostics);
 active|=(preferences&&((i==32&&!advanced&&!privacy)||(i==22&&advanced)||(i==30&&privacy)));
 if(i==33||i==34){
  rect(b->dc,0,0,w,h,mix(SURFACE,i==34?0x405bee:OK,amount[i]));
  symbol(b->dc,i,w/2,h/2,WHITE);return;
 }
 int primary=(i==2&&!disabled)||i==14||i==21;
 D fill=down?DIM:primary?mix(OK,WHITE,amount[i]):mix(PANEL,EDGE,amount[i]);
 rect(b->dc,0,0,w,h,(i==18||i==9||i==10||i==11)?BASE:SURFACE);
 roundBox(b->dc,0,0,w,h,fill,(b->flags&16)?WHITE:primary||active?OK:EDGE);
 SelectObject(b->dc,font);SetBkMode(b->dc,1);
 SetTextColor(b->dc,primary||down?BASE:active?OK:disabled?0x8c7967:WHITE);
 int r[]={0,0,w,h};
 if(i==18||i==30||i==5){symbol(b->dc,i,17,h/2,active?OK:WHITE);r[0]=21;}
 DrawTextA(b->dc,caption(i),-1,r,1|4|32);
}

static void paint(H w,H dc){
 SetBkMode(dc,1);rect(dc,0,0,960,730,BASE);
 rect(dc,0,0,960,35,SURFACE);rect(dc,0,35,960,1,EDGE);
 DrawIconEx(dc,14,7,appIcon,21,21,0,NULL,3);
 label(dc,46,8,tiny,WHITE,"Eido Analyser");
 label(dc,151,8,tiny,DIM,VERSION);
 SetViewportOrgEx(dc,0,36,NULL);
 int ix=view<0||view>=hist.count?hist.count-1:view,l=left();
 char s[400];
 if(preferences){paintPreferences(dc);return;}
 sessionPanel(dc,l);
 if(compact)return;
 if(summary&&hist.count){paintSummary(dc);return;}
 if(ix<0){
  rect(dc,24,280,848,145,PANEL);
  label(dc,50,304,medium,WHITE,local&&!fileState?T("EE.log introuvable","Log unavailable"):T("Aucune chasse détectée","No hunt detected"));
  label(dc,50,355,font,DIM,local?"%LOCALAPPDATA%\\Warframe\\EE.log":mode?T("En attente de l'hôte","Waiting for host"):T("En attente du journal ou d'une session.","Waiting for EE.log or a shared session."));
  return;
 }else{
  Run*r=hist.runs+ix;int best=NONE,tera=teraOnly(r);
  for(int i=0;i<hist.count;i++)if(tera?teraOnly(hist.runs+i):complete(hist.runs+i)){
   int rt=tera?teraTime(hist.runs+i):realtime(hist.runs+i);if(rt!=NONE&&(best==NONE||rt<best))best=rt;
  }
  sprintf(s,"Run %02d / %02d",ix+1,hist.count);label(dc,24,299,medium,WHITE,s);
  for(int i=0;i<3;i++){
   int x=238+i*210;
   label(dc,x,284,tiny,DIM,i==0?(tera?T("CAPTURE TERA","TERA CAPTURE"):T("TEMPS RÉEL","REAL TIME")):i==1?T("RECORD SESSION","SESSION BEST"):"EXTRACTION");
   label(dc,x,302,medium,i==1?OK:WHITE,fmt(i==0?(tera?teraTime(r):realtime(r)):i==1?best:extractionTime(r)));
  }
  label(dc,34,347,tiny,DIM,"EIDOLON");label(dc,178,347,tiny,GOLD,"WATER LIMB");
  for(int k=0;k<5;k++){sprintf(s,"LIMB %d",k+2);label(dc,271+87*k,347,tiny,DIM,s);}
  label(dc,735,347,tiny,GOLD,"CAPSHOT");
  for(int j=0;j<3;j++){
   Boss*b=r->boss+j;int y=370+j*75;
   rect(dc,24,y,848,68,PANEL);rect(dc,24,y,3,68,b->spawn?(b->result?OK:GOLD):PANEL);
   label(dc,35,y+9,font,WHITE,name(j));label(dc,35,y+37,tiny,DIM,b->spawn?(r->exit&&!b->result?T("Inachevé","Unfinished"):result(b->result)):"--");
   label(dc,178,y+8,mono,GOLD,fmt(water(b)));
   for(int k=1;k<(j?6:4);k++){int x=limb(b,k);label(dc,271+(k-1)*87,y+8,mono,x==NONE?DIM:x<=100?OK:GOLD,fmt(x));}
   label(dc,735,y+8,mono,WHITE,fmt(cap(b,j,1)));
   sprintf(s,"%s  %s",T("Dernier limb","Last limb time"),fmt(lastLimbTime(r,j)));label(dc,178,y+37,tiny,DIM,s);
   if(j&&b->shrine){
    sprintf(s,"%s  %s     %s",T("Autel","Shrine"),fmt(shrineTime(r,j)),T("Éclats","Shards"));
    label(dc,386,y+37,tiny,DIM,s);
    for(int k=0;k<4;k++)if(b->shards[k])label(dc,595+65*k,y+37,tiny,WHITE,fmt(b->shards[k]-(k?b->shards[k-1]:b->shrine)));
   }
  }
 }
 if(local&&hist.count){
  for(int i=0;i<4&&squad[i].name[0];i++){
   int x=248+161*(i%2),y=605+22*(i/2),clip[]={x,y,x+155,y+22};
   char player[64];
   sprintf(player,"%.14s / %.14s",squad[i].name,frameLabel(i,&hist.runs[hist.count-1]));
   SelectObject(dc,tiny);SetTextColor(dc,DIM);DrawTextA(dc,player,-1,clip,32|0x8000|0x800);
  }
 }
}
static void draw(H w){
 U ps[16];int r[4]={0};H target=BeginPaint(w,ps);
 GetClientRect(w,r);H dc=CreateCompatibleDC(target),bmp=CreateCompatibleBitmap(target,r[2],r[3]);
 if(dc&&bmp){
  H old=SelectObject(dc,bmp);paint(w,dc);SetViewportOrgEx(dc,0,0,NULL);BitBlt(target,0,0,r[2],r[3],dc,0,0,0xcc0020);SelectObject(dc,old);
 }else paint(w,target);
 if(bmp)DeleteObject(bmp);
 if(dc)DeleteDC(dc);
 EndPaint(w,ps);
}
static void tick(void){
 enter();int done=finished;finished=0;leave();
 if(done){
  update=done;
  if(preferences&&advanced)controls();
  else if(!preferences&&!joining&&!mode&&!hunting&&available()){
   SetWindowTextA(buttons[18],caption(18));InvalidateRect(buttons[18],NULL,0);
  }
  InvalidateRect(win,NULL,0);
 }
 int hudDirty=0,dirty=0,old=fileState,oldCount=hist.count;
 U utc;GetSystemTimeAsFileTime(&utc);
 static int initialized,armed,lastRun;
 static U expected;
 U now=GetTickCount64();
 if(notice&&now>=noticeUntil){notice=0;dirty=1;}
 Phase p=cetus((I)(utc/10000)-11644473600000LL);
 int dawn=initialized&&!phase.day&&p.day&&expected&&now+3000>=expected&&now<=expected+120000;
 initialized=1;
 if(!p.day)expected=now+p.seconds*1000;
 if(p.seconds!=phase.seconds||p.day!=phase.day||p.observed!=phase.observed){
  int t=p.seconds;
  if(t>=3600)sprintf(countdown,"%d:%02d:%02d",t/3600,t/60%60,t%60);
  else sprintf(countdown,"%02d:%02d",t/60,t%60);
  hudDirty=(!hunting&&standby)||(showClock&&(!p.day||!phase.day));phase=p;dirty=1;}
 if(copied&&GetTickCount64()>=copied){copied=0;copiedId=0;controls();}
 if(local){
  int delta=tail();dirty|=delta;hudDirty|=delta;
  if(old!=fileState&&(old==2||fileState==2))SetTimer(win,1,fileState==2?16:125,NULL);
  if(mode==1&&fileState==1&&(delta||old!=1))snapshot();
 }
 enter();
 static int lost,lastGeneration;
 if(lastGeneration!=generation){lost=0;lastGeneration=generation;}
 int prior=state;
 if(online!=connections){online=connections;hudDirty=dirty=1;}
 if(state!=status||latency!=rtt){state=status;rtt=latency;dirty=1;}
 if(mode==2&&seen!=lastSeen){hudDirty=1;lastSeen=seen;memcpy(&hist,&received,sizeof hist);dirty=1;}
 leave();
 if(mode&&prior!=state){
  logState(state==1?1:state==2?2:3);
  if(prior==1||(state==1&&lost)){lost=state!=1;notice=state==1?1:2;noticeUntil=now+3500;}
 }
 int current=hist.count?hist.runs[hist.count-1].enc:0;
 int wasHunting=hunting;
 Run*latestRun=hist.count?hist.runs+hist.count-1:NULL;
 I age=bootUTC?(I)(utc/10000)-11644473600000LL-bootUTC-current:0;
 hunting=latestRun&&!latestRun->exit&&(mode==2||(local&&fileState==1&&age>=-3000&&age<3000000));
 if(placing&&(hunting||!preferences||advanced||privacy)){
  placing=0;applyLock();prefs(1);controls();redraw();
 }
 archiveTick();
 if(shown!=(placing||(autoHud&&(hunting||standby)))){
  shown=placing||(autoHud&&(hunting||standby));
  if(shown)renderHud();
  ShowWindow(hud,shown?4:0);
 }
 if(hunting!=wasHunting){
  hudDirty=1;
  if(mode==1&&!hunting&&fileState==1&&latestRun&&!latestRun->exit)snapshot();
  dirty=1;
  if(preferences)controls();
  if(!preferences){SetWindowTextA(buttons[18],caption(18));InvalidateRect(buttons[18],NULL,0);}
 }
 if(current!=lastRun){
  if(current&&summary){summary=0;controls();}
  lastRun=current;
 }
 if(!current)armed=0;
 else if(!p.day&&fileState!=2){

  armed=mode==2||!bootUTC||(age>=-2000&&age<=3003000);
 }
 if(dawn&&armed&&autoNight)pendingSummary=1;
 if(!autoNight||!current||!p.day)pendingSummary=0;
 if(pendingSummary&&!preferences&&!joining){
  pendingSummary=0;
  summary=1;compact=0;sizeWindow();controls();dirty=1;
 }
 if(p.day)armed=0;
 if(mode){
  char*who=mode==1?T("Hôte","Host"):"Client";
  if(state==1&&online)sprintf(info,"%s   /   %d%s   /   %d ms",who,online,online<=4?"/4":"",rtt);
  else if(state==1)sprintf(info,"%s   /   %s   %d ms",who,T("En ligne","Online"),rtt);
  else sprintf(info,"%s   /   %s",who,state==2?T("Hôte absent","Host offline"):T("Connexion...","Connecting..."));
 }else sprintf(info,"%s",local?(fileState==1?"Solo   /   EE.log":fileState==2?T("Lecture...","Reading..."):T("EE.log indisponible","EE.log unavailable")):T("EE.log indisponible","EE.log unavailable"));
 if(mode==1&&state==1&&!fileState)sprintf(info,T("En ligne  /  EE.log absent","Online  /  EE.log missing"));
 if(oldCount!=hist.count){if(view>=hist.count)view=-1;if(!preferences&&!joining)controls();}
 if(dirty||old!=fileState){
  InvalidateRect(win,NULL,0);
  if(shown&&(oldCount!=hist.count||prior!=state||old!=fileState||hudDirty))renderHud();
 }
}
static void copyCode(void){
 char value[140];int len=sprintf(value,"%s",code);
 H mem=GlobalAlloc(2,len+1);if(!mem)return;
 char*data=GlobalLock(mem);if(!data){GlobalFree(mem);return;}
 memcpy(data,value,len+1);GlobalUnlock(mem);
 if(OpenClipboard(win)){
  if(EmptyClipboard()&&SetClipboardData(1,mem)){mem=NULL;copiedId=14;copied=GetTickCount64()+1800;}
  CloseClipboard();
 }
 if(mem)GlobalFree(mem);
}
static void action(int id){
 if(id==34){SendMessageA(win,16,0,0);return;}
 if(id==33){ShowWindow(win,6);return;}
 if(id==31&&preferences&&privacy){
  if(ShellExecuteW(win,L("open"),L("https://github.com/julmaster666/eido-analyser-live"),NULL,NULL,1)<=32)
   MessageBoxA(win,"https://github.com/julmaster666/eido-analyser-live","GitHub",64);
  return;
 }
 if(id==18){privacy=0;advanced=!preferences&&!mode&&!hunting&&available();preferences=!preferences;sizeWindow();controls();redraw();if(joining&&!preferences)SetFocus(box);return;}
 if(id==15&&joining){SetFocus(box);SendMessageA(box,177,0,-1);SendMessageA(box,0x302,0,0);badCode=0;redraw();return;}
 if(id==3){
  if(mode||preferences||joining)return;
  joining=1;badCode=0;controls();SetFocus(box);redraw();return;
 }
 if(id==4&&joining){joining=badCode=0;SetWindowTextA(box,"");controls();redraw();return;}
 if(id==21){if(!joining||mode)return;id=3;}
 if(id==2||id==3||id==4){
  if(preferences||(id==2&&joining)||(id==4&&!mode))return;
  unsigned char rnd[16];char key[128]={0},viewer[33]={0};
  if(id==2){
   if(mode||!netok||!canRead)return;
   if(BCryptGenRandom(NULL,rnd,16,2))return;
   for(int i=0;i<16;i++)sprintf(key+i*2,"%02x",(unsigned)rnd[i]);
   if(!viewerCode(key,viewer)){MessageBoxA(win,T("Création impossible","Code creation failed"),"Eido Analyser",16);return;}
  }
  if(id==3){
   GetWindowTextA(box,key,128);
   int a=0,b=(int)strlen(key);
   while(a<b&&key[a]==' ')a++;
   while(b>a&&key[b-1]==' ')b--;
   memmove(key,key+a,b-a);key[b-a]=0;
   for(int i=0;key[i];i++)if(key[i]>='A'&&key[i]<='F')key[i]+=32;
   if(!hexok(key)){badCode=1;SetFocus(box);redraw();return;}
  }
  pendingSummary=summary=notice=0;state=0;if(id==4)logState(4);
  joining=badCode=0;
  if(id==4){
   SetTimer(win,1,125,NULL);
   if(!compact){compact=1;sizeWindow();}
  }
  if(id==3||mode==2){
   local=id!=3&&canRead;reset();offset=0;fileState=0;view=-1;
   hunting=0;SetTimer(win,1,125,NULL);
  }
  copiedId=0;copied=0;
  enter();generation++;mode=id==2?1:id==3?2:0;online=connections=status=latency=0;
  memset(secret,0,33);memset(code,0,33);
  if(mode==1){memcpy(secret,key,33);memcpy(code,viewer,33);outbound.count=0;revision=1;}
  if(mode==2){memcpy(code,key,33);lastSeen=seen;}
  leave();
  if(mode==1&&fileState==1)snapshot();
  else SetEvent(wake);
  SendMessageA(box,0xcf,mode!=0,0);
  SetWindowTextA(box,mode?code:"");
 }else if(id==5){autoHud=!autoHud;prefs(1);}
 else if(id==40){showLast=!showLast;prefs(1);}
 else if(id==41){showShrine=!showShrine;prefs(1);}
 else if(id==39){scaleIndex=(scaleIndex+1)%4;prefs(1);}
 else if(id==38){standby=!standby;prefs(1);}
 else if(id==6)english=!english;
 else if(id==7)theme=(theme+1)%5;
 else if(id==8&&preferences&&!hunting&&!locked){
  placing=!placing;
  applyLock();
  prefs(1);
 }
 else if(id==9&&hist.count){if(view<0)view=hist.count-1;if(view>0)view--;}
 else if(id==10&&view>=0){if(++view>=hist.count-1)view=-1;}
 else if(id==11)view=-1;
 else if(id==12)alpha=alpha==255?204:alpha==204?153:255;
 else if(id==13&&!placing){locked=!locked;applyLock();}
 else if(id==14&&mode==1)copyCode();
 else if(id==16&&mode){enter();generation++;online=connections=status=latency=0;leave();SetEvent(wake);}
 else if(id==17){compact=!compact;sizeWindow();}
 else if(id==19)showClock=!showClock;
 else if(id==20&&!locked){
  SetWindowPos(hud,NULL,40,40,0,0,5);
  if(!hunting&&!placing){placing=1;SetWindowLongPtrA(hud,-20,0x08080088);}
 }
 else if(id==35&&preferences&&advanced)pickFolder();
 else if(id==36&&preferences&&advanced)openFolder();
 else if(id==37&&preferences&&advanced){
  if(!folder[0])pickFolder();
  else{saveRuns=!saveRuns;archiveResult=0;saveFolder();}
 }
 else if(id==22||id==30||id==32){advanced=id==22;privacy=id==30;}
 else if(id==23)autoNight=!autoNight;
 else if(id==24)toTray=!toTray;
 else if(id==25){diagnostics=!diagnostics;events=0;}
 else if(id==26)checkNow(0);
 else if(id==28){autoCheck=!autoCheck;prefs(1);if(autoCheck&&update==IDLE)checkNow(0);}
 else if(id==29&&available()&&digest[0]){
  if(update==INSTALLED){if(!mode&&!hunting)restartInstalled();}
  else if(update==READY||update==WRITE_ERROR){
   if(!mode&&!hunting)update=installUpdate();
  }else checkNow(1);
 }
 else if(id==27)summary=!summary;
 if((id>=6&&id<=8)||id==12||id==13||id==19||id==20||(id>=23&&id<=25))prefs(1);
 controls();tick();redraw();
}
static I proc(H w,D msg,U wp,I lp){
 if(w==win&&msg==5&&wp==1&&toTray&&!hidden&&tray(0)){hidden=1;ShowWindow(win,0);return 0;}
 if(w==win&&hidden&&((msg==0x8002&&(lp==514||lp==517))||(taskbar&&msg==taskbar))){
  tray(2);hidden=0;ShowWindow(win,9);SetForegroundWindow(win);return 0;
 }
 if(w==hud&&msg==0x232&&!locked)prefs(1);
 if(msg==15&&w==hud)return DefWindowProcA(w,msg,wp,lp);
 if(msg==15){draw(w);return 0;}
 if((msg==0x133||msg==0x138)&&((H)lp==box||(H)lp==sourceBox)){
  SetTextColor((H)wp,WHITE);SetBkColor((H)wp,0x1d1410);return (I)fieldBrush;
 }
 if(msg==43&&wp>0&&wp<=41&&lp&&((DrawItem*)lp)->id==wp){button((DrawItem*)lp);return 1;}
 if(msg==20)return 1;
 if(w==hud&&msg==132)return locked?-1:2;
 if(w==hud&&locked&&(msg==0xa1||msg==0x201||(msg==0x112&&(wp&0xfff0)==0xf010)))return 0;
 if(msg==16){if(w==win){if(hidden)tray(2);ExitProcess(0);}else if(placing){action(8);}else{shown=autoHud=0;ShowWindow(w,0);prefs(1);controls();}return 0;}
 if(w==win&&msg==132){
  int bounds[4];if(GetWindowRect(win,bounds)){
   int y=(short)(lp>>16)-bounds[1],x=(short)lp-bounds[0];
   if(y>=0&&y<35&&x<bounds[2]-bounds[0]-88)return 2;
  }
 }
 if(msg==275&&w==win){
  if(wp==2)animate();
  else if(wp==3){
   if(!shown||!reveal||GetTickCount64()-reveal>=140){reveal=0;KillTimer(win,3);}
   if(shown)renderHud();
  }else if(wp==1)tick();
  return 0;
 }
 if(w==win&&msg==273&&wp>0&&wp<=41&&lp&&(H)lp==buttons[wp]){action((int)wp);return 0;}
 return DefWindowProcA(w,msg,wp,lp);
}
static void btn(int id,int x,int y,int width){
 H b=CreateWindowExA(0,"BUTTON",caption(id),0x4001000b,x,y,width,35,win,(H)(I)id,inst,NULL);
 if(!b)ExitProcess(5);
 buttons[id]=b;originals[id]=(H)SetWindowLongPtrA(b,-4,(I)hoverProc);SendMessageA(b,0x30,(U)font,1);
}
static H makefont(int px,int weight,char*face){return CreateFontA(-px,0,0,0,weight,0,0,0,1,0,0,5,0,face);}
void start(void){
 char probe[33];
 if(!viewerCode("00000000000000000000000000000000",probe)||strcmp(probe,"977ab04ba641947e2831ba552048b4bf"))ExitProcess(3);
 SetProcessDPIAware();inst=GetModuleHandleA(NULL);
 appIcon=LoadIconA(inst,(H)1);taskbar=RegisterWindowMessageA("TaskbarCreated");
 struct {D style;I(*proc)(H,D,U,I);int a,b;H inst,icon,cursor,brush;char*menu,*name;}wc={0,proc,0,0,inst,appIcon,LoadCursorA(NULL,(H)32512),NULL,NULL,"EidoLive"};
 if(!RegisterClassA(&wc))ExitProcess(1);
 medium=makefont(21,600,"Segoe UI");tiny=makefont(14,500,"Segoe UI");font=makefont(16,500,"Segoe UI");big=makefont(27,650,"Segoe UI");mono=makefont(18,600,"Consolas");
 win=CreateWindowExA(0,wc.name,"Eido Analyser",0x820a0000,36,15,738,428,NULL,NULL,inst,NULL);
 hud=CreateWindowExA(0x08080088,wc.name,"Eido Overlay",0x80000000,40,40,HW,HH,NULL,NULL,inst,NULL);
 if(!win||!hud)ExitProcess(2);
 hudFont=CreateFontA(-20,0,0,0,700,0,0,0,1,0,0,4,0,"Segoe UI");
 hudDigits=CreateFontA(-17,0,0,0,700,0,0,0,1,0,0,4,0,"Consolas");
 hudSmall=CreateFontA(-17,0,0,0,700,0,0,0,1,0,0,4,0,"Segoe UI");
 wake=CreateEventA(NULL,0,0,NULL);
 H thread=wake?CreateThread(NULL,0,worker,NULL,0,NULL):NULL;
 if(thread){netok=1;CloseHandle(thread);}
 for(int i=1;i<=41;i++)btn(i,0,0,10);
 D dark=1;DwmSetWindowAttribute(win,20,&dark,sizeof dark);
 fieldBrush=CreateSolidBrush(0x1d1410);
 sourceBox=CreateWindowExA(0,"EDIT","",0x40010880,0,0,10,30,win,(H)51,inst,NULL);
 SendMessageA(sourceBox,48,(U)font,1);
 box=CreateWindowExA(0,"EDIT","",0x40010080,0,0,10,30,win,(H)50,inst,NULL);
 SendMessageA(box,48,(U)mono,1);SendMessageA(box,197,120,0);
 if(!box||!sourceBox||!fieldBrush)ExitProcess(6);
 CoInitializeEx(NULL,2);prefs(0);loadFolder();if(autoCheck)checkNow(0);canRead=prepare();local=canRead;if(canRead)SetWindowTextW(sourceBox,path);else SetWindowTextA(sourceBox,"%LOCALAPPDATA%\\Warframe\\EE.log");controls();tick();ShowWindow(win,1);SetTimer(win,1,125,NULL);
 U message[12];while(GetMessageA(message,NULL,0,0)>0){
  if((D)message[1]==256&&message[2]==27&&placing){action(8);continue;}
  if((D)message[1]==256&&message[2]==27&&(joining||preferences)){action(preferences?18:4);continue;}
  if((D)message[1]==256&&message[2]==13&&GetFocus()==box&&joining){action(21);continue;}
  if(!IsDialogMessageA(win,message)){TranslateMessage(message);DispatchMessageA(message);}
 }
 ExitProcess(0);
}

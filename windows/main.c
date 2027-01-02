#include "api.h"
#include "../timing.h"
#include "tail.h"
#include "net.h"
static H win,hud,inst,box,buttons[64],font,big,mono;
static int local,english=1,placing,standby=1,saveRuns,theme,shown,autoHud=1,hunting,alpha=255,locked,view=-1,lastSeen,netok;
static int showLast=1,showShrine=1,scaleIndex,online,state,rtt,pendingSummary;
static char info[200];
#define T(a,b) (english?(b):(a))
#define WHITE 0xf9f6f1
#include "appearance.h"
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
static char* result(int n){return n==1?"Capture":n==2?T("ABATTU","KILL"):T("En cours","In progress");}
#include "../cycle.h"
#include "session.h"
static Phase phase;
static char countdown[32];
static H tiny,medium;
static U copied;
static int syncUI;
static int peerUI,retireUI,copiedId,compact=1,joining,canRead,showClock=1;
#include "ui.h"
#include "desktop.h"
#include "history.h"
#include "archive.h"
#include "history_io.h"
#include "overlay.h"
#include "chrome.h"
#include "panels.h"
typedef struct {D type,id,item,action,flags;H child,dc;int r[4];U data;} DrawItem;
static D sidebarColor(void){return mix(BASE,SURFACE,3);}
static void drawButton(DrawItem*b){
 int i=b->id,w=b->r[2],h=b->r[3],down=b->flags&1,disabled=b->flags&4;
 // Each owner-drawn button receives its own DC. TextOut defaults to an opaque background.
 SetBkMode(b->dc,1);
 if(i>=FIRST_VERSION){
  int current=i==FIRST_VERSION+releaseIndex;
  rect(b->dc,0,0,w,h,BASE);
  roundBox(b->dc,0,0,w,h,current?PANEL:mix(BASE,PANEL,amount[i]),current?OK:EDGE);
  label(b->dc,18,9,font,current?OK:WHITE,caption(i));
  if(current)glyph(b->dc,0xe76c,w-17,20,OK);
  return;
 }
 int focused=(b->flags&16)&&!(b->flags&0x200);
 if(i>=HOME||(rail()&&(i==31||i==6||i==7||i==30||(!preferences&&(i==18||(i==17&&compact)))))){
  int nav=i==18?SETTINGS:i==17?STATS:i;
  int selected=nav==(privacy?30:notesOpen?NOTES:preferences?SETTINGS:compact?HOME:STATS);
  D base=sidebarColor(),ink=disabled?DIM:selected?WHITE:mix(DIM,WHITE,4+amount[i]);
  D fill=down?mix(base,WHITE,2):selected?mix(base,OK,2):mix(base,PANEL,amount[i]);
  rect(b->dc,0,0,w,h,base);
  if(selected||amount[i]||focused||down)roundBox(b->dc,0,0,w,h,fill,focused?OK:fill);
  if(selected){
   int span=20-transition;
   roundBox(b->dc,2,(h-span)/2,3,span,OK,OK);
  }
  glyph(b->dc,nav==HOME?0xe80f:nav==STATS?0xe9d2:nav==NOTES?0xe8a5:nav==31?0xe8a7:nav==30?0xe72e:nav==6?0xe774:nav==7?0xe790:0xe713,19,h/2,selected?OK:ink);
  SelectObject(b->dc,selected?navStrong:navText);SetTextColor(b->dc,ink);
  int bounds[]={36,0,w-2,h};
  char *title=nav==30?T("Confidentialité","Privacy"):nav==31?"GitHub":caption(nav);
  DrawTextA(b->dc,title,-1,bounds,4|32|0x800);
  if(nav==7)glyph(b->dc,0xe70e,w-14,h/2,DIM);
  if(nav==6)glyph(b->dc,0xe8ab,w-14,h/2,DIM);
  return;
 }
 int active=i==8&&placing;
 if(i==31){
  rect(b->dc,0,0,w,h,mix(SURFACE,EDGE,amount[i]));
  SelectObject(b->dc,tiny);SetTextColor(b->dc,down?WHITE:OK);
  glyph(b->dc,0xe8a7,rail()?21:12,h/2,OK);int link[]={rail()?0:15,0,w,h};DrawTextA(b->dc,"GitHub",-1,link,1|4|32);
  return;
 }
 if(i>=23&&i<=25&&w>400){
  char*title[]={T("Bilan de fin de nuit","End-of-night summary"),T("Réduire près de l’horloge","Minimize to tray"),T("Diagnostic réseau","Connection history")};
  char*details[]={T("Afficher les résultats au lever du jour.","Show hunt results at dawn."),T("Garder l’application active en arrière-plan.","Keep the app running in the background."),T("Effacer les événements à la fermeture.","Clear connection events on exit.")};
  int x=w-54,step=slide[i];
  rect(b->dc,0,0,w,h,mix(SURFACE,PANEL,amount[i]));
  label(b->dc,8,3,buttonText,WHITE,title[i-23]);
  label(b->dc,8,25,tiny,DIM,details[i-23]);
  if(i<25)rect(b->dc,8,h-1,w-20,1,EDGE);
  roundBox(b->dc,x,14,39,20,mix(EDGE,OK,step),focused?OK:EDGE);
  roundBox(b->dc,x+3+(step*18+6)/12,17,14,14,mix(WHITE,BASE,step),WHITE);
  return;
 }
 if(toggleValue(i)>=0){
  int step=slide[i],x=w-49;
  D track=disabled?PANEL:mix(EDGE,OK,step);
  rect(b->dc,0,0,w,h,SURFACE);
  if(focused||amount[i]){
   D hover=mix(SURFACE,PANEL,amount[i]);
   roundBox(b->dc,0,0,w,h,hover,focused?OK:hover);
  }
  if(i==5||i==38||i==19||i==13)rect(b->dc,10,h-1,w-20,1,mix(SURFACE,EDGE,5));
  roundBox(b->dc,x,10,38,20,track,track);
  int knob=x+3+(step*18+6)/12;
  D tint=disabled?DIM:mix(WHITE,BASE,step);
  roundBox(b->dc,knob,13,14,14,tint,tint);
  label(b->dc,10,11,tiny,disabled?DIM:WHITE,toggleLabel(i));
  return;
 }
 if(i==33||i==34){
  rect(b->dc,0,0,w,h,mix(SURFACE,i==34?0x405bee:OK,amount[i]));
  symbol(b->dc,i,w/2,h/2,WHITE);return;
 }
 int primary=(i==2&&!disabled)||i==14||i==21;
 D fill=primary?mix(OK,down?BASE:WHITE,down?2:amount[i]/2):disabled?mix(SURFACE,PANEL,5):mix(PANEL,EDGE,down?9:amount[i]);
 rect(b->dc,0,0,w,h,(i==MINI||i==18||i==9||i==10||i==11)?BASE:SURFACE);
 roundBox(b->dc,0,0,w,h,fill,focused||active?OK:primary?fill:mix(fill,EDGE,2));
 SelectObject(b->dc,wideHome()&&h>=55?homeButton:buttonText);
 SetTextColor(b->dc,primary?BASE:active?OK:disabled?mix(DIM,SURFACE,3):WHITE);
 int r[]={0,0,w,h};
 if(i==14&&copiedId==14){
  for(int k=0;k<4;k++)rect(b->dc,20+k,20+k,2,2,BASE);
  for(int k=0;k<9;k++)rect(b->dc,23+k,23-k,2,2,BASE);
  r[0]=16;
 }
 if(actionIcon(i)&&!(i==14&&copiedId==14)){
  int bounds[]={0,0,0,0};
  DrawTextA(b->dc,caption(i),-1,bounds,32|0x400);
  if(bounds[2]+28<w){
   glyph(b->dc,actionIcon(i),(w-bounds[2])/2-9,h/2,primary?BASE:disabled?DIM:OK);
   r[0]=22;
  }
 }
 if(i==18||i==30){symbol(b->dc,i,17,h/2,active?OK:WHITE);r[0]=21;}
 DrawTextA(b->dc,caption(i),-1,r,1|4|32);
}

static void button(DrawItem*b){
 int width=b->r[2],height=b->r[3];
 if(width<=0||height<=0)return;
 H buffer=CreateCompatibleDC(b->dc),image=buffer?CreateCompatibleBitmap(b->dc,width*samples(),height*samples()):NULL;
 H old=image?SelectObject(buffer,image):NULL;
 DrawItem item=*b;
 if(old)item.dc=buffer;
 int saved=SaveDC(item.dc);
 if(saved){
  // Clear the physical edges too when the logical size rounds down.
  rect(item.dc,0,0,width*samples(),height*samples(),SURFACE);
  item.r[2]=(width*100+zoom/2)/zoom;
  item.r[3]=(height*100+zoom/2)/zoom;
  mapUi(item.dc);drawButton(&item);RestoreDC(item.dc,saved);
  if(old)presentUi(b->dc,0,0,width,height,buffer);
 }
 if(old)SelectObject(buffer,old);
 if(image)DeleteObject(image);
 if(buffer)DeleteDC(buffer);
}
static void paint(H w,H dc){
 SetBkMode(dc,1);backdrop(dc,windowWidth(),designHeight());
 rect(dc,0,0,windowWidth(),35,SURFACE);rect(dc,0,35,windowWidth(),1,EDGE);
 DrawIconEx(dc,14,7,appIcon,21,21,0,NULL,3);
 label(dc,46,8,tiny,WHITE,"Eido Analyser");
 label(dc,151,8,tiny,DIM,VERSION);
 char*hint=toast?toast:update==NEWER?NULL:helpFor(tip);
 if(hint){
  int area[]={225,3,windowWidth()-199,32};
  SelectObject(dc,tiny);SetTextColor(dc,toast?OK:WHITE);
  DrawTextA(dc,hint,-1,area,32|4|0x8000|0x800);
 }else if(update==NEWER){
  // The title-bar hit target opens Settings without starting a download.
  roundBox(dc,227,5,24,24,0x409aff,0x409aff);
  rect(dc,238,9,2,9,BASE);
  for(int k=0;k<5;k++)rect(dc,234+k,14+k,10-2*k,1,BASE);
  rect(dc,233,21,12,2,BASE);
  label(dc,258,8,tiny,0x409aff,T("Mise à jour disponible","Update available"));
 }

 if(rail()){
  D base=sidebarColor(),line=mix(base,EDGE,6);
  rect(dc,0,36,rail(),designHeight()-36,base);
  rect(dc,rail()-1,36,1,designHeight()-36,line);
  if(themeOpen){
   int top=themeTop(),step=THEME_STEP;
   label(dc,18,top-28,navStrong,WHITE,T("Thème","Theme"));
   for(int i=0;i<THEME_COUNT;i++){
    int y=top+i*step,center=y+step/2;
    if(themeHover==i||theme==i)roundBox(dc,10,y,156,step-1,PANEL,i==theme?OK:PANEL);
    roundBox(dc,20,center-7,14,14,colors[i][1],colors[i][3]);
    roundBox(dc,26,center-2,9,9,colors[i][4],colors[i][4]);
    int nameBounds[]={45,y,138,y+step};
    SelectObject(dc,i==theme?navStrong:navText);SetTextColor(dc,i==theme?OK:WHITE);
    DrawTextA(dc,themeName(i),-1,nameBounds,4|32|0x800);
    if(theme==i)glyph(dc,0xe73e,150,center,OK);
   }
  }else{
   int heading=designHeight()-FOOTER_START-26;
   label(dc,18,heading,tiny,DIM,T("Plus","More"));
   rect(dc,60,heading+9,rail()-78,1,line);
   rect(dc,18,designHeight()-54,rail()-36,1,line);
  }
 }
 SetViewportOrgEx(dc,raster(pageX()),raster(pageY()),NULL);
 int ix=view<0||view>=hist.count?hist.count-1:view,l=left();
 char s[400];
 if(preferences){paintPreferences(dc);return;}
 if(!joining&&!compact&&summary&&hist.count){paintSummary(dc,0);return;}
 if(!compact&&!joining&&ix<0){
  label(dc,32,28,big,WHITE,T("Statistiques","Statistics"));
  label(dc,32,73,font,DIM,T("Session en cours","Current session"));
  roundBox(dc,32,119,848,209,SURFACE,EDGE);
  glyph(dc,0xe9d2,66,163,OK);
  label(dc,90,148,medium,WHITE,T("Aucune chasse enregistrée","No hunts recorded"));
  label(dc,56,201,font,DIM,T("Les temps apparaîtront ici dès la première chasse détectée.","Timings will appear here as soon as the first hunt is detected."));
  label(dc,56,257,font,mode==2?OK:!fileState?GOLD:OK,mode==2?T("En attente de l'hôte","Waiting for host"):!fileState?T("EE.log introuvable · Lance Warframe et vérifie le chemin.","EE.log not found · Start Warframe and check the file path."):T("EE.log · Lecture en cours","EE.log · Reading"));
  return;
 }
 sessionPanel(dc,l);
 if(compact||ix<0)return;

 {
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
  paintBosses(dc,r,347);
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
 if(paintWalker(target)||paintCountdown(target)){EndPaint(w,ps);return;}
 GetClientRect(w,r);
 int width=windowWidth(),height=designHeight();
 H dc=CreateCompatibleDC(target),bmp=CreateCompatibleBitmap(target,r[2]*samples(),r[3]*samples());
 H surface=dc&&bmp?dc:target;
 H old=surface==dc?SelectObject(dc,bmp):NULL;
 int saved=SaveDC(surface);
 mapUi(surface);
 paint(w,surface);SetViewportOrgEx(surface,0,0,NULL);
 for(int n=0;n<3;n++)stroke(surface,width-6,height-6-n*4,width-6-n*4,height-6,DIM);
 RestoreDC(surface,saved);
 if(old){
  presentUi(target,0,0,r[2],r[3],dc);
  SelectObject(dc,old);
 }
 if(bmp)DeleteObject(bmp);
 if(dc)DeleteDC(dc);
 EndPaint(w,ps);
}
static void applyUpdate(void){
 update=installUpdate();
 controls();InvalidateRect(win,NULL,0);UpdateWindow(win);
 if(update==INSTALLED)restartInstalled();
 controls();redraw();
}
static void tick(void){
 enter();int historyReady=loaded;loaded=0;leave();
 if(historyReady){loading=0;if(browsing){controls();InvalidateRect(win,NULL,0);}}
 enter();int done=finished;finished=0;
 if(update==FETCHING){
  progressBytes=downloaded;progressTotal=expectedSize;progressVerify=verifying;
 }
 leave();
 if(update==FETCHING)InvalidateRect(win,NULL,0);
 if(done){
  update=done;
  if(preferences&&advanced)controls();
  else if(!preferences&&!joining&&!mode&&!hunting&&available()){
   SetWindowTextA(buttons[18],caption(18));InvalidateRect(buttons[18],NULL,0);
  }
  InvalidateRect(win,NULL,0);
 }
 int clockChanged=0,hudDirty=0,dirty=0,old=fileState,oldCount=hist.count;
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
  hudDirty=(!hunting&&standby)||(showClock&&(!p.day||!phase.day));dirty|=p.day!=phase.day||p.observed!=phase.observed;phase=p;clockChanged=1;}
 if(copied&&now>=copied){copied=0;copiedId=0;SetWindowTextA(buttons[14],caption(14));InvalidateRect(buttons[14],NULL,0);dirty=1;}
 if(local){
  if(done==READY)nextScan=0;
  int delta=tail();dirty|=delta;hudDirty|=delta;
  if(old!=fileState)SetTimer(win,1,fileState==2?16:changes?500:250,NULL);
  if(mode==1&&fileState==1&&(delta||old!=1))snapshot();
 }
 enter();
 static int lost,lastGeneration;
 if(lastGeneration!=generation){lost=0;lastGeneration=generation;}
 int prior=state;
 if(retireUI!=retiring||peerUI!=peerMs){retireUI=retiring;peerUI=peerMs;dirty=1;}
 if(online!=connections){online=connections;hudDirty=dirty=1;}
 if(state!=status||latency!=rtt){state=status;rtt=latency;dirty=1;}
 int sync=syncState(mode,status,now>=lastReply?now-lastReply:0);
 if(syncUI!=sync){syncUI=sync;dirty=hudDirty=1;}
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
 hunting=latestRun&&!latestRun->exit&&(mode==2||(local&&fileState==1&&age>=-3000&&age<CETUS_NIGHT_MS));
 if(placing&&(hunting||!mainSettings())){
  placing=0;applyLock();prefs(1);controls();redraw();
 }
 int priorArchive=archiveResult;archiveTick();
 if(shown!=(placing||(autoHud&&(hunting||standby)))){
  shown=placing||(autoHud&&(hunting||standby));
  if(shown)renderHud();
  ShowWindow(hud,shown?4:0);
 }
 if(hunting!=wasHunting){
  if(hunting){demoStep=0;KillTimer(win,8);}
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
  resetList();summary=1;compact=0;sizeWindow();controls();dirty=1;
 }
 if(p.day)armed=0;
 if(mode){
  char*who=mode==1?T("Hôte","Host"):"Client";
  if(state==1&&online)sprintf(info,"%s  /  %d%s  /  %s %d ms",who,online,online<=4?"/4":"",T("Relais","Relay"),rtt);
  else if(state==1)sprintf(info,"%s  /  %s %d ms",who,T("Relais","Relay"),rtt);
  else sprintf(info,"%s   /   %s",who,state==2?T("Hôte absent","Host offline"):T("Connexion...","Connecting..."));
 }else sprintf(info,"%s",local?(fileState==1?"Solo   /   EE.log":fileState==2?T("Lecture...","Reading..."):T("EE.log indisponible","EE.log unavailable")):T("EE.log indisponible","EE.log unavailable"));
 if(mode==1&&state==1&&!fileState)sprintf(info,T("En ligne  /  EE.log absent","Online  /  EE.log missing"));
 if(update==READY&&!mode&&!hunting&&mainSettings()&&!colorsOpen&&fileState!=2){
  applyUpdate();
  controls();
  dirty=1;
 }
 if(preferences&&priorArchive!=archiveResult)InvalidateRect(win,NULL,0);
 if(oldCount!=hist.count){if(view>=hist.count)view=-1;if(!preferences&&!joining)controls();}
 if(dirty||clockChanged||old!=fileState){
  if(!hidden&&(!preferences||done||prior!=state||old!=fileState||privacy)){
   if(clockChanged&&!dirty&&old==fileState&&oldCount==hist.count&&prior==state&&wideHome()){
    int area[4];countdownBounds(area);InvalidateRect(win,area,0);
   }else InvalidateRect(win,NULL,0);
  }
  if(shown&&(oldCount!=hist.count||prior!=state||old!=fileState||hudDirty))renderHud();
 }
}
static void copyCode(void){
 copiedId=-1;copied=GetTickCount64()+1800;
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
static void chooseTheme(int index){
 themeOpen=0;ReleaseCapture();
 if(index>=0&&index<THEME_COUNT){
  theme=index;prefs(1);
  transition=8;SetTimer(win,2,16,NULL);
 }
 controls();redraw();
}
static void action(int id){
 if(id==32&&!privacy&&!compact&&!preferences&&!hist.count)id=30;
 if(id>=FIRST_VERSION&&id<=LAST_BUTTON&&notesOpen){
  releaseIndex=id-FIRST_VERSION;controls();redraw();return;
 }
 if(id>=HOME&&id<=NOTES){
  if(themeOpen)chooseTheme(-1);
  // The edit control owns the draft until Cancel or a session change.
  if((id==HOME||id==STATS)&&joining)joining=badCode=0;
  browsing=privacy=colorsOpen=demoStep=0;KillTimer(win,8);
  notesOpen=id==NOTES;releaseIndex=0;preferences=notesOpen||id==SETTINGS;advanced=id==SETTINGS;
  if(!preferences){summary=0;compact=id==HOME;minimal=0;}
  if(!hunting){transition=8;SetTimer(win,2,16,NULL);}
  sizeWindow();controls();redraw();return;
 }
 if(id==7&&rail()){
  if(themeOpen){chooseTheme(-1);return;}
  themeHover=theme;themeOpen=1;controls();SetFocus(win);SetCapture(win);redraw();return;
 }
 if(themeOpen)chooseTheme(-1);
 if(!hunting&&(id==18||id==27||id==17||id==3||id==30||id==32||id==46)){
  transition=8;SetTimer(win,2,16,NULL);
 }
 if(toggleValue(id)>=0)SetTimer(win,2,16,NULL);
 if(id==34){SendMessageA(win,16,0,0);return;}
 if(id==33){ShowWindow(win,6);return;}
 if(id==42&&preferences&&advanced&&folder[0]){openArchive();sizeWindow();controls();redraw();return;}
 if(id==31){
  if(ShellExecuteW(win,L("open"),L("https://github.com/Rinybow/eido-analyser-live"),NULL,NULL,1)<=32)
   notifyUser(T("Ouverture de GitHub impossible","Could not open GitHub"));
  return;
 }
 if(browsing&&id!=6&&id!=30){
  if(id==18){browsing=0;sizeWindow();}
  else if(id==43&&!loading&&selected+1<saved.count)selected++;
  else if(id==44&&!loading&&selected>0)selected--;
  else if(id==45&&!loading)openArchive();
  controls();redraw();return;
 }
 if(id==MINI&&!preferences&&!joining&&compact){
  minimal=!minimal;sizeWindow();controls();redraw();return;
 }
 if(id==COPY_IMAGE&&summary&&!preferences&&!compact&&hist.count){
  notifyUser(copyNight()?T("Image copiée · Ctrl+V pour coller","Image copied · Paste with Ctrl+V"):T("Presse-papiers indisponible","Clipboard unavailable"));return;
 }
 if(id==DEMO&&mainSettings()&&!hunting){
  demoStep=demoStep?0:1;
  if(demoStep)SetTimer(win,8,265,NULL);else KillTimer(win,8);
  controls();InvalidateRect(win,NULL,0);return;
 }
 if(id==49&&summary&&!compact&&hist.count&&!preferences){exportNight();return;}
 if(id==46&&mainSettings()){colorsOpen=!colorsOpen;controls();redraw();return;}
 if((id==47||id==48)&&mainSettings()&&colorsOpen){
  D defaults[COLOR_COUNT]=INITIAL_TINTS;
  if(id==47)tints[tintChoice]=defaults[tintChoice];else memcpy(tints,defaults,sizeof tints);
  refreshHex();saveColors();redraw();return;
 }
 if(id==18){notesOpen=0;demoStep=0;KillTimer(win,8);colorsOpen=0;privacy=0;preferences=!preferences;advanced=preferences;sizeWindow();controls();redraw();if(joining&&!preferences)SetFocus(box);return;}
 if(id==15&&joining){SetFocus(box);SendMessageA(box,177,0,-1);SendMessageA(box,0x302,0,0);badCode=0;redraw();return;}
 if(id==3){
  if(mode||preferences||joining)return;
  joining=1;badCode=0;sizeWindow();controls();SetFocus(box);redraw();return;
 }
 if(id==4&&joining){joining=badCode=0;SetWindowTextA(box,"");sizeWindow();controls();redraw();return;}
 if(id==21){if(!joining||mode)return;id=3;}
 int rotating=id==22&&mode==1&&!preferences;
 if(rotating)id=2;
 if(id==2||id==3||id==4){
  if(preferences||(id==2&&joining)||(id==4&&!mode))return;
  unsigned char rnd[16];char key[128]={0},viewer[33]={0};
  if(id==2){
   if((mode&&!rotating)||!netok||!canRead)return;
   if(BCryptGenRandom(NULL,rnd,16,2))return;
   for(int i=0;i<16;i++)sprintf(key+i*2,"%02x",(unsigned)rnd[i]);
   if(!viewerCode(key,viewer)){notifyUser(T("Création impossible","Code creation failed"));return;}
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
  if(minimal)sizeWindow();
  if(id==4){
   SetTimer(win,1,fileState==2?16:250,NULL);
   if(!compact){compact=1;sizeWindow();}
  }
  if(id==3||mode==2){
   stopWatching();local=id!=3&&canRead;reset();offset=0;fileState=0;view=-1;
   hunting=0;SetTimer(win,1,fileState==2?16:250,NULL);
  }
  copiedId=0;copied=0;
  enter();
  if(mode==1&&!retire[0]){memcpy(retire,secret,33);retiring=1;}
  probeEnabled=peerMs=peerUI=0;
  generation++;mode=id==2?1:id==3?2:0;online=connections=status=latency=0;
  memset(secret,0,33);memset(code,0,33);
  if(mode==1){memcpy(secret,key,33);memcpy(code,viewer,33);outbound.count=0;revision=1;}
  if(mode==2){memcpy(code,key,33);lastSeen=seen;}
  leave();
  if(probeWake)SetEvent(probeWake);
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
 else if(id==17){summary=0;compact=!compact;sizeWindow();}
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
 else if(id==30){
  if(privacy)return;
  priorPreferences=preferences;priorNotes=notesOpen;priorBrowsing=browsing;priorColors=colorsOpen;
  notesOpen=browsing=colorsOpen=advanced=demoStep=0;KillTimer(win,8);
  preferences=privacy=1;sizeWindow();
 }else if(id==32&&privacy){
  privacy=0;preferences=priorPreferences;notesOpen=priorNotes;browsing=priorBrowsing;colorsOpen=priorColors;
  advanced=preferences&&!notesOpen;sizeWindow();
 }
 else if(id==23)autoNight=!autoNight;
 else if(id==24)toTray=!toTray;
 else if(id==25){diagnostics=!diagnostics;events=0;}
 else if(id==26)checkNow(0);
 else if(id==28){autoCheck=!autoCheck;prefs(1);if(autoCheck&&update==IDLE)checkNow(0);}
 else if(id==29&&available()&&digest[0]){
  if(update==INSTALLED){if(!mode&&!hunting)restartInstalled();}
  else if(update==READY||update==WRITE_ERROR){
   if(!mode&&!hunting&&fileState!=2)applyUpdate();
  }else if(!mode&&!hunting)checkNow(1);
 }
 else if(id==27){resetList();summary=!summary;}
 if((id>=6&&id<=8)||id==12||id==13||id==19||id==20||(id>=23&&id<=25))prefs(1);
 controls();tick();redraw();
}
static int updateHit(int x,int y){
 return !toast&&update==NEWER&&x>=222&&x<440&&y>=0&&y<35;
}
static I proc(H w,D msg,U wp,I lp){
 if(w==win&&win){
  if(msg==513&&!themeOpen&&logical((short)lp)>=windowWidth()-21&&logical((short)(lp>>16))>=designHeight()-21){
   resizing=1;SetCapture(win);return 0;
  }
  if(resizing&&msg==512&&(wp&1)){
   int next=((short)lp+7)*100/windowWidth();
   if(next<65)next=65;
   if(next>150)next=150;
   if(next!=preferredZoom){preferredZoom=next;sizeWindow();resizeChildren();}
   return 0;
  }
  if(resizing&&(msg==514||msg==533)){resizing=0;if(msg==514)ReleaseCapture();return 0;}
 }
 if(w==win&&themeOpen){
  int x=logical((short)lp),y=logical((short)(lp>>16))-themeTop();
  int step=THEME_STEP;
  int row=x>=10&&x<166&&y>=0&&y<step*THEME_COUNT?y/step:-1;
  // Mouse capture routes clicks on the two visible navigation buttons here.
  if(msg==513&&x>=10&&x<166){
   int top=y+themeTop();
   if(top>=54&&top<90){action(HOME);return 0;}
   if(top>=94&&top<130){action(STATS);return 0;}
  }
  if(msg==512&&themeHover!=row){themeHover=row;InvalidateRect(win,NULL,0);for(int i=1;i<=LAST_BUTTON;i++)if(buttons[i])InvalidateRect(buttons[i],NULL,0);return 0;}
  if(msg==513){chooseTheme(row);return 0;}
  if(msg==533||msg==31||(msg==6&&!(wp&65535))){chooseTheme(-1);return 0;}
 }
 if(w==win&&msg==513&&updateHit(logical((short)lp),logical((short)(lp>>16)))){
  preferences=advanced=1;notesOpen=privacy=browsing=colorsOpen=0;
  sizeWindow();controls();redraw();
  SetFocus(buttons[digest[0]&&!mode&&!hunting&&fileState!=2?29:26]);return 0;
 }
 if(w==win&&hexBox){
  int x=logical((short)lp)-pageX(),y=logical((short)(lp>>16))-pageY();
  if(msg==273&&(H)lp==hexBox&&(wp>>16)==768&&!syncHex&&colorsOpen){
   char text[10];GetWindowTextA(hexBox,text,sizeof text);
   invalidHex=!readHex(text,&tints[tintChoice]);
   if(!invalidHex)saveColors();
   redraw();return 0;
  }
  if(msg==514||msg==533){
   if(pickerDrag>=0||scrollDrag){
    if(pickerDrag>=0){if(msg==514)pickColor(x,y);saveColors();}
    pickerDrag=-1;scrollDrag=0;if(msg==514)ReleaseCapture();
    InvalidateRect(win,NULL,0);return 0;
   }
  }
  if(mainSettings()&&colorsOpen){
   if(msg==513){colorPress(x,y);return 0;}
   if(msg==512&&(wp&1)&&pickerDrag>=0){pickColor(x,y);return 0;}
  }
  if(summary&&!compact&&!preferences&&!joining&&hist.count){
   if(msg==522){followRow=0;scrollRuns(runScroll-(short)(wp>>16)*ROW_HEIGHT/120);InvalidateRect(win,NULL,0);return 0;}
   if(msg==513){pressRun(x,y);return 0;}
   if(msg==512&&scrollDrag){trackRuns(y);return 0;}
  }
 }
 if(w==win&&msg==5&&wp==1&&toTray&&!hidden&&tray(0)){hidden=1;ShowWindow(win,0);return 0;}
 if(w==win&&hidden&&((msg==0x8002&&(lp==514||lp==517))||(taskbar&&msg==taskbar))){
  tray(2);hidden=0;ShowWindow(win,9);SetForegroundWindow(win);return 0;
 }
 if(w==hud&&msg==0x232&&!locked)prefs(1);
 if(msg==15&&w==hud)return DefWindowProcA(w,msg,wp,lp);
 if(msg==15){draw(w);return 0;}
 if(msg==0x135&&fieldBrush)return (I)fieldBrush;
 if((msg==0x133||msg==0x138)&&((H)lp==box||(H)lp==sourceBox||(H)lp==hexBox)){
  SetTextColor((H)wp,WHITE);SetBkColor((H)wp,0x1d1410);return (I)fieldBrush;
 }
 if(msg==43&&wp>0&&wp<=LAST_BUTTON&&lp&&((DrawItem*)lp)->id==wp){button((DrawItem*)lp);return 1;}
 if(msg==20)return 1;
 if(w==hud&&msg==132)return locked?-1:2;
 if(w==hud&&locked&&(msg==0xa1||msg==0x201||(msg==0x112&&(wp&0xfff0)==0xf010)))return 0;
 if(msg==16){if(w==win){if(hidden)tray(2);ExitProcess(0);}else if(placing){action(8);}else{shown=autoHud=0;ShowWindow(w,0);prefs(1);controls();}return 0;}
 if(w==win&&msg==132){
  int bounds[4];if(GetWindowRect(win,bounds)){
   int y=(short)(lp>>16)-bounds[1],x=(short)lp-bounds[0];
   if(updateHit(logical(x),logical(y)))return 1;
   if(y>=0&&y<px(35)&&x<bounds[2]-bounds[0]-px(88))return 2;
  }
 }
 if(w==win&&msg==0x8005){tick();return 0;}
 if(msg==275&&w==win){
  if(wp==9)stepWalker();
  else if(wp==4){KillTimer(win,4);tick();}
  else if(wp==5){KillTimer(win,5);tip=hot;InvalidateRect(win,NULL,0);}
  else if(wp==6)animateRow();
  else if(wp==7){KillTimer(win,7);toast=NULL;InvalidateRect(win,NULL,0);}
  else if(wp==8){
   if(!mainSettings()||hunting||++demoStep>19){
    KillTimer(win,8);demoStep=0;SetWindowTextA(buttons[DEMO],caption(DEMO));
   }
   InvalidateRect(win,NULL,0);
  }
  else if(wp==2)animate();
  else if(wp==3){
   if(!shown||!reveal||GetTickCount64()-reveal>=140){reveal=0;KillTimer(win,3);}
   if(shown)renderHud();
  }else if(wp==1){retireBackup();tick();if(!hidden&&!preferences&&!hunting&&mode==2&&state!=1)InvalidateRect(win,NULL,0);}
  return 0;
 }
 if(w==win&&msg==273&&wp>0&&wp<=LAST_BUTTON&&lp&&(H)lp==buttons[wp]){action((int)wp);return 0;}
 return DefWindowProcA(w,msg,wp,lp);
}
static void btn(int id,int x,int y,int width){
 H b=CreateWindowExA(0,"BUTTON",caption(id),0x4001000b,x,y,width,35,win,(H)(I)id,inst,NULL);
 if(!b)ExitProcess(5);
 buttons[id]=b;originals[id]=(H)SetWindowLongPtrA(b,-4,(I)hoverProc);SendMessageA(b,0x30,(U)font,1);
}
static H makefont(int px,int weight,char*face){return CreateFontA(-px,0,0,0,weight,0,0,0,1,0,0,4,0,face);}
// GDI silently substitutes a different family on older Windows releases.
static int hasFace(char *family){
 H dc=CreateCompatibleDC(NULL),probe=makefont(16,400,family);
 char actual[64]={0};
 if(dc&&probe){
  H old=SelectObject(dc,probe);
  GetTextFaceA(dc,sizeof actual,actual);SelectObject(dc,old);
 }
 if(probe)DeleteObject(probe);
 if(dc)DeleteDC(dc);
 return !strcmp(family,actual);
}
// This freestanding executable has no C runtime startup to initialize GCC's guard.
U __stack_chk_guard;
__attribute__((noreturn,no_stack_protector)) void __stack_chk_fail(void){
 ExitProcess(0xc0000409u);
 __builtin_trap();
}
static __attribute__((noinline)) void runApp(void){
 char probe[33];
 if(!viewerCode("00000000000000000000000000000000",probe)||strcmp(probe,"977ab04ba641947e2831ba552048b4bf"))ExitProcess(3);
 receiveBackup();SetProcessDPIAware();inst=GetModuleHandleA(NULL);
 appIcon=LoadIconA(inst,(H)1);taskbar=RegisterWindowMessageA("TaskbarCreated");
 struct {D style;I(*proc)(H,D,U,I);int a,b;H inst,icon,cursor,brush;char*menu,*name;}wc={0,proc,0,0,inst,appIcon,LoadCursorA(NULL,(H)32512),NULL,NULL,"EidoLive"};
 if(!RegisterClassA(&wc))ExitProcess(1);
 char *regular=hasFace("Segoe UI Variable Text")?"Segoe UI Variable Text":"Segoe UI";
 char *strong=hasFace("Segoe UI Variable Display")?"Segoe UI Variable Display":"Segoe UI Semibold";
 iconFont=makefont(16,400,hasFace("Segoe Fluent Icons")?"Segoe Fluent Icons":"Segoe MDL2 Assets");
 homeTitle=makefont(34,650,strong);homeTime=makefont(48,600,"Consolas");
 homeBody=makefont(18,400,regular);homeButton=makefont(18,600,strong);
 navText=makefont(15,400,regular);navStrong=makefont(15,600,strong);buttonText=makefont(15,600,strong);
 medium=makefont(22,600,strong);tiny=makefont(14,400,regular);font=makefont(15,400,regular);big=makefont(28,650,strong);mono=makefont(18,600,"Consolas");
 win=CreateWindowExA(0x02000000,wc.name,"Eido Analyser",0x820a0000,36,15,FRAME_WIDTH,FRAME_HEIGHT,NULL,NULL,inst,NULL);
 hud=CreateWindowExA(0x08080088,wc.name,"Eido Overlay",0x80000000,40,40,HW,HH,NULL,NULL,inst,NULL);
 if(!win||!hud)ExitProcess(2);
 hudFont=CreateFontA(-20,0,0,0,700,0,0,0,1,0,0,4,0,"Segoe UI");
 hudDigits=CreateFontA(-17,0,0,0,700,0,0,0,1,0,0,4,0,"Consolas");
 hudSmall=CreateFontA(-17,0,0,0,700,0,0,0,1,0,0,4,0,"Segoe UI");
 notificationWindow=win;
 probeWake=CreateEventA(NULL,0,0,NULL);
 H peerThread=probeWake?CreateThread(NULL,0,probeWorker,NULL,0,NULL):NULL;
 if(peerThread)CloseHandle(peerThread);
 wake=CreateEventA(NULL,0,0,NULL);
 H thread=wake?CreateThread(NULL,0,worker,NULL,0,NULL):NULL;
 if(thread){netok=1;CloseHandle(thread);}
 for(int i=1;i<=LAST_BUTTON;i++)if(i<50||i>=MINI)btn(i,0,0,10);
 D dark=1;DwmSetWindowAttribute(win,20,&dark,sizeof dark);
 fieldBrush=CreateSolidBrush(0x1d1410);
 sourceBox=CreateWindowExA(0,"EDIT","",0x40010880,0,0,10,30,win,(H)51,inst,NULL);
 SendMessageA(sourceBox,48,(U)font,1);
 box=CreateWindowExA(0,"EDIT","",0x40010080,0,0,10,30,win,(H)50,inst,NULL);
 SendMessageA(box,48,(U)mono,1);SendMessageA(box,197,120,0);
 hexBox=CreateWindowExA(0,"EDIT","",0x40010080,522,458,96,24,win,(H)52,inst,NULL);
 SendMessageA(hexBox,48,(U)mono,1);SendMessageA(hexBox,197,7,0);
 if(!hexBox||!box||!sourceBox||!fieldBrush)ExitProcess(6);
 CoInitializeEx(NULL,2);prefs(0);loadColors();loadFolder();syncSwitches();if(autoCheck)checkNow(0);canRead=prepare();local=canRead;if(canRead)SetWindowTextW(sourceBox,path);else SetWindowTextA(sourceBox,"%LOCALAPPDATA%\\Warframe\\EE.log");sizeWindow();controls();tick();ShowWindow(win,1);SetTimer(win,1,fileState==2?16:250,NULL);
 U message[12];
 for(;;){
  if(changes){
   // MWMO_INPUTAVAILABLE: messages already seen by a modal dialog count too.
   D eventId=MsgWaitForMultipleObjectsEx(1,&changes,0xffffffffu,0x04ff,4);
   if(eventId==0){
    if(!FindNextChangeNotification(changes))stopWatching();
    nextScan=0;
    if(GetTickCount64()-lastScan>=16)tick();
    else SetTimer(win,4,16,NULL);
    // Bound redraws during heavy logging; the timer drains remaining data.
    if(!PeekMessageA(message,NULL,0,0,0))continue;
   }else if(eventId!=1)stopWatching();
  }
  if(GetMessageA(message,NULL,0,0)<=0)break;
  if(themeOpen&&(D)message[1]==256){
   int key=(int)message[2];
   if(key==38||key==40){
    themeHover=((themeHover<0?theme:themeHover)+THEME_COUNT+(key==38?-1:1))%THEME_COUNT;
    InvalidateRect(win,NULL,0);
   }else chooseTheme(key==13||key==32?themeHover:-1);
   continue;
  }
  if((D)message[1]==256&&message[2]==27&&placing){action(8);continue;}
  if((D)message[1]==256&&message[2]==27&&(joining||preferences)){action(privacy?32:preferences?18:4);continue;}
  if((D)message[1]==256&&message[2]==13&&GetFocus()==box&&joining){action(21);continue;}
  if(!IsDialogMessageA(win,message)){TranslateMessage(message);DispatchMessageA(message);}
 }
 ExitProcess(0);
}

__attribute__((no_stack_protector)) void start(void){
 if(BCryptGenRandom(NULL,(unsigned char*)&__stack_chk_guard,sizeof __stack_chk_guard,2)
    ||!__stack_chk_guard){ExitProcess(7);return;}
 runApp();
 ExitProcess(0);
}

#include "api.h"
#include "../timing.h"
#include "tail.h"
#include "net.h"
static H win,hud,inst,box,buttons[19],font,big,mono;
static int local,english,site,theme,shown,alpha=255,locked,view=-1,lastSeen,netok;
static int state,rtt;
static char info[200];
#define T(a,b) (english?(b):(a))
#define WHITE 0xf9f6f1
#define DIM 0xc8b5a4
#define GOLD 0x7ccaff
#define OK (theme?0xffabdb:0xc3e457)
#define BASE (theme?0x241d24:0x1b120e)
#define PANEL (theme?0x392937:0x2d211b)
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
static int complete(Run*r){
 for(int i=0;i<3;i++)if(r->boss[i].result!=1||!r->boss[i].points[i?5:3])return 0;
 return 1;
}
static char* name(int j){return j==0?"Teralyst":j==1?"Gantulyst":"Hydrolyst";}
static char* result(int n){return n==1?"Capture":n==2?T("Abattu","Kill"):T("En cours","Active");}
#include "../cycle.h"
#include "session.h"
static Phase phase;
static char countdown[32];
static H tiny,medium;
static U copied;
static int copiedId,compact=1,joining,canRead,showClock=1;
static char *caption(int id){
 switch(id){
 case 1:return "Solo";
 case 2:return T("Créer un code","Create code");
 case 3:return T("Rejoindre","Join");
 case 4:return joining?T("Annuler","Cancel"):T("Quitter","Leave");
 case 5:return shown?T("Masquer overlay","Hide overlay"):T("Afficher overlay","Show overlay");
 case 6:return english?"Français":"English";
 case 7:return T("Thème violet","Violet theme");
 case 8:return site?"Capshot : 48.099 s":"Capshot : 48.109 s";
 case 9:return "<";
 case 10:return ">";
 case 11:return T("Dernier","Latest");
 case 12:return T("Opacité du texte","Text opacity");
 case 13:return T("Verrouiller la position","Lock position");
 case 14:return copiedId==14?T("Copié !","Copied!"):T("Copier le code","Copy code");
 case 15:return copiedId==15?T("Copié !","Copied!"):T("Copier le lien","Copy link");
 case 16:return T("Reconnecter","Reconnect");
 case 17:return compact?T("Statistiques","Statistics"):T("Réduire","Collapse");
 case 18:return T("Réglages","Settings");
 case 19:return T("Compteur dans l'overlay","Overlay countdown");
 default:return "";
 }
}
static int left(void){return compact?22:178;}
static void place(int id,int visible,int x,int y,int width){
 H b=id?buttons[id]:box;
 if(!visible){ShowWindow(b,0);return;}
 if(id)SetWindowTextA(b,caption(id));
 SetWindowPos(b,NULL,x,y,width,36,0x54);
 InvalidateRect(b,NULL,0);
}
static void controls(void){
 int l=left(),activeSession=local||mode,entry=!activeSession&&!joining;
 place(1,entry,l,100,132);place(2,!mode&&!joining,l+(local?0:142),100,local?348:196);
 place(3,entry,l+348,100,182);
 place(4,activeSession||joining,l+358,100,172);
 if(joining)place(3,1,l,100,348);
 place(0,joining,l,151,530);
 place(14,mode==1,l,100,169);place(15,mode==1,l+179,100,169);
 place(16,mode==2,l,100,348);
 place(5,1,l,joining?205:157,activeSession||!compact?190:348);
 place(17,activeSession||!compact,l+200,joining?205:157,177);
 place(18,1,l+387,joining?205:157,143);
 for(int i=9;i<=11;i++)place(i,!compact&&hist.count>1,24+(i-9)*52,582,i==11?112:43);
 EnableWindow(buttons[1],canRead);EnableWindow(buttons[2],canRead&&netok);EnableWindow(buttons[3],netok);
 EnableWindow(buttons[9],hist.count>1&&view!=0);
 EnableWindow(buttons[10],view>=0&&view<hist.count-1);
}
static int settings(void){
 H menu=CreatePopupMenu();if(!menu)return 0;
 int r[4];GetWindowRect(buttons[18],r);
 AppendMenuA(menu,showClock?8:0,19,caption(19));
 AppendMenuA(menu,locked?8:0,13,caption(13));
 char opacity[80];sprintf(opacity,"%s   %d%%",caption(12),(alpha*100+127)/255);
 AppendMenuA(menu,0,12,opacity);
 AppendMenuA(menu,0,20,T("Recentrer en haut","Reset position"));
 AppendMenuA(menu,0x800,0,NULL);
 AppendMenuA(menu,theme?8:0,7,caption(7));
 AppendMenuA(menu,0,6,caption(6));AppendMenuA(menu,0,8,caption(8));
 if(mode==1)AppendMenuA(menu,0,16,caption(16));
 int n=TrackPopupMenu(menu,0x102,r[2],r[3],0,win,NULL);DestroyMenu(menu);return n;
}
typedef struct {D type,id,item,action,flags;H child,dc;int r[4];U data;} DrawItem;
static void button(DrawItem*b){
 int i=b->id,w=b->r[2],h=b->r[3],down=b->flags&1,disabled=b->flags&4;
 int active=(i==1&&local&&!mode)||(i==2&&mode==1)||(i==3&&mode==2)||(i==5&&shown)||(i==13&&locked);
 int primary=(i==2&&!mode&&!disabled)||i==14||(i==3&&joining);
 D fill=down?DIM:primary?OK:active?(theme?0x593858:0x493c19):PANEL;
 rect(b->dc,0,0,w,h,fill);
 if((b->flags&16)||active)rect(b->dc,0,h-2,w,2,primary?WHITE:OK);
 SelectObject(b->dc,font);SetBkMode(b->dc,1);
 SetTextColor(b->dc,primary||down?BASE:active?OK:disabled?0x8c7967:WHITE);
 DrawTextA(b->dc,caption(i),-1,b->r,1|4|32);
}
#include "overlay.h"
static void paint(H w,H dc){
 SetBkMode(dc,1);rect(dc,0,0,960,730,BASE);
 int ix=view<0||view>=hist.count?hist.count-1:view,l=left();
 char s[400];D c=phase.day?GOLD:OK;
 label(dc,l,14,big,WHITE,"Eido Analyser");
 label(dc,l,51,font,mode&&state!=1?GOLD:DIM,joining?T("Colle le code ou le lien de l'hôte","Paste the host code or link"):info);
 label(dc,l+284,18,font,c,phase.day?T("Nuit dans","Night in"):T("Aube dans","Dawn in"));
 label(dc,l+412,15,medium,WHITE,countdown);
 rect(dc,l+284,48,246,3,PANEL);
 rect(dc,l+284,48,246*phase.progress/1000,3,c);
 label(dc,l+284,57,tiny,DIM,phase.observed?"Cetus   /   EE.log":T("Cetus   /   Estimation","Cetus   /   Estimate"));
 rect(dc,l,85,530,1,PANEL);
 if(!joining){
  char*hint=shown?(locked?T("Overlay verrouillé  ·  Position modifiable dans Réglages","Overlay locked  ·  Unlock in Settings"):T("Déplace le texte à la souris puis verrouille sa position dans Réglages.","Drag the text, then lock its position in Settings.")):
   mode==1?T("Partage uniquement le code ou le lien avec ton escouade.","Share the code or link only with your squad."):
   mode==2?T("Reconnexion automatique en cas de coupure.","Automatic reconnect on connection loss."):
   local?"%LOCALAPPDATA%\\Warframe\\EE.log":T("Solo reste hors ligne. Pour jouer en groupe, crée un code ou rejoins un hôte.","Solo stays offline. Create a code or join a host for squad play.");
  label(dc,l,217,tiny,DIM,hint);
 }
 if(compact)return;

 if(ix<0){
  rect(dc,24,280,848,145,PANEL);
  label(dc,50,304,medium,WHITE,local&&!fileState?T("EE.log introuvable","Log unavailable"):T("Aucune chasse détectée","No hunt detected"));
  label(dc,50,355,font,DIM,local?"%LOCALAPPDATA%\\Warframe\\EE.log":mode?T("En attente de l'hôte","Waiting for host"):T("Choisis Solo, crée un code ou rejoins un hôte.","Select Solo, host a session or join a host."));
  return;
 }else{
  Run*r=hist.runs+ix;int best=NONE;
  for(int i=0;i<hist.count;i++)if(complete(hist.runs+i)){
   int rt=realtime(hist.runs+i);if(best==NONE||rt<best)best=rt;
  }
  sprintf(s,"Run %02d / %02d",ix+1,hist.count);label(dc,24,278,medium,WHITE,s);
  for(int i=0;i<3;i++){
   int x=238+i*210;
   label(dc,x,261,tiny,DIM,i==0?T("TEMPS RÉEL","REAL TIME"):i==1?T("RECORD SESSION","SESSION BEST"):"EXTRACTION");
   label(dc,x,278,medium,i==1?OK:WHITE,fmt(i==0?realtime(r):i==1?best:r->exit?r->exit-r->start:NONE));
  }
  label(dc,34,326,tiny,DIM,"EIDOLON");label(dc,178,326,tiny,GOLD,"WATER");
  for(int k=0;k<5;k++){sprintf(s,"LIMB %d",k+2);label(dc,271+87*k,326,tiny,DIM,s);}
  label(dc,735,326,tiny,GOLD,"CAPSHOT");
  for(int j=0;j<3;j++){
   Boss*b=r->boss+j;int y=349+j*75;
   rect(dc,24,y,848,68,PANEL);rect(dc,24,y,3,68,b->spawn?(b->result?OK:GOLD):PANEL);
   label(dc,35,y+9,font,WHITE,name(j));label(dc,35,y+37,tiny,DIM,b->spawn?result(b->result):"--");
   label(dc,178,y+8,mono,GOLD,fmt(water(b)));
   for(int k=1;k<(j?6:4);k++){int x=limb(b,k);label(dc,271+(k-1)*87,y+8,mono,x==NONE?DIM:x<=100?OK:GOLD,fmt(x));}
   label(dc,735,y+8,mono,WHITE,fmt(cap(b,j,site)));
   int last=b->points[j?5:3];
   sprintf(s,"%s  %s",T("Dernier limb","Last limb"),fmt(last?last-r->start:NONE));label(dc,178,y+37,tiny,DIM,s);
   if(j&&b->shrine){
    sprintf(s,"%s  %s     %s",T("Autel","Shrine"),fmt(b->shrine-r->boss[j-1].end-15000),T("Éclats","Shards"));
    label(dc,386,y+37,tiny,DIM,s);
    for(int k=0;k<4;k++)if(b->shards[k])label(dc,595+65*k,y+37,tiny,WHITE,fmt(b->shards[k]-(k?b->shards[k-1]:b->shrine)));
   }
  }
 }
 if(local&&hist.count&&rosterLabel(s,&hist.runs[hist.count-1]))label(dc,268,588,font,DIM,s);
}
static void draw(H w){
 U ps[16];int r[4]={0};H target=BeginPaint(w,ps);
 GetClientRect(w,r);H dc=CreateCompatibleDC(target),bmp=CreateCompatibleBitmap(target,r[2],r[3]);
 if(dc&&bmp){
  H old=SelectObject(dc,bmp);paint(w,dc);BitBlt(target,0,0,r[2],r[3],dc,0,0,0xcc0020);SelectObject(dc,old);
 }else paint(w,target);
 if(bmp)DeleteObject(bmp);
 if(dc)DeleteDC(dc);
 EndPaint(w,ps);
}
static void tick(void){
 int dirty=0,old=fileState,oldCount=hist.count;
 U utc;GetSystemTimeAsFileTime(&utc);
 Phase p=cetus((I)(utc/10000)-11644473600000LL);
 if(p.seconds!=phase.seconds||p.day!=phase.day||p.observed!=phase.observed){
  int t=p.seconds;
  if(t>=3600)sprintf(countdown,"%d:%02d:%02d",t/3600,t/60%60,t%60);
  else sprintf(countdown,"%02d:%02d",t/60,t%60);
  phase=p;dirty=1;}
 if(copied&&GetTickCount64()>=copied){copied=0;copiedId=0;controls();}
 if(local){
  int delta=tail();dirty|=delta;
  if(mode==1&&fileState==1&&(delta||old!=1))snapshot();
 }
 enter();
 if(state!=status||latency!=rtt){state=status;rtt=latency;dirty=1;}
 if(mode==2&&seen!=lastSeen){lastSeen=seen;memcpy(&hist,&received,sizeof hist);dirty=1;}
 leave();
 if(mode){
  char*who=mode==1?T("Hôte","Host"):"Client";
  if(state==1)sprintf(info,"%s   /   %s   %d ms",who,T("En ligne","Online"),rtt);
  else sprintf(info,"%s   /   %s",who,state==2?T("Hôte absent","Host offline"):T("Connexion...","Connecting..."));
 }else sprintf(info,"%s",local?(fileState==1?"Solo   /   EE.log":fileState==2?T("Lecture...","Reading..."):T("EE.log indisponible","EE.log unavailable")):T("Prêt   /   Hors ligne","Ready   /   Offline"));
 if(mode==1&&state==1&&!fileState)sprintf(info,T("En ligne  /  EE.log absent","Online  /  EE.log missing"));
 if(oldCount!=hist.count){if(view>=hist.count)view=-1;controls();}
 if(dirty||old!=fileState)redraw();
}
static void copyCode(int id){
 char value[140];int len=sprintf(value,"%s%s",id==15?"https://eido-analyser.onrender.com/live#":"",code);
 H mem=GlobalAlloc(2,len+1);if(!mem)return;
 char*data=GlobalLock(mem);if(!data){GlobalFree(mem);return;}
 memcpy(data,value,len+1);GlobalUnlock(mem);
 if(OpenClipboard(win)){
  if(EmptyClipboard()&&SetClipboardData(1,mem)){mem=NULL;copiedId=id;copied=GetTickCount64()+1800;}
  CloseClipboard();
 }
 if(mem)GlobalFree(mem);
}
static void action(int id){
 if(id==18){id=settings();if(!id)return;}
 if(id==3&&!joining){joining=1;controls();SetFocus(box);redraw();return;}
 if(id==4&&joining){joining=0;SetWindowTextA(box,"");controls();redraw();return;}

 if(id<=4){
  unsigned char rnd[16];char key[128]={0},viewer[33]={0};
  if(id==2){
   if(mode||!netok||!canRead)return;
   if(MessageBoxA(win,T("Créer une session sur eido-analyser.onrender.com ? Les personnes ayant le code verront les temps et résultats des 16 dernières runs maximum sur 50 minutes. Aucun pseudo ni texte du log.","Host on eido-analyser.onrender.com? Anyone with the code can see timings and results for up to 16 runs within 50 minutes. No player names or log text."),"Eido Analyser",0x124)!=6)return;
   if(BCryptGenRandom(NULL,rnd,16,2))return;
   for(int i=0;i<16;i++)sprintf(key+i*2,"%02x",(unsigned)rnd[i]);
   if(!viewerCode(key,viewer)){MessageBoxA(win,T("Création impossible","Code creation failed"),"Eido Analyser",16);return;}
  }
  if(id==3){
   GetWindowTextA(box,key,128);
   const char*prefix="https://eido-analyser.onrender.com/live#";
   if(!strncmp(key,prefix,strlen(prefix)))memmove(key,key+strlen(prefix),strlen(key)-strlen(prefix)+1);
   for(int i=0;key[i];i++)if(key[i]>='A'&&key[i]<='F')key[i]+=32;
   if(!hexok(key)){MessageBoxA(win,T("Colle le code de 32 caractères fourni par l'hôte.","Paste the 32-character host code."),"Eido Analyser",0);SetFocus(box);return;}
  }
  joining=0;
  if(id==4){
   shown=0;ShowWindow(hud,0);
   if(!compact){compact=1;SetWindowPos(win,NULL,0,0,590,308,6);}
  }
  if(id!=2||!local){local=id==1||id==2;reset();offset=0;fileState=0;view=-1;}
  copiedId=0;copied=0;
  enter();generation++;mode=id==2?1:id==3?2:0;status=latency=0;
  memset(secret,0,33);memset(code,0,33);
  if(mode==1){memcpy(secret,key,33);memcpy(code,viewer,33);outbound.count=0;revision=1;}
  if(mode==2){memcpy(code,key,33);lastSeen=seen;}
  leave();
  if(mode==1&&fileState==1)snapshot();
  else SetEvent(wake);
  SendMessageA(box,0xcf,mode!=0,0);
  SetWindowTextA(box,mode?code:"");
 }else if(id==5){shown=!shown;if(shown)renderHud();ShowWindow(hud,shown?4:0);}
 else if(id==6)english=!english;
 else if(id==7)theme=!theme;
 else if(id==8)site=!site;
 else if(id==9&&hist.count){if(view<0)view=hist.count-1;if(view>0)view--;}
 else if(id==10&&view>=0){if(++view>=hist.count-1)view=-1;}
 else if(id==11)view=-1;
 else if(id==12)alpha=alpha==255?204:alpha==204?153:255;
 else if(id==13){locked=!locked;SetWindowLongPtrA(hud,-20,0x08080088|(locked?32:0));}
 else if((id==14||id==15)&&mode==1)copyCode(id);
 else if(id==16&&mode){enter();generation++;status=latency=0;leave();SetEvent(wake);}
 else if(id==17){compact=!compact;SetWindowPos(win,NULL,0,0,compact?590:912,compact?308:690,6);}
 else if(id==19)showClock=!showClock;
 else if(id==20)SetWindowPos(hud,NULL,40,40,0,0,5);
 controls();tick();redraw();
}
static I proc(H w,D msg,U wp,I lp){
 if(msg==15&&w==hud)return DefWindowProcA(w,msg,wp,lp);
 if(msg==15){draw(w);return 0;}
 if(msg==43&&wp>0&&wp<=18){button((DrawItem*)lp);return 1;}
 if(msg==20)return 1;
 if(w==hud&&msg==132)return locked?-1:2;
 if(msg==16){if(w==win)ExitProcess(0);else{shown=0;ShowWindow(w,0);controls();}return 0;}
 if(msg==275){tick();return 0;}
 if(msg==273&&wp>0&&wp<=18){action((int)wp);return 0;}
 return DefWindowProcA(w,msg,wp,lp);
}
static void btn(int id,int x,int y,int width){
 H b=CreateWindowExA(0,"BUTTON",caption(id),0x4001000b,x,y,width,35,win,(H)(I)id,inst,NULL);
 buttons[id]=b;SendMessageA(b,0x30,(U)font,1);
}
static H makefont(int px,int weight,char*face){return CreateFontA(-px,0,0,0,weight,0,0,0,1,0,0,5,0,face);}
void start(void){
 char probe[33];
 if(!viewerCode("00000000000000000000000000000000",probe)||strcmp(probe,"977ab04ba641947e2831ba552048b4bf"))ExitProcess(3);
 SetProcessDPIAware();inst=GetModuleHandleA(NULL);
 struct {D style;I(*proc)(H,D,U,I);int a,b;H inst,icon,cursor,brush;char*menu,*name;}wc={0,proc,0,0,inst,NULL,LoadCursorA(NULL,(H)32512),NULL,NULL,"EidoLive"};
 if(!RegisterClassA(&wc))ExitProcess(1);
 medium=makefont(21,600,"Segoe UI");tiny=makefont(14,500,"Segoe UI");font=makefont(16,500,"Segoe UI");big=makefont(27,650,"Segoe UI");mono=makefont(18,600,"Consolas");
 win=CreateWindowExA(0,wc.name,"Eido Analyser",0x02ca0000,36,15,590,308,NULL,NULL,inst,NULL);
 hud=CreateWindowExA(0x08080088,wc.name,"Eido Overlay",0x80000000,40,40,HW,HH,NULL,NULL,inst,NULL);
 if(!win||!hud)ExitProcess(2);
 hudFont=CreateFontA(-18,0,0,0,650,0,0,0,1,0,0,4,0,"Segoe UI");
 hudSmall=CreateFontA(-15,0,0,0,600,0,0,0,1,0,0,4,0,"Segoe UI");
 wake=CreateEventA(NULL,0,0,NULL);
 H thread=wake?CreateThread(NULL,0,worker,NULL,0,NULL):NULL;
 if(thread){netok=1;CloseHandle(thread);}
 for(int i=1;i<=18;i++)if(i<6||(i>=9&&i<=11)||i>=14)btn(i,0,0,10);
 box=CreateWindowExA(512,"EDIT","",0x40810080,0,0,10,30,win,(H)50,inst,NULL);
 SendMessageA(box,48,(U)mono,1);SendMessageA(box,197,120,0);
 canRead=prepare();controls();tick();ShowWindow(win,1);SetTimer(win,1,125,NULL);
 U message[12];while(GetMessageA(message,NULL,0,0)>0){
  if((D)message[1]==256&&message[2]==27&&joining){action(4);continue;}
  if((D)message[1]==256&&message[2]==13&&GetFocus()==box&&!mode){action(3);continue;}
  if(!IsDialogMessageA(win,message)){TranslateMessage(message);DispatchMessageA(message);}
 }
 ExitProcess(0);
}

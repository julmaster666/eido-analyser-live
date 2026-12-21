#include "api.h"
#include "../timing.h"
#include "tail.h"
#include "net.h"
static H win,hud,inst,box,buttons[18],font,big,mono;
static int local,english,site,theme,shown,alpha=230,locked,view=-1,lastSeen,netok;
static int state,rtt;
static char info[200];
#define T(a,b) (english?(b):(a))
#define WHITE 0xf9f6f1
#define DIM 0xc8b5a4
#define GOLD 0x7ccaff
#define OK (theme?0xffabdb:0xc3e457)
#define BASE (theme?0x241d24:0x1b120e)
#define PANEL (theme?0x392937:0x2d211b)
static void redraw(void){InvalidateRect(win,NULL,0);if(shown)InvalidateRect(hud,NULL,0);}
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
static H tiny,medium;
static U copied;
static int copiedId,compact;
static int canRead;
static char *caption(int id){
 switch(id){
 case 1:return T("Solo","Solo");
 case 2:return mode==1?T("Hôte actif","Hosting"):T("Créer un code","Create code");
 case 3:return mode==2?T("Client actif","Joined"):T("Rejoindre","Join");
 case 4:return T("Arrêter","Stop");
 case 5:return shown?T("Masquer overlay","Hide overlay"):T("Afficher overlay","Show overlay");
 case 6:return english?"FR":"EN";
 case 7:return T("Thème","Theme");
 case 8:return site?"Site  48.099 s":"YATE  48.109 s";
 case 9:return "<";
 case 10:return ">";
 case 11:return T("Dernier","Latest");
 case 12:return T("Opacité","Opacity");
 case 13:return locked?T("Déverrouiller","Unlock"):T("Verrouiller","Lock");
 case 14:return copiedId==14?T("Copié !","Copied!"):T("Copier code","Copy code");
 case 15:return copiedId==15?T("Copié !","Copied!"):T("Copier lien","Copy link");
 case 16:return T("Reconnecter","Reconnect");
 case 17:return compact?T("Statistiques","Statistics"):T("Compact","Compact");
 default:return "";
 }
}
static void controls(void){
 for(int i=1;i<=17;i++){
  int enabled=1;
  if(i==1)enabled=canRead&&!mode&&!local;
  if(i==2)enabled=canRead&&netok&&!mode;
  if(i==3)enabled=netok&&!mode;
  if(i==4)enabled=mode||local;
  if(i==9)enabled=hist.count>1&&view!=0;
  if(i==10||i==11)enabled=view>=0&&view<hist.count-1;
  if(i==14||i==15)enabled=mode==1;
  if(i==16)enabled=mode!=0;
  EnableWindow(buttons[i],enabled);
  SetWindowTextA(buttons[i],caption(i));
  InvalidateRect(buttons[i],NULL,0);
 }
 ShowWindow(buttons[14],mode==1?5:0);
 ShowWindow(buttons[15],mode==1?5:0);
}
typedef struct {D type,id,item,action,flags;H child,dc;int r[4];U data;} DrawItem;
static void button(DrawItem*b){
 int i=b->id,w=b->r[2],h=b->r[3],down=b->flags&1,disabled=b->flags&4;
 int active=(i==1&&local&&!mode)||(i==2&&mode==1)||(i==3&&mode==2)||(i==5&&shown)||(i==13&&locked);
 int primary=(i==2&&!mode&&!disabled)||i==14;
 D fill=down?DIM:primary?OK:active?(theme?0x593858:0x493c19):PANEL;
 rect(b->dc,0,0,w,h,fill);
 if((b->flags&16)||active)rect(b->dc,0,h-2,w,2,primary?WHITE:OK);
 SelectObject(b->dc,font);SetBkMode(b->dc,1);
 SetTextColor(b->dc,primary||down?BASE:active?OK:disabled?0x8c7967:WHITE);
 DrawTextA(b->dc,caption(i),-1,b->r,1|4|32);
}
static void clockPanel(H dc,int small){
 char t[80];D c=phase.day?GOLD:OK;
 int m=phase.seconds/60,sec=phase.seconds%60;
 if(small){
  sprintf(t,"~ %s %02d:%02d",phase.day?T("Nuit dans","Night in"):T("Aube dans","Dawn in"),m,sec);
  label(dc,308,8,font,c,t);return;
 }
 label(dc,316,16,tiny,DIM,phase.day?T("CETUS   /   JOUR  ·  NUIT DANS","CETUS   /   DAY  ·  NIGHT IN"):T("CETUS   /   NUIT  ·  AUBE DANS","CETUS   /   NIGHT  ·  DAWN IN"));
 sprintf(t,"~ %02d:%02d",m,sec);label(dc,527,13,medium,c,t);
 rect(dc,316,44,302,4,PANEL);rect(dc,316,44,302*phase.progress/1000,4,c);
 label(dc,316,52,tiny,DIM,T("Estimation hors ligne","Offline estimate"));
}
static void paint(H w,H dc){
 int small=w==hud;
 SetBkMode(dc,1);rect(dc,0,0,960,730,BASE);
 int ix=small||view<0||view>=hist.count?hist.count-1:view;
 char s[400];clockPanel(dc,small);
 D statusColor=mode&&state!=1?GOLD:OK;
 if(small){
  rect(dc,0,0,4,125,statusColor);label(dc,14,8,font,statusColor,info);
  if(ix<0){label(dc,14,50,medium,WHITE,T("En attente de la chasse","Waiting for hunt"));return;}
  Run*r=&hist.runs[ix];int j=r->boss[2].spawn?2:r->boss[1].spawn?1:0;
  Boss*b=r->boss+j;int n=0;while(n<6&&b->points[n])n++;
  char*stage=b->result?"Capshot":n>1?"Limb":n?"Water":T("Apparition","Spawn");
  sprintf(s,"%s    %s   %s",name(j),stage,fmt(b->result?cap(b,j,site):n>1?limb(b,n-1):water(b)));
  label(dc,14,32,big,WHITE,s);
  for(int i=0;i<(j?6:4);i++)label(dc,14+79*i,75,mono,i?OK:GOLD,fmt(i?limb(b,i):water(b)));
  return;
 }
 label(dc,23,10,big,WHITE,"Eido Analyser");
 label(dc,25,48,font,statusColor,info);
 rect(dc,23,130,850,1,PANEL);
 label(dc,25,150,font,DIM,mode==1?T("Ton code","Your code"):T("Code de l'hôte","Host code"));
 if(!mode)label(dc,561,151,font,DIM,T("Colle le code, puis clique sur Rejoindre.","Paste the code, then click Join."));

 if(mode==2)label(dc,561,151,font,DIM,T("Données de l'hôte uniquement","Host data only"));
 if(compact){label(dc,25,196,font,DIM,mode==2?T("Client   ·   Aucun fichier local","Client   ·   No local file"):"%LOCALAPPDATA%\\Warframe\\EE.log");return;}
 if(ix<0){
  rect(dc,24,202,848,300,PANEL);
  rect(dc,24,202,4,300,OK);
  if(!local&&!mode){
   label(dc,54,228,big,WHITE,T("Comment veux-tu jouer ?","How do you want to play?"));
   for(int i=1;i<=3;i++){
    int y=251+i*56;label(dc,56,y,medium,OK,caption(i));
    label(dc,250,y,font,WHITE,i==1?T("Lire EE.log sur ce PC, sans connexion au relais.","Read EE.log on this PC without using the relay."):
      i==2?T("Héberger la chasse et partager tes temps depuis cette fenêtre.","Host the hunt and share your times directly from this window."):
      T("Suivre un hôte avec son code, sans ouvrir de fichier de jeu.","Use a host code to follow a hunt without opening game files."));
   }
  }else{
   label(dc,54,251,big,WHITE,local&&!fileState?T("EE.log introuvable","EE.log not found"):T("En attente de la chasse","Waiting for the hunt"));
   label(dc,54,320,font,DIM,local?T("Lance Warframe et rejoins les Plaines d'Eidolon. La détection est automatique.","Launch Warframe and enter the Plains of Eidolon. Detection is automatic."):
     T("Les temps apparaîtront dès que l'hôte enverra sa première run.","Times will appear when the host sends the first run."));
   if(local)label(dc,54,360,mono,WHITE,"%LOCALAPPDATA%\\Warframe\\EE.log");
   if(mode==1)label(dc,54,411,font,OK,T("Copie ton code ci-dessus et envoie-le à ton escouade.","Copy the code above and send it to your squad."));
  }
 }else{
  Run*r=hist.runs+ix;int best=NONE;
  for(int i=0;i<hist.count;i++)if(complete(hist.runs+i)){
   int rt=realtime(hist.runs+i);if(best==NONE||rt<best)best=rt;
  }
  sprintf(s,"Run %02d / %02d",ix+1,hist.count);label(dc,24,213,medium,WHITE,s);
  for(int i=0;i<3;i++){
   int x=238+i*210;
   label(dc,x,196,tiny,DIM,i==0?T("TEMPS RÉEL","REAL TIME"):i==1?T("RECORD SESSION","SESSION BEST"):"EXTRACTION");
   label(dc,x,213,medium,i==1?OK:WHITE,fmt(i==0?realtime(r):i==1?best:r->exit?r->exit-r->start:NONE));
  }
  label(dc,34,261,tiny,DIM,"EIDOLON");label(dc,178,261,tiny,GOLD,"WATER");
  for(int k=0;k<5;k++){sprintf(s,"LIMB %d",k+2);label(dc,271+87*k,261,tiny,DIM,s);}
  label(dc,735,261,tiny,GOLD,"CAPSHOT");
  for(int j=0;j<3;j++){
   Boss*b=r->boss+j;int y=284+j*75;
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
 label(dc,25,519,tiny,DIM,T("HISTORIQUE","HISTORY"));label(dc,264,519,tiny,DIM,"CAPSHOT");label(dc,448,519,tiny,DIM,"OVERLAY");
 if(local&&hist.count&&rosterLabel(s,&hist.runs[hist.count-1]))label(dc,26,594,font,DIM,s);
 else label(dc,26,594,font,DIM,T("Overlay déplaçable à la souris. Verrouille-le pour jouer.","Drag the overlay to position it. Lock it while playing."));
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
 if(p.seconds!=phase.seconds||p.day!=phase.day){phase=p;dirty=1;}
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
 }else if(id==5){shown=!shown;ShowWindow(hud,shown?4:0);}
 else if(id==6)english=!english;
 else if(id==7)theme=!theme;
 else if(id==8)site=!site;
 else if(id==9&&hist.count){if(view<0)view=hist.count-1;if(view>0)view--;}
 else if(id==10&&view>=0){if(++view>=hist.count-1)view=-1;}
 else if(id==11)view=-1;
 else if(id==12){alpha=alpha<=150?255:alpha-35;SetLayeredWindowAttributes(hud,0,alpha,2);}
 else if(id==13){locked=!locked;SetWindowLongPtrA(hud,-20,0x08080088|(locked?32:0));}
 else if((id==14||id==15)&&mode==1)copyCode(id);
 else if(id==16&&mode){enter();generation++;status=latency=0;leave();SetEvent(wake);}
 else if(id==17){
  compact=!compact;SetWindowPos(win,NULL,0,0,912,compact?273:678,6);
  for(int i=8;i<=13;i++)ShowWindow(buttons[i],compact?0:5);
 }
 controls();tick();redraw();
}
static I proc(H w,D msg,U wp,I lp){
 if(msg==15){draw(w);return 0;}
 if(msg==43&&wp>0&&wp<=17){button((DrawItem*)lp);return 1;}
 if(msg==20)return 1;
 if(w==hud&&msg==132)return locked?-1:2;
 if(msg==16){if(w==win)ExitProcess(0);else{shown=0;ShowWindow(w,0);controls();}return 0;}
 if(msg==275){tick();return 0;}
 if(msg==273&&wp>0&&wp<=17){action((int)wp);return 0;}
 return DefWindowProcA(w,msg,wp,lp);
}
static void btn(int id,int x,int y,int width){
 H b=CreateWindowExA(0,"BUTTON",caption(id),0x5001000b,x,y,width,35,win,(H)(I)id,inst,NULL);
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
 win=CreateWindowExA(0,wc.name,"Eido Analyser",0x02ca0000,36,15,912,678,NULL,NULL,inst,NULL);
 hud=CreateWindowExA(0x08080088,wc.name,"Eido Overlay",0x80000000,40,40,490,108,NULL,NULL,inst,NULL);
 if(!win||!hud)ExitProcess(2);
 SetLayeredWindowAttributes(hud,0,alpha,2);
 wake=CreateEventA(NULL,0,0,NULL);
 H thread=wake?CreateThread(NULL,0,worker,NULL,0,NULL):NULL;
 if(thread){netok=1;CloseHandle(thread);}
 btn(1,24,83,94);btn(2,126,83,161);btn(3,295,83,127);btn(16,430,83,123);
 btn(4,561,83,105);btn(5,674,83,198);
 btn(17,635,16,110);btn(7,752,16,71);btn(6,830,16,42);
 box=CreateWindowExA(512,"EDIT","",0x50810080,153,143,396,32,win,(H)50,inst,NULL);
 SendMessageA(box,48,(U)mono,1);SendMessageA(box,197,120,0);
 btn(14,561,141,152);btn(15,721,141,151);
 btn(9,24,542,42);btn(10,73,542,42);btn(11,122,542,103);btn(8,264,542,150);
 btn(12,448,542,108);btn(13,564,542,135);
 canRead=prepare();controls();tick();ShowWindow(win,1);SetTimer(win,1,125,NULL);
 U message[12];while(GetMessageA(message,NULL,0,0)>0){
  if(message[1]==256&&message[2]==13&&GetFocus()==box&&!mode){action(3);continue;}
  if(!IsDialogMessageA(win,message)){TranslateMessage(message);DispatchMessageA(message);}
 }
 ExitProcess(0);
}

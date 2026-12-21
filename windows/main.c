#include "api.h"
#include "../timing.h"
#include "tail.h"
#include "net.h"
static H win,hud,inst,box,buttons[16],font,big,mono;
static int local,english,site,theme,shown,alpha=230,locked,view=-1,lastSeen,netok;
static int state,rtt;
static char displayed[33],info[200];
#define T(a,b) (english?(b):(a))
#define WHITE 0xf9f6f1
#define DIM 0xb6a598
#define GOLD 0x7ccaff
#define OK 0xc3e457
#define BASE (theme?0x241d24:0x1d1410)
#define PANEL (theme?0x392937:0x30231c)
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
static void draw(H w){
 U ps[16];H dc=BeginPaint(w,ps);SetBkMode(dc,1);
 int small=w==hud;
 rect(dc,0,0,940,650,BASE);
 int ix=small||view<0||view>=hist.count?hist.count-1:view;
 char s[400];
 if(small){
  rect(dc,0,0,4,125,mode&&state!=1?GOLD:OK);
  label(dc,14,7,font,DIM,info);
  if(ix>=0){
   Run*r=&hist.runs[ix];int j=r->boss[2].spawn?2:r->boss[1].spawn?1:0;
   Boss*b=r->boss+j;int n=0;while(n<6&&b->points[n])n++;
   sprintf(s,"%s    %s    %s",name(j),b->result?result(b->result):"Limb",fmt(b->result?cap(b,j,site):n>1?limb(b,n-1):water(b)));
   label(dc,14,31,big,WHITE,s);
   for(int i=0;i<(j?6:4);i++)label(dc,14+76*i,73,mono,i?OK:GOLD,fmt(i?limb(b,i):water(b)));
  }
 }else{
  label(dc,26,17,big,WHITE,"Eido Analyser");
  label(dc,240,26,font,mode&&state!=1?GOLD:OK,info);
  label(dc,26,110,font,DIM,T("Code de session","Session code"));
  if(ix<0){
   label(dc,35,219,big,WHITE,local?T("En attente d'une chasse","Waiting for a hunt"):T("Choisir une source","Select a source"));
   label(dc,35,265,font,DIM,T("Local   /   Lecture seule de %LOCALAPPDATA%\\Warframe\\EE.log","Local   /   Read-only access to %LOCALAPPDATA%\\Warframe\\EE.log"));
   label(dc,35,301,font,DIM,T("Client   /   Coller le code de l'hote, puis choisir Rejoindre.","Client   /   Paste the host code, then choose Join."));
  }else{
   Run*r=&hist.runs[ix];int best=NONE;
   for(int i=0;i<hist.count;i++)if(complete(hist.runs+i)){
    int rt=realtime(hist.runs+i);if(best==NONE||rt<best)best=rt;
   }
   sprintf(s,"Run %02d / %02d",ix+1,hist.count);label(dc,26,166,big,WHITE,s);
   sprintf(s,"%s   %s",T("Temps reel","Real time"),fmt(realtime(r)));label(dc,235,173,mono,WHITE,s);
   sprintf(s,"%s   %s",T("Record session","Session best"),fmt(best));label(dc,518,173,mono,OK,s);
   label(dc,26,225,font,DIM,"EIDOLON");label(dc,177,225,font,DIM,"WATER");
   label(dc,275,225,font,DIM,T("TEMPS DE CASSE","LIMB BREAK TIMES"));
   label(dc,730,225,font,DIM,"CAPSHOT");
   for(int j=0;j<3;j++){
    Boss*b=&r->boss[j];int y=252+j*83;
    rect(dc,24,y,845,76,PANEL);
    label(dc,35,y+9,font,WHITE,name(j));label(dc,35,y+39,font,DIM,b->spawn?result(b->result):"--");
    label(dc,177,y+9,mono,GOLD,fmt(water(b)));
    for(int k=1;k<(j?6:4);k++){int x=limb(b,k);label(dc,275+(k-1)*88,y+9,mono,x==NONE?DIM:x<=100?OK:GOLD,fmt(x));}
    label(dc,730,y+9,mono,WHITE,fmt(cap(b,j,site)));
    int last=b->points[j?5:3];
    sprintf(s,"%s  %s",T("Dernier limb","Last limb"),fmt(last?last-r->start:NONE));label(dc,177,y+41,font,DIM,s);
    if(j&&b->shrine){
     sprintf(s,"%s  %s     %s",T("Autel","Shrine"),fmt(b->shrine-r->boss[j-1].end-15000),T("Eclats","Shards"));
     label(dc,386,y+41,font,DIM,s);
     for(int k=0;k<4;k++)if(b->shards[k])label(dc,595+65*k,y+41,font,WHITE,fmt(b->shards[k]-(k?b->shards[k-1]:b->shrine)));
    }
   }
   sprintf(s,"Extraction  %s     /     Capshot  %s",fmt(r->exit?r->exit-r->start:NONE),site?"Eido Analyser 48.099 s":"YATE 48.109 s");
   label(dc,26,510,font,DIM,s);
  }
  if(local&&hist.count&&rosterLabel(s,&hist.runs[hist.count-1]))label(dc,26,602,font,DIM,s);
  else label(dc,26,602,font,DIM,T("Historique en memoire   /   Overlay deplacable a la souris","In-memory history   /   Drag the overlay to reposition"));
 }
 EndPaint(w,ps);
}
static void captions(void){
 SetWindowTextA(buttons[2],T("Partager","Share"));SetWindowTextA(buttons[3],T("Rejoindre","Join"));SetWindowTextA(buttons[4],T("Arreter","Stop"));
 SetWindowTextA(buttons[6],english?"FR":"EN");SetWindowTextA(buttons[7],"Theme");SetWindowTextA(buttons[8],site?"48.099":"48.109");
 SetWindowTextA(buttons[11],T("Dernier","Latest"));SetWindowTextA(buttons[12],T("Opacite","Opacity"));
 SetWindowTextA(buttons[13],locked?T("Debloquer","Unlock"):T("Verrouiller","Lock"));
}
static void tick(void){
 int dirty=0,old=fileState;
 if(local){dirty=tail();if(mode==1&&dirty)snapshot();}
 char tmp[33];enter();
 if(state!=status||latency!=rtt){state=status;rtt=latency;dirty=1;}
 if(mode==2&&seen!=lastSeen){lastSeen=seen;memcpy(&hist,&received,sizeof hist);dirty=1;}
 memcpy(tmp,code,33);leave();
 if(mode==1&&strcmp(tmp,displayed)){memcpy(displayed,tmp,33);SetWindowTextA(box,tmp);}
 if(mode)sprintf(info,"%s   /   %s   %d ms",mode==1?"HOST":"CLIENT",state==1?T("En ligne","Online"):state==2?T("Hote absent","Host offline"):T("Reconnexion...","Reconnecting..."),rtt);
 else sprintf(info,"%s",local?(fileState==1?"LOCAL   /   EE.log":fileState==2?T("Lecture...","Reading..."):T("EE.log indisponible","EE.log unavailable")):T("Hors ligne","Offline"));
 if(mode==1&&!fileState)sprintf(info,"HOST   /   EE.log unavailable");
 if(dirty||old!=fileState)redraw();
}
static void action(int id){
 if(id<=4){
  unsigned char rnd[16];char key[64]={0};
  if(id==2){
   if(!local||mode||fileState!=1)return;
   if(MessageBoxA(win,T("Partager les temps et resultats des 50 dernieres minutes de jeu (16 runs max.) avec eido-analyser.onrender.com ? Aucun pseudo ni texte du log.","Share timings and results for up to 16 runs within 50 game minutes via eido-analyser.onrender.com? No names or log text."),"Eido Analyser",0x24)!=6)return;
   if(BCryptGenRandom(NULL,rnd,16,2))return;
   for(int i=0;i<16;i++)sprintf(key+i*2,"%02x",(unsigned)rnd[i]);
  }
  if(id==3){
   GetWindowTextA(box,key,64);
   if(!hexok(key)){MessageBoxA(win,T("Code invalide","Invalid code"),"Eido Analyser",0);return;}
  }
  enter();generation++;mode=id==2?1:id==3?2:0;status=latency=0;
  memset(secret,0,33);memset(code,0,33);memset(displayed,0,33);
  if(mode==1){memcpy(secret,key,33);outbound.count=0;revision=1;}
  if(mode==2){memcpy(code,key,33);lastSeen=seen;}
  leave();
  if(id!=2){local=id==1;reset();offset=0;fileState=0;view=-1;}
  if(mode==1)snapshot();
  else SetEvent(wake);
  SendMessageA(box,0xcf,mode!=0,0);
  if(mode!=2)SetWindowTextA(box,"");
  EnableWindow(buttons[3],netok&&!mode);
 }else if(id==5){shown=!shown;ShowWindow(hud,shown?4:0);}
 else if(id==6)english=!english;
 else if(id==7)theme=!theme;
 else if(id==8)site=!site;
 else if(id==9&&hist.count){if(view<0)view=hist.count-1;if(view>0)view--;}
 else if(id==10&&view>=0){if(++view>=hist.count-1)view=-1;}
 else if(id==11)view=-1;
 else if(id==12){alpha=alpha<=150?255:alpha-35;SetLayeredWindowAttributes(hud,0,alpha,2);}
 else if(id==13){locked=!locked;SetWindowLongPtrA(hud,-20,0x08080088|(locked?32:0));}
 captions();tick();redraw();
}
static I proc(H w,D msg,U wp,I lp){
 if(msg==15){draw(w);return 0;}
 if(msg==20)return 1;
 if(w==hud&&msg==132)return locked?-1:2;
 if(msg==16){if(w==win)ExitProcess(0);else{shown=0;ShowWindow(w,0);}return 0;}
 if(msg==275){tick();EnableWindow(buttons[2],local&&netok&&!mode&&fileState==1);return 0;}
 if(msg==273&&wp>0&&wp<=13){action((int)wp);return 0;}
 return DefWindowProcA(w,msg,wp,lp);
}
static void btn(int id,char*s,int x,int y,int width){
 H b=CreateWindowExA(0,"BUTTON",s,0x50010000,x,y,width,32,win,(H)(I)id,inst,NULL);
 buttons[id]=b;SendMessageA(b,0x30,(U)font,1);
}
static H makefont(int px,int weight,char*face){return CreateFontA(-px,0,0,0,weight,0,0,0,1,0,0,5,0,face);}
void start(void){
 SetProcessDPIAware();inst=GetModuleHandleA(NULL);
 struct {D style;I(*proc)(H,D,U,I);int a,b;H inst,icon,cursor,brush;char*menu,*name;}wc={0,proc,0,0,inst,NULL,LoadCursorA(NULL,(H)32512),NULL,NULL,"EidoLive"};
 if(!RegisterClassA(&wc))ExitProcess(1);
 font=makefont(16,500,"Segoe UI");big=makefont(27,650,"Segoe UI");mono=makefont(18,600,"Consolas");
 win=CreateWindowExA(0,wc.name,"Eido Analyser",0x02ca0000,70,50,912,678,NULL,NULL,inst,NULL);
 hud=CreateWindowExA(0x08080088,wc.name,"Eido Overlay",0x80000000,40,40,480,108,NULL,NULL,inst,NULL);
 if(!win||!hud)ExitProcess(2);
 SetLayeredWindowAttributes(hud,0,alpha,2);
 wake=CreateEventA(NULL,0,0,NULL);
 H thread=wake?CreateThread(NULL,0,worker,NULL,0,NULL):NULL;
 if(thread){netok=1;CloseHandle(thread);}
 btn(1,"Local",26,63,92);btn(2,"",126,63,115);btn(3,"",250,63,106);btn(4,"",365,63,90);
 btn(5,"Overlay",548,63,104);btn(7,"",661,63,96);btn(6,"",766,63,101);
 box=CreateWindowExA(512,"EDIT","",0x50810080,170,107,402,30,win,(H)50,inst,NULL);
 SendMessageA(box,48,(U)mono,1);SendMessageA(box,197,48,0);
 btn(9,"<",26,552,44);btn(10,">",77,552,44);btn(11,"",128,552,92);
 btn(8,"",288,552,98);btn(12,"",636,552,98);btn(13,"",742,552,126);
 EnableWindow(buttons[1],prepare());EnableWindow(buttons[2],0);EnableWindow(buttons[3],netok);
 captions();tick();ShowWindow(win,1);SetTimer(win,1,125,NULL);
 U message[12];while(GetMessageA(message,NULL,0,0)>0){TranslateMessage(message);DispatchMessageA(message);}ExitProcess(0);
}

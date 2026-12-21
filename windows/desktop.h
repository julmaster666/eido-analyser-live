static int autoNight=1,toTray=1,diagnostics,advanced,summary,notice,persistError;
static U noticeUntil;
static D events;
static H appIcon;
static D taskbar;
static int hidden;
static int tray(D op){
 struct {D size;H w;D id,flags,message;H icon;char tip[64];} n={0};
 n.size=sizeof n;n.w=win;n.id=1;n.flags=7;n.message=0x8002;n.icon=appIcon;
 sprintf(n.tip,"Eido Analyser");
 return Shell_NotifyIconA(op,&n);
}
#define USERKEY ((H)(I)-2147483647)
#define PREFKEY "Software\\EidoAnalyser"
static void prefs(int save){
 D v[12]={1,english,theme,site,alpha,locked,showClock,autoNight,toTray,diagnostics,0,0};
 D len=sizeof v;
 if(save){
  int r[4]={0};GetWindowRect(hud,r);v[10]=r[0];v[11]=r[1];
  H key=NULL;
  persistError=RegCreateKeyExA(USERKEY,PREFKEY,0,NULL,0,2,NULL,&key,NULL)!=0;
  if(key){
   persistError=RegSetKeyValueA(key,NULL,"Options",3,v,len)!=0;
   RegCloseKey(key);
  }
 }else if(!RegGetValueA(USERKEY,PREFKEY,"Options",8,NULL,v,&len)&&len==sizeof v&&v[0]==1){
  english=!!v[1];theme=v[2]%5;site=!!v[3];alpha=v[4]==153||v[4]==204?v[4]:255;
  locked=!!v[5];showClock=!!v[6];autoNight=!!v[7];toTray=!!v[8];diagnostics=!!v[9];
  int x=v[10],y=v[11];
  if(x>=-64000&&x<=64000&&y>=-64000&&y<=64000){
   int r[]={x,y,x+16,y+16};
   if(MonitorFromRect(r,0))SetWindowPos(hud,NULL,x,y,0,0,5);
  }
  if(locked)SetWindowLongPtrA(hud,-20,0x080800a8);
 }
}
// Eight status codes in RAM. No strings, clocks, paths or credentials.
static void logState(int event){
 if(diagnostics)events=events*16+event;
}
static int checking,update;
static char latest[32];
static D checkVersion(H arg){
 static char response[65536];
 H h=WinHttpOpen(L("EidoAnalyser/0.5"),1,NULL,NULL,0),c=NULL,q=NULL;
 int result=-1;D disable=3,n=0,total=0,statusCode=0,len=4;
 if(h&&WinHttpSetTimeouts(h,4000,4000,4000,5000))c=WinHttpConnect(h,L("api.github.com"),443,0);
 if(c)q=WinHttpOpenRequest(c,L("GET"),L("/repos/julmaster666/eido-analyser-live/releases?per_page=1"),NULL,NULL,NULL,0x80800000);
 if(q&&WinHttpSetOption(q,63,&disable,4)&&WinHttpSendRequest(q,NULL,0,NULL,0,0,0)&&WinHttpReceiveResponse(q,NULL)
    &&WinHttpQueryHeaders(q,19|0x20000000,NULL,&statusCode,&len,NULL)&&statusCode==200){
  while(total<sizeof response-1&&WinHttpReadData(q,response+total,sizeof response-total-1,&n)&&n)total+=n;
  response[total]=0;
  char*p=strstr(response,"\"tag_name\"");
  if(p){
   p+=10;while(*p==' '||*p==':')p++;
   if(*p=='"'&&p[1]=='v'){
    p++;int i=0;
    while(i<30&&((p[i]>='a'&&p[i]<='z')||(p[i]>='0'&&p[i]<='9')||p[i]=='-'||p[i]=='.'))i++;
    if(p[i]=='"'&&i>=6){memcpy(latest,p,i);latest[i]=0;result=!strcmp(latest,"v0.5.0-beta")?1:2;}
   }
  }
 }
 if(q)WinHttpCloseHandle(q);
 if(c)WinHttpCloseHandle(c);
 if(h)WinHttpCloseHandle(h);
 enter();update=result;checking=0;leave();
 return 0;
}
static void checkNow(void){
 enter();
 if(!checking){
  checking=1;update=0;
  H t=CreateThread(NULL,0,checkVersion,NULL,0,NULL);
  if(t)CloseHandle(t);else{checking=0;update=-1;}
 }
 leave();
}

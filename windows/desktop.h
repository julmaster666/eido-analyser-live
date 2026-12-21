static int autoCheck;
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
 D v[12]={1,english,theme,1,alpha,locked,showClock,autoNight,toTray,diagnostics+2*autoCheck+4*!autoHud+8*saveRuns+16*!standby+32*scaleIndex+128*!showLast+256*!showShrine,0,0};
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
  english=!!v[1];theme=v[2]%5;alpha=v[4]==153||v[4]==204?v[4]:255;
  locked=!!v[5];showClock=!!v[6];autoNight=!!v[7];toTray=!!v[8];diagnostics=v[9]&1;autoCheck=(v[9]>>1)&1;autoHud=!(v[9]&4);saveRuns=!!(v[9]&8);standby=!(v[9]&16);scaleIndex=(v[9]>>5)&3;showLast=!(v[9]&128);showShrine=!(v[9]&256);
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
#include "version.h"
enum { IDLE,CHECKING,CURRENT,NEWER,OLDER,UNAVAILABLE,FETCHING,READY,FAILED,INSTALLED,WRITE_ERROR,RESTORE_ERROR };
static int update,finished;
static char latest[32],digest[65];
static unsigned char imageData[2097152];
static D imageSize;
static D lastHttp,remoteError;
static int fromMain;
static D getRemote(W*server,W*url,void*dest,D cap){
 H h=WinHttpOpen(L("EidoAnalyser/0.11.0"),4,NULL,NULL,0),c=NULL,q=NULL;
 D disable=3,n=0,total=0,statusCode=0,len=4,got=0;
 U deadline=GetTickCount64()+30000;
 if(h&&WinHttpSetTimeouts(h,4000,4000,4000,5000))c=WinHttpConnect(h,server,443,0);
 if(c)q=WinHttpOpenRequest(c,L("GET"),url,NULL,NULL,NULL,0x00800000);
 if(q&&WinHttpSetOption(q,63,&disable,4)&&WinHttpSendRequest(q,L("Cache-Control: no-cache\r\n"),(D)-1,NULL,0,0,0)&&WinHttpReceiveResponse(q,NULL)
    &&WinHttpQueryHeaders(q,19|0x20000000,NULL,&statusCode,&len,NULL)&&statusCode==200){
  while(total<cap&&GetTickCount64()<deadline&&WinHttpReadData(q,(char*)dest+total,cap-total,&n)){
   if(!n){got=total;break;}
   total+=n;
  }
 }
 lastHttp=statusCode;remoteError=got?0:GetLastError();
 if(q)WinHttpCloseHandle(q);
 if(c)WinHttpCloseHandle(c);
 if(h)WinHttpCloseHandle(h);
 return got;
}
static int verified(void){
 H alg=NULL;unsigned char hash[32];char hex[65];
 if(imageSize<1024||imageData[0]!='M'||imageData[1]!='Z'||!digest[0])return 0;
 if(BCryptOpenAlgorithmProvider(&alg,L("SHA256"),NULL,0))return 0;
 int rc=BCryptHash(alg,NULL,0,imageData,imageSize,hash,32);
 BCryptCloseAlgorithmProvider(alg,0);
 if(rc)return 0;
 for(int i=0;i<32;i++)sprintf(hex+i*2,"%02x",(unsigned)hash[i]);
 return !strcmp(hex,digest);
}
static D updateWorker(H download){
 static char response[131072];
 int result=UNAVAILABLE;
 if(!download){
  fromMain=1;
  D n=getRemote(L("raw.githubusercontent.com"),L("/julmaster666/eido-analyser-live/refs/heads/main/downloads/version.json"),response,sizeof response-1);
  response[n]=0;
  int cmp=releaseInfo(response,latest,digest);
  if(cmp==-2||(cmp==1&&!digest[0])){
   fromMain=0;
   n=getRemote(L("api.github.com"),L("/repos/julmaster666/eido-analyser-live/releases/latest"),response,sizeof response-1);
   response[n]=0;cmp=releaseInfo(response,latest,digest);
  }
  result=cmp==1?NEWER:cmp==0?CURRENT:cmp==-1?OLDER:UNAVAILABLE;
 }else if(compareTag(latest)==1&&digest[0]){
  W url[192];char ascii[192];
  int n=fromMain?sprintf(ascii,"/julmaster666/eido-analyser-live/refs/heads/main/downloads/EidoAnalyser.exe"):sprintf(ascii,"/julmaster666/eido-analyser-live/refs/tags/%s/downloads/EidoAnalyser.exe",latest);
  for(int i=0;i<=n;i++)url[i]=(W)ascii[i];
  imageSize=getRemote(L("raw.githubusercontent.com"),url,imageData,sizeof imageData);
  result=verified()?READY:FAILED;
 }
 enter();finished=result;leave();
 return 0;
}
static void checkNow(int download){
 if(update==CHECKING||update==FETCHING||update==INSTALLED||update==RESTORE_ERROR)return;
 if(download&&update!=NEWER&&update!=FAILED)return;
 update=download?FETCHING:CHECKING;
 H t=CreateThread(NULL,0,updateWorker,(H)(I)download,0,NULL);
 if(t)CloseHandle(t);else update=UNAVAILABLE;
}
// Stage in the application folder. MoveFileW never replaces an existing file.
// Keep the original until the player manually restarts the portable app.
static int installUpdate(void){
 static W exe[1024],tmp[1056],backup[1056];
 D n=GetModuleFileNameW(NULL,exe,1024),written=0;
 if(!n||n>=1024||exe[1]!=':'||!verified()||compareTag(latest)!=1)return WRITE_ERROR;
 memcpy(tmp,exe,n*2);memcpy(backup,exe,n*2);
 memcpy(tmp+n,L(".new"),sizeof(L".new"));
 memcpy(backup+n,L(".0.11.0.bak"),sizeof(L".0.11.0.bak"));
 H f=CreateFileW(tmp,0x40000000,0,NULL,1,128,NULL);
 if(f==(H)-1)return WRITE_ERROR;
 int ok=WriteFile(f,imageData,imageSize,&written,NULL)&&written==imageSize&&FlushFileBuffers(f);
 CloseHandle(f);
 if(!ok||!MoveFileW(exe,backup)){DeleteFileW(tmp);return WRITE_ERROR;}
 if(MoveFileW(tmp,exe))return INSTALLED;
 if(!MoveFileW(backup,exe))return RESTORE_ERROR;
 DeleteFileW(tmp);return WRITE_ERROR;
}
static int available(void){
 return update==NEWER||update==FAILED||update==READY||update==WRITE_ERROR;
}

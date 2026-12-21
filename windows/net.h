#include "night.h"
// Separate worker. Only fixed-size numeric records may cross this boundary.
#define SERVER L("eido-analyser.onrender.com")
#define MAXWIRE 30000
static H lock,wake;
static int mode,generation,revision,status,latency;
static char code[33],secret[33],out[MAXWIRE],in[MAXWIRE],body[MAXWIRE+100];
static History outbound,received,copyNet;
static int seq,seen,connections;
static W viewerHeader[128];
static D replyCount;
static void prepareHeaders(int client){
 W *src=L("Content-Type: application/x-eido-live\r\n");
 int n=0;
 while(*src)viewerHeader[n++]=*src++;
 unsigned char random[16];
 if(client&&!BCryptGenRandom(NULL,random,16,2)){
  src=L("X-Eido-Viewer: ");
  while(*src)viewerHeader[n++]=*src++;
  for(int i=0;i<16;i++){
   viewerHeader[n++]="0123456789abcdef"[random[i]>>4];
   viewerHeader[n++]="0123456789abcdef"[random[i]&15];
  }
  viewerHeader[n++]=13;viewerHeader[n++]=10;
 }
 viewerHeader[n]=0;
}
static void enter(void){AcquireSRWLockExclusive(&lock);}
static void leave(void){ReleaseSRWLockExclusive(&lock);}
static int hexok(char*s){
 if(strlen(s)!=32)return 0;
 for(;*s;s++)if(!((*s>='0'&&*s<='9')||(*s>='a'&&*s<='f')))return 0;
 return 1;
}
static void snapshot(void){
 int n=hist.count;
 if(n&&bootUTC){
  U utc;GetSystemTimeAsFileTime(&utc);
  I age=(I)(utc/10000)-11644473600000LL-bootUTC-hist.runs[n-1].enc;
  if(age>3000000)n=0;
 }
 int first=n?n-1:0;
 while(first>0&&hist.runs[n-1].enc>=hist.runs[first-1].enc&&hist.runs[n-1].enc-hist.runs[first-1].enc<=3000000&&n-first<16)first--;
 enter();outbound.count=n-first;memcpy(outbound.runs,hist.runs+first,(n-first)*sizeof(Run));revision++;leave();SetEvent(wake);
}
static int encode(History*h){
 char*p=out;
 for(int i=0;i<h->count;i++){
  int data[45];memcpy(data,h->runs+i,sizeof data);
  for(int j=0;j<45;j++)p+=sprintf(p,"%d%c",data[j],j==44?';':',');
 }
 *p=0;return p-out;
}
_Static_assert(sizeof(Run)==45*4,"Wire layout");
static int decode(char*p,History*h){
 h->count=0;
 while(*p){
  if(h->count>=16)return 0;
  int data[45];
  for(int i=0;i<45;i++){
   if(*p<'0'||*p>'9')return 0;
   int t=0;
   while(*p>='0'&&*p<='9'){if(t>199999999)return 0;t=t*10+*p++-'0';}
   if(*p++!=(i==44?';':','))return 0;
   data[i]=t;
  }
  memcpy(h->runs+h->count++,data,sizeof data);
 }
 return 1;
}
static H session,conn;
static int post(W*host){
 if(!session){
  session=WinHttpOpen(L("EidoAnalyser/1"),1,NULL,NULL,0);if(!session)return 0;
  WinHttpSetTimeouts(session,3500,3500,3500,5500);
 }
 if(!conn)conn=WinHttpConnect(session,host,443,0);
 if(!conn)return 0;
 H req=WinHttpOpenRequest(conn,L("POST"),L("/api/live-v1"),NULL,NULL,NULL,0x00800000);
 if(!req)return 0;
 D disabled=3,len=(D)strlen(body),codeHTTP=0,size=4,total=0,n;
 int ok=0;
 if(WinHttpSetOption(req,63,&disabled,4)&&WinHttpSendRequest(req,viewerHeader,(D)-1,body,len,len,0)&&WinHttpReceiveResponse(req,NULL)
  &&WinHttpQueryHeaders(req,19|0x20000000,NULL,&codeHTTP,&size,NULL)&&codeHTTP==200){
   size=sizeof replyCount;
   if(!WinHttpQueryHeaders(req,65535|0x20000000,L("X-Eido-Count"),&replyCount,&size,NULL)||replyCount>33)replyCount=0;
   while(total<sizeof(in)-1&&WinHttpReadData(req,in+total,sizeof(in)-1-total,&n)){
    if(!n){in[total]=0;ok=1;break;}total+=n;
   }
 }
 WinHttpCloseHandle(req);return ok;
}
static void disconnect(void){
 if(conn)WinHttpCloseHandle(conn);
 if(session)WinHttpCloseHandle(session);
 session=conn=NULL;
}
static D worker(H unused){
 int wait=-1,last=-1,delay=500;
 for(;;){
  WaitForSingleObject(wake,(D)wait);
  enter();int g=generation,m=mode,r=revision;
  if(g!=last){seq=0;last=g;delay=500;prepareHeaders(m==2);}
  if(!m){leave();disconnect();wait=-1;continue;}
  if(m==1){memcpy(&copyNet,&outbound,sizeof copyNet);sprintf(body,"H%s:%d:",secret,r);}
  else sprintf(body,"R%s:%d",code,seq);
  leave();
  if(m==1){int n=encode(&copyNet);memcpy(body+strlen(body),out,n+1);}
  U startTime=GetTickCount64();
  int ok=post(SERVER),ms=(int)(GetTickCount64()-startTime),state=0,changed=0,next=seq;
  if(ok&&m==1&&hexok(in)){enter();if(g==generation&&!strcmp(code,in))state=1;leave();}
  if(ok&&m==2){
   if(!strcmp(in,"WAIT"))state=2;
   else if(seq&&!strcmp(in,"SAME"))state=1;
   else if(*in=='D'){
    char*p=in+1;next=0;
    while(*p>='0'&&*p<='9'&&next<100000000)next=next*10+*p++-'0';
    if(next>0&&next>=seq&&*p==':'&&decode(p+1,&copyNet)){changed=1;state=1;}
   }
  }
  enter();
  if(g==generation){
   status=state;latency=ms;connections=state==1?(int)replyCount:0;
   if(changed){seq=next;memcpy(&received,&copyNet,sizeof received);seen++;}
  }
  leave();
  if(state!=1)seq=0;
  if(!state)disconnect();
  wait=retry(&delay,state,m==1);
  // Coalesce host changes during outages without skipping backoff.
  if(!state&&m==1){
   U until=GetTickCount64()+wait;
   for(;;){
    U now=GetTickCount64();if(now>=until)break;
    WaitForSingleObject(wake,(D)(until-now));
    enter();int changedSession=g!=generation;leave();
    if(changedSession)break;
   }
   wait=0;
  }
 }
 return 0;
}

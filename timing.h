// Fixed memory. All times are milliseconds. Wire records contain integers only.
#define NONE (-2147483647)
#define LIMIT 48
typedef struct {
 int spawn,points[6],end,result,shrine,shards[4];
} Boss;
typedef struct {int enc,start,exit; Boss boss[3];} Run;
typedef struct {int count; Run runs[LIMIT];} History;
static History hist;
static int boss=-1,active,arrival,shrine,shards[4],gate;
static char line[16384];
static unsigned used;
static int skip;
#include "roster.h"
#include "cycle.h"
static void reset(void){
 resetClock();
 memset(squad,0,sizeof squad);memset(recent,0,sizeof recent);worm=confirmed=forcedAt=0;host[0]=suit[0]=0;
 memset(&hist,0,sizeof hist);used=skip=active=arrival=gate=shrine=0;boss=-1;
 memset(shards,0,sizeof shards);
}
static int lastLimbTime(Run*r,int j){
 int t=r->boss[j].points[j?5:3];
 return t&&r->start?t-r->start:NONE;
}
static int shrineTime(Run*r,int j){
 if(!j||!r->boss[j].shrine||!r->boss[j-1].end)return NONE;
 return r->boss[j].shrine-r->boss[j-1].end-15000;
}
static int water(Boss*b){return b->points[0]?b->points[0]-b->spawn:NONE;}
static int limb(Boss*b,int i){return b->points[i]&&b->points[i-1]?b->points[i]-b->points[i-1]-17186:NONE;}
static int cap(Boss*b,int j,int site){int t=b->points[j?5:3];return t&&b->end?b->end-t-(site?48099:48109):NONE;}
// A closed encounter with no confirmed extraction has exit == start.
// Do not turn missing timestamps into a zero-second extraction.
static int extractionTime(Run*r){return r->exit>r->start?r->exit-r->start:NONE;}
static int teraOnly(Run*r){
 return r->exit&&r->boss[0].result==1&&!r->boss[1].spawn;
}
static int teraTime(Run*r){
 return teraOnly(r)&&r->boss[0].end>r->start?r->boss[0].end-r->start:NONE;
}
static int realtime(Run*r){return r->boss[2].end?r->boss[2].end-r->enc+15000:NONE;}
static int closeEncounter(int when){
 if(!active||!hist.count)return 0;
 Run*r=hist.runs+hist.count-1;
 if(when&&when<r->enc)return 0;
 active=gate=shrine=0;boss=-1;
 if(!r->boss[0].spawn)hist.count--;
 else r->exit=when?when:r->start;
 return 1;
}
static int event(char*s){
 while(*s=='!')s++;
 int t=0;
 if(*s<'0'||*s>'9')return 0;
 while(*s>='0'&&*s<='9'){if(t>199999)return 0;t=t*10+*s++-'0';}
 t*=1000;
 if(*s=='.'){s++;for(int k=100;*s>='0'&&*s<='9';k/=10)t+=(*s++-'0')*k;}
 if(!bootUTC&&!strncmp(s," Sys [Diag]: Current time:",26)){char*utc=strstr(s,"[UTC: ");if(utc)bootUTC=bootTime(utc+6,t);}
 if(*s==' '&&(s[1]=='S'||s[1]=='G'))roster(s,t);
 if(strncmp(s," Script [Info]: ",16))return 0;
 s+=16;
 observeClock(s,t);
 if(!strncmp(s,"EidolonMP.lua: EIDOLONMP: Finalize Eidolon transition",53)){arrival=t;return closeEncounter(0);}
 if(!strcmp(s,"TeralystEncounter.lua: Starting Teralyst Encounter")){
  if(hist.count&&hist.runs[hist.count-1].enc==t)return 0;
  if(active&&gate)closeEncounter(0);
  if(hist.count==LIMIT){memmove(hist.runs,hist.runs+1,(LIMIT-1)*sizeof(Run));hist.count--;}
  Run*r=&hist.runs[hist.count++];memset(r,0,sizeof *r);
  r->enc=t;r->start=arrival&&arrival<=t?arrival:t;arrival=shrine=gate=0;active=1;boss=-1;
  memset(shards,0,sizeof shards);return 1;
 }
 if(!active)return 0;
 Run*r=&hist.runs[hist.count-1];if(t<r->enc)return 0;
 if(strstr(s,"EIDOLONMP: Start streaming to layer 0,")){gate=1;return 0;}
 if(gate&&strstr(s,"EndOfMatch.lua: Mission Succeeded"))return closeEncounter(t);
 if(gate&&strstr(s,"EndOfMatch.lua: Mission Failed"))return closeEncounter(0);
 if(!strncmp(s,"TeralystEncounter.lua: ",23)){
  if(strstr(s,"Current time is 22.00")){r->start=r->enc;return 1;}
  if(strstr(s,"Shrine enabled")){shrine=t;memset(shards,0,sizeof shards);return 0;}
  char*p=strstr(s,"Shards Consumed = ");
  if(p&&p[18]>='0'&&p[18]<='4'){int n=p[18]-'0';if(n)shards[n-1]=t;for(;n<4;n++)shards[n]=0;return 0;}
  if(strstr(s,"Teralyst spawned")||strstr(s,"Eidolon spawning SUCCESS")){
   if(boss>=2||(boss>=0&&!r->boss[boss].end))return 0;
   Boss*b=&r->boss[++boss];b->spawn=t;b->shrine=shrine;memcpy(b->shards,shards,sizeof shards);shrine=0;memset(shards,0,sizeof shards);return 1;
  }
 }
 if(boss<0||strncmp(s,"TeralystAvatarScript.lua: ",26))return 0;
 Boss*b=&r->boss[boss];if(b->end||t<b->spawn)return 0;
 if(!strcmp(s+26,"Weakpoint Destroyed")){
  for(int i=0;i<(boss?6:4);i++){
   if(b->points[i]>=t)return 0;
   if(!b->points[i]){b->points[i]=t;return 1;}
  }
 }
 if(!strcmp(s+26,"Teralyst Captured")||!strcmp(s+26,"Teralyst Killed")||!strcmp(s+26,"Teralyst Dead")){
  b->end=t;b->result=s[35]=='C'?1:2;return 1;
 }
 return 0;
}
static int feed(char*data,unsigned n){
 int changes=0;
 while(n){
  char*end=memchr(data,'\n',n);
  unsigned len=end?(unsigned)(end-data):n;
  if(!skip){
   if(len>=sizeof(line)-used||memchr(data,0,len))skip=1;
   else{memcpy(line+used,data,len);used+=len;}
  }
  if(!end)break;
  if(!skip){
   if(used&&line[used-1]=='\r')used--;
   line[used]=0;changes+=event(line);
  }
  used=skip=0;data=end+1;n-=len+1;
 }
 return changes;
}

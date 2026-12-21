#include "api.h"
#include "../timing.h"
#include "net.h"
#include "version.h"
int main(void){
 reset();
 History a={0},b={0};
 a.count=16;
 for(int i=0;i<16;i++){
  a.runs[i].enc=10000+i;
  a.runs[i].boss[2].points[4]=1999999999;
 }
 if(encode(&a)>9000||!decode(out,&b)||b.count!=16||b.runs[15].boss[2].points[4]!=1999999999)return 1;
 if(decode("1,2,3;",&b)||decode("abc",&b)||decode("2000000000,",&b))return 2;
 int delay=500;
 for(int i=0;i<8;i++)if(retry(&delay,0,0)!=(i<4?500<<i:8000))return 3;
 if(retry(&delay,1,0)!=450||delay!=500||retry(&delay,2,0)!=1500)return 4;
 if(summarize(&hist).best!=NONE)return 5;
 hist.count=4;
 for(int i=0;i<4;i++){
  Run*r=hist.runs+i;
  r->enc=i?9000000+i*500000:100;
  for(int j=0;j<3;j++){r->boss[j].result=1;r->boss[j].points[j?5:3]=1;}
  r->boss[2].end=r->enc+450000+i*1000;
 }
 History single={.count=1};single.runs[0]=hist.runs[2];
 Summary once=summarize(&single);
 if(firstRun(&single)!=0||once.attempts!=1||once.full!=1||once.best!=once.average||once.best!=467000)return 10;
 hist.runs[3].boss[2].result=2;
 Summary s=summarize(&hist);
 if(s.attempts!=3||s.full!=2||s.caps[0]!=3||s.caps[2]!=2||s.best!=466000||s.average!=466500)return 6;
 Run sample={.start=10000};
 if(lastLimbTime(&sample,0)!=NONE||shrineTime(&sample,0)!=NONE||shrineTime(&sample,1)!=NONE)return 11;
 sample.boss[0].points[3]=89912;sample.boss[0].end=138011;
 sample.boss[1].shrine=163484;sample.boss[1].points[5]=252272;
 sample.boss[1].end=300371;sample.boss[2].shrine=315357;
 if(lastLimbTime(&sample,0)!=79912||lastLimbTime(&sample,1)!=242272||
    shrineTime(&sample,1)!=10473||shrineTime(&sample,2)!=-14)return 12;
 char tag[32],hash[65];
 if(compareTag("v0.13.0-beta")!=1||compareTag("v0.10.0-beta")!=-1||compareTag(VERSION)!=0||compareTag("v0.5.0")!=-1)return 7;
 if(compareTag("v1.0.0/..")!=-2||compareTag("v1..0")!=-2)return 8;
 if(releaseInfo("{\"tag_name\":\"v0.13.0-beta\",\"body\":\"EXE-SHA256=0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef\"}",tag,hash)!=1||strlen(hash)!=64)return 9;
 reset();
 // No hunt, no run. Repeat with split lines and duplicate gate notifications.
 for(int i=1;i<=8;i++){
  char visits[1300];int base=i*140;
  int len=sprintf(visits,
   "%d.000 Script [Info]: EidolonMP.lua: EIDOLONMP: Finalize Eidolon transition\n"
   "%d.001 Script [Info]: TeralystEncounter.lua: Starting Teralyst Encounter\n"
   "%d.010 Script [Info]: EIDOLONMP: Start streaming to layer 0,\n"
   "%d.020 Script [Info]: EndOfMatch.lua: Mission Succeeded\n"
   "%d.000 Script [Info]: TeralystEncounter.lua: Starting Teralyst Encounter\n"
   "%d.001 Script [Info]: TeralystEncounter.lua: Teralyst spawned\n"
   "%d.002 Script [Info]: TeralystAvatarScript.lua: Weakpoint Destroyed\n"
   "%d.000 Script [Info]: TeralystAvatarScript.lua: Teralyst Captured\n"
   "%d.000 Script [Info]: EIDOLONMP: Start streaming to layer 0,\n"
   "%d.000 Script [Info]: EndOfMatch.lua: Mission Succeeded\n"
   "%d.001 Script [Info]: EndOfMatch.lua: Mission Succeeded\n",
   base,base,base,base,base+1,base+1,base+1,base+100,base+106,base+110,base+110);
  for(int n=0;n<len;n++)feed(visits+n,1);
  if(active||hist.count!=i||teraTime(hist.runs+i-1)!=99000||extractionTime(hist.runs+i-1)!=109000)return 13;
 }
 encode(&hist);
 if(!decode(out,&b)||b.count!=8)return 14;
 Summary teras=summarize(&b);
 if(teras.full||teras.teras!=8||teras.teraBest!=99000||teras.teraAverage!=99000||teras.attempts!=8)return 15;
 char missing[]="1400.000 Script [Info]: TeralystEncounter.lua: Starting Teralyst Encounter\n"
  "1401.000 Script [Info]: TeralystEncounter.lua: Teralyst spawned\n"
  "1402.000 Script [Info]: EIDOLONMP: Start streaming to layer 0,\n"
  "1403.000 Script [Info]: EidolonMP.lua: EIDOLONMP: Finalize Eidolon transition\n";
 feed(missing,sizeof missing-1);
 if(active||hist.count!=9||!hist.runs[8].exit||extractionTime(hist.runs+8)!=NONE)return 16;
 return 0;
}

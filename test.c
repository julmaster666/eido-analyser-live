#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "timing.h"
#include "cycle.h"
static void sample(const char*s){for(;*s;s++)feed((char*)s,1);}
int main(void){
 const long long dawn=1797697921345LL;
 assert(cetus(dawn).day&&cetus(dawn).seconds==5999);
 assert(!cetus(dawn-1).day&&cetus(dawn-1).seconds==1);
 assert(cetus(dawn+5998873).seconds==1);
 assert(!cetus(dawn+5998874).day&&cetus(dawn+5998874).seconds==3000);
 assert(cetus(dawn+8998874).progress==0);
 reset();
 sample("5.001 Script [Info]: TeralystEncounter.lua: Starting Teralyst Encounter\r\n"
 "!10.001 Script [Info]: TeralystEncounter.lua: Teralyst spawned\n"
 "10.051 Script [Info]: TeralystAvatarScript.lua: Weakpoint Destroyed\n"
 "27.225 Script [Info]: TeralystAvatarScript.lua: Weakpoint Destroyed\n"
 "27.225 Script [Info]: TeralystAvatarScript.lua: Weakpoint Destroyed\n");
 Boss*b=&hist.runs[0].boss[0];
 assert(hist.count==1&&water(b)==50&&limb(b,1)==-12&&!b->points[2]);
 assert(cap(b,0,1)==NONE&&realtime(hist.runs)==NONE);
 sample("44.411 Script [Info]: TeralystAvatarScript.lua: Weakpoint Destroyed\n"
 "61.597 Script [Info]: TeralystAvatarScript.lua: Weakpoint Destroyed\n"
 "109.698 Script [Info]: TeralystAvatarScript.lua: Teralyst Captured\n");
 assert(cap(b,0,1)==2&&cap(b,0,0)==-8&&b->result==1);
 reset();assert(!hist.count);
 for(int i=1;i<=100;i++){char buf[200];sprintf(buf,"%d.001 Script [Info]: TeralystEncounter.lua: Starting Teralyst Encounter\n",i);sample(buf);}
 assert(hist.count==LIMIT&&hist.runs[0].enc==53001);
 puts("timing OK");
}

#ifndef EIDO_CYCLE_H
#define EIDO_CYCLE_H
// UTC milliseconds. A timestamped Plains observation supersedes the
// offline reference for one cycle. Never anchor an old run to app startup.
typedef struct { int day, seconds, progress, observed; } Phase;
static long long bootUTC,logDawn,observedUTC,nightAt;
static int inNight=-1;
static void resetClock(void){bootUTC=logDawn=observedUTC=nightAt=0;inNight=-1;}
static int readNumber(char**p){
 int v=0;
 while(**p==' ')(*p)++;
 if(**p<'0'||**p>'9')return -1;
 while(**p>='0'&&**p<='9'){if(v>9999)return -1;v=v*10+*(*p)++-'0';}
 return v;
}
static long long bootTime(char*p,int t){
 if(strlen(p)<23||p[3]!=' '||p[7]!=' ')return 0;
 p+=4;int m=0;
 while(m<12&&strncmp(p,"JanFebMarAprMayJunJulAugSepOctNovDec"+m*3,3))m++;
 if(m==12)return 0;
 p+=4;int d=readNumber(&p),h=readNumber(&p);
 if(*p++!=':')return 0;
 int min=readNumber(&p);
 if(*p++!=':')return 0;
 int s=readNumber(&p),y=readNumber(&p);
 if(y<2020||y>2099||d<1||d>31||h<0||h>23||min<0||min>59||s<0||s>59)return 0;
 int days=(y-1970)*365+(y-1969)/4+d-1;
 for(int i=0;i<m;i++)days+="\037\034\037\036\037\036\037\037\036\037\036\037"[i]+(i==1&&y%4==0);
 return ((long long)days*86400+h*3600+min*60+s)*1000-t;
}
static void observeClock(char*s,int t){
 if(!bootUTC||strncmp(s,"TeralystEncounter.lua: ",23))return;
 s+=23;
 if(!strcmp(s,"It's nighttime!")){inNight=1;return;}
 if(!strcmp(s,"It's daytime!")){inNight=0;return;}
 if(strncmp(s,"Current time is ",16))return;
 s+=16;int h=readNumber(&s);
 if(h<0||h>23)return;
 int fraction=0;
 if(*s=='.'){s++;for(int k=100000;k&&*s>='0'&&*s<='9';k/=10)fraction+=(*s++-'0')*k;}
 int night=h>=22||h<6;
 if(inNight>=0&&night!=inNight)return;
 int hours=h*1000000+fraction;
 long long stamp=bootUTC+t;
 int elapsed=(int)((long long)((hours+24000000-(night?22000000:6000000))%24000000)*375/1000);
 if(night&&elapsed<5000)nightAt=stamp-elapsed;
 if(night&&nightAt&&stamp>=nightAt&&stamp-nightAt<3000000)logDawn=nightAt+3000000;
 else logDawn=stamp-elapsed+(night?3000000:0);
 observedUTC=stamp;
}
static Phase cetus(long long now){
 const int period=8998874,day=5998874;
 int observed=observedUTC&&now>=observedUTC-2000&&now-observedUTC<period;
 long long dawn=observed?logDawn:1797697921345LL;
 int elapsed=(int)(((now-dawn)%period+period)%period);
 int light=elapsed<day;
 int span=light?day:period-day,remaining=(light?day:period)-elapsed;
 Phase p={light,(remaining+999)/1000,(int)((long long)(span-remaining)*1000/span),observed};
 return p;
}
#endif

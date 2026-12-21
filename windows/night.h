static int complete(Run*r){
 for(int i=0;i<3;i++)if(r->boss[i].result!=1||!r->boss[i].points[i?5:3])return 0;
 return 1;
}
// A daylight gap exceeds a full night. Never mix runs across a log reset.
static int firstRun(History*h){
 int last=h->count-1,i=last;
 while(i>0&&h->runs[i-1].enc<=h->runs[i].enc&&h->runs[last].enc-h->runs[i-1].enc<3000000)i--;
 return i<0?0:i;
}
typedef struct {int attempts,full,teras,teraBest,teraAverage,caps[3],average,best;} Summary;
static Summary summarize(History*h){
 Summary s={.best=NONE,.average=NONE,.teraBest=NONE,.teraAverage=NONE};
 int timedTeras=0;
 long long sum=0,teraSum=0;
 for(int i=firstRun(h);i<h->count;i++){
  Run*r=h->runs+i;
  s.attempts++;
  for(int j=0;j<3;j++)s.caps[j]+=r->boss[j].result==1;
  if(teraOnly(r)){
   int t=teraTime(r);
   s.teras++;
   if(t!=NONE){timedTeras++;teraSum+=t;if(s.teraBest==NONE||t<s.teraBest)s.teraBest=t;}
   continue;
  }
  int t=realtime(r);
  if(!complete(r)||t<=0)continue;
  if(s.best==NONE||t<s.best)s.best=t;
  sum+=t;s.full++;
 }
 if(timedTeras)s.teraAverage=(int)((teraSum+timedTeras/2)/timedTeras);
 if(s.full)s.average=(int)((sum+s.full/2)/s.full);
 return s;
}
static int retry(int *delay,int state,int hostingMode){
 if(state){*delay=500;return hostingMode?4000:state==2?1500:450;}
 int wait=*delay;
 if(wait<8000)*delay*=2;
 return wait;
}

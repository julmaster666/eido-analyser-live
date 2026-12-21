/* Same offline reference as Eido Analyser's web clock. UTC milliseconds. */
typedef struct { int day, seconds, progress; } Phase;
static Phase cetus(long long now){
 const int period=8998874,day=5998874;
 int elapsed=(int)(((now-1797697921345LL)%period+period)%period);
 int light=elapsed<day;
 int span=light?day:period-day,remaining=(light?day:period)-elapsed;
 Phase p={light,(remaining+999)/1000,(int)((long long)(span-remaining)*1000/span)};
 return p;
}

// Local UI only. Never included in Run or History.
typedef struct {char name[48],frame[40];int at;} Player;
static Player recent[8],squad[4];
static char suit[40],host[48];
static int suitAt,worm,forcedAt,confirmed;
static void cleanName(char*out,char*p,char*end){
 int n=0;
 while(p<end&&n<47){
  unsigned char ch=*p++;
  if(ch>=0xee&&ch<=0xef&&end-p>=2){p+=2;continue;}
  if(ch>=32&&ch<127)out[n++]=ch;
 }
 while(n&&out[n-1]==' ')n--;
 out[n]=0;
}
static void roster(char*s,int t){
 if(strstr(s,"EIDOLONMP: JoinMP. Force host="))forcedAt=strstr(s,"Force host=true")?t:0;
 if(strstr(s,"TeralystEncounter.lua: Starting Teralyst Encounter")){
  memset(squad,0,sizeof squad);worm=0;host[0]=0;
  confirmed=forcedAt&&t>=forcedAt&&t-forcedAt<300000;forcedAt=0;
 }
 char*p=strstr(s,"compatible with /Lotus/Powersuits/");
 if(p){
  p+=strlen("compatible with /Lotus/Powersuits/");
  char*q=strstr(p,"/");if(!q||q-p>28||p==q)return;
  int n=(int)(q-p);q++;
  if(strncmp(p,q,n))return;
  char*extra=q+n;
  if(*extra!=','&&strncmp(extra,"Prime,",6)&&strncmp(extra,"Umbra,",6))return;
  memcpy(suit,p,n);suit[n]=0;
  if(*extra!=',')memcpy(suit+n,*extra=='P'?" Prime":" Umbra",7);
  suitAt=t;return;
 }
 char*q;
 if((p=strstr(s,"SendLoadOut: "))&&(q=strstr(p+13," loadout received"))){
  if(suit[0]&&t>=suitAt&&t-suitAt<=100){
   memmove(recent+1,recent,7*sizeof(Player));cleanName(recent[0].name,p+13,q);
   memcpy(recent[0].frame,suit,40);recent[0].at=t;
  }
  suit[0]=0;
 }
 if(!active)return;
 if(strstr(s,"WormHole.lua: NotifyHostRemoveCount")||strstr(s,"/PowersuitAbilities/Anti/WormholeDeath (garbage owner)"))worm=1;
 if(confirmed&&(p=strstr(s,"Sys [Info]: "))&&(q=strstr(p+12," ignored (is local: 1)"))){
  char temp[48]={0};cleanName(temp,p+12,q);
  if(*host&&strcmp(temp,host))confirmed=0;
  else memcpy(host,temp,48);
 }
 if((p=strstr(s,"Game [Info]: "))&&(q=strstr(p+13," - new avatar: TennoAvatar"))){
  char temp[48]={0};cleanName(temp,p+13,q);if(!*temp)return;
  for(int i=0;i<4;i++){
   if(*squad[i].name&&strcmp(temp,squad[i].name))continue;
   memcpy(squad[i].name,temp,48);
   for(int k=0;k<8;k++)if(!strcmp(temp,recent[k].name)&&t-recent[k].at>=0&&t-recent[k].at<60000){
    memcpy(squad[i].frame,recent[k].frame,40);break;
   }
   break;
  }
 }
}
static int rosterLabel(char*dst,Run*r){
 int known=0,n=0;
 for(int i=0;i<4;i++)if(confirmed&&!strcmp(host,squad[i].name)&&*squad[i].frame&&strncmp(squad[i].frame,"Nova",4)&&strncmp(squad[i].frame,"AntiMatter",10))known=1;
 int duo=r->boss[1].shards[1]&&!r->boss[1].shards[2]&&r->boss[2].shards[1]&&!r->boss[2].shards[2]&&!squad[2].name[0];
 for(int i=0;i<4&&*squad[i].name;i++){
  char*f=squad[i].frame;
  n+=sprintf(dst+n,"%.14s / %.14s   ",squad[i].name,*f?f:known&&duo&&worm?"Nova ?":"?");
 }
 return n;
}

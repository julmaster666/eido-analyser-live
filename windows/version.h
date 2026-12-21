#define VERSION "v0.8.0-beta"
// Strict release tags. Stable builds sort after betas of the same version.
static int parseTag(const char*s,int v[4]){
 if(*s++!='v')return 0;
 for(int i=0;i<3;i++){
  if(i&&*s++!='.')return 0;
  if(*s<'0'||*s>'9'||(*s=='0'&&s[1]>='0'&&s[1]<='9'))return 0;
  v[i]=0;
  while(*s>='0'&&*s<='9'){
   if(v[i]>=10000)return 0;
   v[i]=10*v[i]+*s++-'0';
  }
 }
 v[3]=!*s;
 return !*s||!strcmp(s,"-beta");
}
static int compareTag(char*tag){
 int a[4],b[4];
 if(!parseTag(tag,a)||!parseTag(VERSION,b))return -2;
 for(int i=0;i<4;i++)if(a[i]!=b[i])return a[i]>b[i]?1:-1;
 return 0;
}
static int releaseInfo(char*json,char*tag,char*hash){
 char*p=strstr(json,"\"tag_name\"");
 if(!p)return -2;
 p+=10;while(*p==' '||*p==':')p++;
 if(*p++!='"')return -2;
 int i=0;while(i<30&&p[i]&&p[i]!='"'){tag[i]=p[i];i++;}
 tag[i]=0;if(p[i]!='"')return -2;
 int cmp=compareTag(tag);
 hash[0]=0;
 p=strstr(p,"EXE-SHA256=");
 if(cmp==1&&p){
  p+=11;
  for(i=0;i<64;i++)if(!((p[i]>='0'&&p[i]<='9')||(p[i]>='a'&&p[i]<='f')))return cmp;
  memcpy(hash,p,64);hash[64]=0;
 }
 return cmp;
}

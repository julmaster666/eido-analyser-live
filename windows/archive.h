// Local opt-in. Write only numeric hunt results to new files.
static W folder[260];
static int archiveResult;
static D folderSize(W*s){D n=0;while(n<260&&s[n])n++;return n;}
static int validFolder(W*s){
 D n=folderSize(s);
 if(n<3||n>196||s[1]!=':'||s[2]!='\\')return 0;
 W root[]={s[0],':','\\',0};
 if(GetDriveTypeW(root)!=3)return 0;
 D a=GetFileAttributesW(s);
 return a!=0xffffffffu&&(a&16)&&!(a&0x400);
}
static void saveFolder(void){
 prefs(1);
 if(RegSetKeyValueA(USERKEY,PREFKEY,"Archive",3,folder,(folderSize(folder)+1)*2))persistError=1;
}
static void loadFolder(void){
 D n=sizeof folder;
 if(RegGetValueA(USERKEY,PREFKEY,"Archive",8,NULL,folder,&n)||n<2||n%2||n>sizeof folder||folder[n/2-1]||folderSize(folder)>196)folder[0]=0;
 if(!folder[0])saveRuns=0;
}
static void pickFolder(void){
 static W display[260],choice[260];
 struct {H owner,root;W*display,*title;D flags;H callback;I data;int image;} bi={
 win,NULL,display,english?L("Choose a local folder for CSV files"):L("Choisir un dossier local pour les fichiers CSV"),0x51,NULL,0,0};
 H item=SHBrowseForFolderW(&bi);
 if(!item)return;
 int ok=SHGetPathFromIDListW(item,choice);CoTaskMemFree(item);
 if(!ok||!validFolder(choice)){archiveResult=-1;return;}
 memcpy(folder,choice,sizeof folder);saveRuns=1;archiveResult=0;saveFolder();
}
static void openFolder(void){
 if(!validFolder(folder)||ShellExecuteW(win,L("explore"),folder,NULL,NULL,1)<=32)archiveResult=-1;
 else archiveResult=0;
}
static int writeRun(Run*r){
 static W target[260];
 static char csv[2048];
 if(!validFolder(folder))return -1;
 D len=folderSize(folder);memcpy(target,folder,len*2);
 if(target[len-1]!='\\')target[len++]='\\';
 char file[64];int n=sprintf(file,"Eido-%08x%08x-%010d.csv",(D)((U)bootUTC>>32),(D)bootUTC,r->enc);
 for(int i=0;i<=n;i++)target[len+i]=(W)file[i];
 char*p=csv;
 p+=sprintf(p,"Eidolon,Result,Water_ms,Limb2_ms,Limb3_ms,Limb4_ms,Limb5_ms,Limb6_ms,Capshot_ms,RealTime_ms,Extraction_ms\r\n");
 for(int j=0;j<3;j++){
  Boss*b=r->boss+j;if(!b->spawn)continue;
  p+=sprintf(p,"%s,%s",name(j),b->result==1?"Capture":b->result==2?"Kill":"Unfinished");
  for(int k=0;k<9;k++){
   int t=k==0?water(b):k<6?limb(b,k):k==6?cap(b,j,1):k==7?realtime(r):r->exit?r->exit-r->start:NONE;
   *p++=',';if(t!=NONE)p+=sprintf(p,"%d",t);
  }
  *p++='\r';*p++='\n';
 }
 H f=CreateFileW(target,0x40000000,0,NULL,1,128,NULL);
 if(f==(H)-1)return GetLastError()==80?2:-1;
 D bytes=0;
 int ok=WriteFile(f,csv,(D)(p-csv),&bytes,NULL)&&bytes==(D)(p-csv);
 CloseHandle(f);
 if(!ok)DeleteFileW(target);
 return ok?1:-1;
}
static void archiveTick(void){
 // Ignore historical runs on startup, client snapshots and log rotation.
 static int tracked;
 static I sessionBoot;
 if(!local||!saveRuns||fileState!=1||!hist.count){tracked=0;return;}
 Run*r=hist.runs+hist.count-1;
 if(tracked&&sessionBoot==bootUTC){
  for(int i=hist.count-1;i>=0;i--){
   Run*prev=hist.runs+i;
   if(prev->enc==tracked){
    if(prev->exit)archiveResult=writeRun(prev);
    break;
   }
  }
 }
 tracked=r->exit?0:r->enc;sessionBoot=bootUTC;
}

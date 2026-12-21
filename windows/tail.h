// Fixed local path. Reject remote paths and final reparse points. Share with Warframe.
static W path[1024];
static D identity[3];
static U offset;
static char block[65536];
static int fileState;
static int prepare(void){
 D n=GetEnvironmentVariableW(L("LOCALAPPDATA"),path,980);
 if(n<3||n>=980||path[1]!=':'||path[2]!='\\')return 0;
 memcpy(path+n,L("\\Warframe\\EE.log"),sizeof(L"\\Warframe\\EE.log"));return 1;
}
static int tail(void){
 H f=CreateFileW(path,0x80000000u,7,NULL,3,0x00200000,NULL);
 fileState=0;
 if(f==(H)-1)return 0;
 D a[13]={0},got=0;int dirty=0;
 if(GetFileInformationByHandle(f,a)&&!(a[0]&(0x400|0x10))){
  U size=((U)a[8]<<32)|a[9];
  if(a[7]!=identity[0]||a[11]!=identity[1]||a[12]!=identity[2]||size<offset){
   reset();dirty=1;offset=0;identity[0]=a[7];identity[1]=a[11];identity[2]=a[12];
  }
  fileState=1;
  if(size>offset){
   if(!SetFilePointerEx(f,offset,NULL,0))fileState=0;
   for(int i=0;fileState&&i<16&&size>offset;i++){
    D want=size-offset>sizeof block?sizeof block:(D)(size-offset);
    if(!ReadFile(f,block,want,&got,NULL)||!got){fileState=0;break;}
    dirty|=feed(block,got);offset+=got;
   }
   if(fileState&&size>offset)fileState=2;
  }
 }
 CloseHandle(f);return dirty;
}

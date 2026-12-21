// The private publishing key never appears in the UI. Generate the viewer
// identifier locally with the same domain prefix as the relay.
static int viewerCode(char *key,char *viewer){
 H algorithm=NULL;
 unsigned char digest[32];
 char input[64];
 int len=sprintf(input,"eido-v1:%s",key);
 if(BCryptOpenAlgorithmProvider(&algorithm,L("SHA256"),NULL,0))return 0;
 int rc=BCryptHash(algorithm,NULL,0,input,len,digest,32);
 BCryptCloseAlgorithmProvider(algorithm,0);
 if(rc)return 0;
 for(int i=0;i<16;i++)sprintf(viewer+i*2,"%02x",(unsigned)digest[i]);
 return 1;
}

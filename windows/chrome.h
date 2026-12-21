// Only subclass our own buttons. No global pointer or keyboard hooks.
static H originals[35];
static int hot,amount[35];
static I hoverProc(H w,D msg,U wp,I lp){
 int i=1;while(i<=34&&buttons[i]!=w)i++;
 if(i>34||!originals[i])return DefWindowProcA(w,msg,wp,lp);
 if(msg==512&&hot!=i){
  struct {D size,flags;H child;D time;} track={sizeof track,2,w,0};
  if(TrackMouseEvent(&track)){hot=i;SetTimer(win,2,20,NULL);}
 }else if((msg==675||(msg==24&&!wp))&&hot==i){hot=0;SetTimer(win,2,20,NULL);}
 return CallWindowProcA(originals[i],w,msg,wp,lp);
}
static void animate(void){
 int moving=0;
 for(int i=1;i<=34;i++){
  int goal=i==hot?6:0;
  if(amount[i]!=goal){
   amount[i]+=amount[i]<goal?1:-1;moving=1;
   InvalidateRect(buttons[i],NULL,0);
  }
 }
 if(!moving)KillTimer(win,2);
}
static D mix(D a,D b,D n){
 D out=0;
 for(int i=0;i<24;i+=8)out|=((((a>>i)&255)*(12-n)+((b>>i)&255)*n)/12)<<i;
 return out;
}
static void symbol(H dc,int id,int x,int y,D c){
 if(id==34){
  for(int i=-5;i<=5;i++){rect(dc,x+i,y+i,2,2,c);rect(dc,x+i,y-i,2,2,c);}
 }else if(id==33)rect(dc,x-6,y,13,2,c);
 else if(id==18){
  for(int i=-1;i<=1;i++){rect(dc,x-7,y+5*i,15,1,c);rect(dc,x-1+4*i,y-2+5*i,3,5,c);}
 }else if(id==30){
  for(int i=0;i<8;i++){int a=i<4?i:7-i;rect(dc,x-6+a,y+i,13-a*2,1,c);}
  rect(dc,x-6,y-5,13,5,c);rect(dc,x-2,y-2,5,5,BASE);
 }else if(id==5){
  rect(dc,x-7,y-5,15,10,c);rect(dc,x-6,y-4,13,8,PANEL);rect(dc,x-3,y+6,7,1,c);
 }
}

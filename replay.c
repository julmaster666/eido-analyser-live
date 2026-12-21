#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "timing.h"
int main(int argc,char**argv){
 char data[65536];int n;reset();
 while((n=fread(data,1,argc>1?atoi(argv[1]):65536,stdin)))feed(data,n);
 for(int i=0;i<hist.count;i++){
 Run*r=hist.runs+i;printf("%d %d %d %d",r->enc,r->start,r->exit,realtime(r));
 for(int j=0;j<3;j++){Boss*b=r->boss+j;printf(" %d %d %d %d",b->result,water(b),cap(b,j,1),cap(b,j,0));for(int k=1;k<(j?6:4);k++)printf(" %d",limb(b,k));printf(" %d",b->shrine);for(int k=0;k<4;k++)printf(" %d",b->shards[k]);}puts("");}
}

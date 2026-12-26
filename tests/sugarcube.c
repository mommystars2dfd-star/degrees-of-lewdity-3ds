#include "runtime.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
static void check(int ok,View *v,const char *step){
 if(!ok){fprintf(stderr,"FAIL %s: %s | %s | %s\n",step,v->title,v->body,v->error);assert(ok);}
}
static void wait_for(Runtime *r,View *v,const char *body,int choices){
 for(int i=0;i<300;i++){
   runtime_tick(r);
   if(strstr(v->body,body)&&v->count==choices)return;
   struct timespec delay={0,10000000};nanosleep(&delay,NULL);
 }
 check(0,v,body);
}
int main(int argc,char **argv){
 assert(argc==3);View v;Runtime *r=runtime_open(argv[1],argv[2],&v);
 check(r!=NULL,&v,"open");wait_for(r,&v,"Ready.",2);
 check(strstr(v.title,"SugarCube 2.36.1")&&!strcmp(v.choices[0],"Continue")&&!v.error[0],&v,"boot");
 runtime_choose(r,0);wait_for(r,&v,"Value: 10",1);
 check(!v.error[0],&v,"click and macro state");
 runtime_back(r);wait_for(r,&v,"Ready.",2);
 runtime_choose(r,0);wait_for(r,&v,"Value: 10",1);
 check(!v.error[0],&v,"restored history state");
 check(!strcmp(v.choices[0],"Save test"),&v,"save link");
 runtime_choose(r,0);check(!v.error[0],&v,"save");
 runtime_close(r);
 r=runtime_open(argv[1],argv[2],&v);check(r!=NULL,&v,"reopen");wait_for(r,&v,"Ready.",2);
 check(!strcmp(v.choices[1],"Load test"),&v,"load link");
 runtime_choose(r,1);wait_for(r,&v,"Value: 10",1);
 check(!v.error[0],&v,"loaded native engine save");
 runtime_close(r);
 puts("PASS: unmodified SugarCube boot, click, macro state, history, actual Save.slots persistence across restart");
 return 0;
}

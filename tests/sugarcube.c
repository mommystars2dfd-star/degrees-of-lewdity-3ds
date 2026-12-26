#include "runtime.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
static void check(int ok,View *v,const char *step){
 if(!ok){fprintf(stderr,"FAIL %s: %s | %s | %s\n",step,v->title,v->body,v->error);for(int i=0;i<v->count;i++)fprintf(stderr,"choice %d: %s\n",i,v->choices[i]);assert(ok);}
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
 assert(argc==3||argc==4);View v;Runtime *r=runtime_open(argv[1],argv[2],&v);
 check(r!=NULL,&v,"open");wait_for(r,&v,"Ready.",2);
 if(argc==4){RuntimeStats stats;assert(runtime_stats(r,&stats));printf("Cold engine: peak QuickJS heap %zu bytes; resource bytes read %llu\n",stats.heap_peak,(unsigned long long)stats.resource_bytes);if(!strcmp(argv[3],"combined")){check(stats.heap_peak<40*1024*1024&&stats.resource_bytes<9*1024*1024&&strstr(v.body,"External: 120")&&strstr(v.body,"Script: 42"),&v,"combined target scale fixture");}else if(strcmp(argv[3],"script"))check(stats.resource_bytes<2*1024*1024&&stats.heap_peak<20*1024*1024,&v,"lazy startup read budget");else check(strstr(v.body,"Script: 42")!=NULL,&v,"large script executed");if(!strcmp(argv[3],"assets"))check(strstr(v.body,"External: 120")!=NULL,&v,"external JS used an indexed resource");}
 check(strstr(v.title,"SugarCube 2.36.1")&&!strcmp(v.choices[0],"Continue")&&!v.error[0]&&!v.model,&v,"boot");
 runtime_choose(r,0);wait_for(r,&v,"Value: 10",3);
 check(!v.error[0]&&v.model&&v.input[0],&v,"click, model and macro state");
 runtime_back(r);wait_for(r,&v,"Ready.",2);check(!v.model,&v,"clear model on back");
 runtime_choose(r,0);wait_for(r,&v,"Value: 10",3);
 check(!v.error[0]&&v.model,&v,"restored history state");
 check(runtime_text(r,0,"Nova"),&v,"native text input");
 check(!strcmp(v.values[0],"Nova"),&v,"DOM text value");
 runtime_choose(r,1);wait_for(r,&v,"Call sign: Nova",2);
 check(v.model&&strstr(v.body,"Unarmored"),&v,"engine received text");
 unsigned before=v.model[100*400+200];
 runtime_choose(r,0);wait_for(r,&v,"Equipped.",2);
 check(v.model&&v.model[100*400+200]!=before,&v,"actual model pixels changed");
 check(!strcmp(v.choices[1],"Save test"),&v,"save link");
 runtime_choose(r,1);check(!v.error[0],&v,"save");
 runtime_close(r);
 r=runtime_open(argv[1],argv[2],&v);check(r!=NULL,&v,"reopen");wait_for(r,&v,"Ready.",2);
 runtime_choose(r,1);wait_for(r,&v,"Call sign: Nova",2);
 check(!v.error[0]&&v.model&&strstr(v.body,"Equipped."),&v,"loaded native engine save/model");
 runtime_close(r);
 puts("PASS: actual SugarCube navigation, model pixels, text input, history and Save.slots with persistence");
 return 0;
}

#include "runtime.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void check(int ok,View *v,const char *step){
 if(!ok){fprintf(stderr,"FAIL %s: %s | %s | %s\n",step,v->title,v->body,v->error);assert(ok);}
}
int main(int argc,char **argv){
 assert(argc==3);View v;Runtime *r=runtime_open(argv[1],argv[2],&v);
 check(r&&strstr(v.title,"SugarCube 2.36.1")&&strstr(v.body,"Ready.")&&v.count==1&&!strcmp(v.choices[0],"Continue")&&!v.error[0],&v,"boot");
 runtime_choose(r,0);
 check(strstr(v.body,"Value: 10")&&v.count==0&&!v.error[0],&v,"click and macro state");
 runtime_back(r);
 check(strstr(v.body,"Ready.")&&v.count==1&&!v.error[0],&v,"history back");
 runtime_choose(r,0);
 check(strstr(v.body,"Value: 10")&&!v.error[0],&v,"restored history state");
 runtime_close(r);
 puts("PASS: unmodified SugarCube 2.36.1 boot, DOM link, macro state, history rollback and replay");
 return 0;
}

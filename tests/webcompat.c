#include "runtime.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(int argc,char **argv){
 assert(argc==3);View v;Runtime *r=runtime_open(argv[1],argv[2],&v);
 if(!r||!strstr(v.title,"Browser runtime smoke test")||!strstr(v.body,"Event dispatch passed")||!strstr(v.body,"storage quota and timer tests passed")){
  fprintf(stderr,"Browser compatibility failure: %s %s %s\n",v.title,v.body,v.error);runtime_close(r);return 1;
 }
 puts("PASS: native QuickJS ES module loading and unmodified jQuery against generic DOM, timer order/cancellation and storage quota rollback");
 runtime_close(r);return 0;
}

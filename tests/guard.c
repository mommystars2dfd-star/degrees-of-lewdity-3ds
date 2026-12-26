#include "runtime.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(int argc,char **argv){ 
 assert(argc==4);
 View v;
 Runtime *r=runtime_open(argv[1],argv[3],&v);
 assert(!r);assert(strstr(v.error,"interrupt")||strstr(v.error,"time"));
 r=runtime_open(argv[2],argv[3],&v);
 assert(!r);assert(strstr(v.error,"memory")||strstr(v.error,"allocation"));
 puts("PASS: native QuickJS interrupt and heap limit reject runaway scripts");
}

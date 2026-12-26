#include "runtime.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(int argc,char **argv){
 if(argc!=3)return 2;
 remove(argv[2]);View v;Runtime *r=runtime_open(argv[1],argv[2],&v);
 if(!r){fprintf(stderr,"%s\n",v.error);return 1;}
 assert(strstr(v.title,"Runtime smoke"));assert(v.count==1);assert(!v.model);assert(strstr(v.body,"Visits: 0"));
 assert(runtime_choose(r,0));assert(strstr(v.title,"Second resource"));assert(v.model);assert(strstr(v.body,"Visits: 1"));runtime_close(r);
 r=runtime_open(argv[1],argv[2],&v);assert(r);assert(strstr(v.title,"Second resource"));assert(v.model);assert(strstr(v.body,"Visits: 1"));
 assert(runtime_back(r));assert(strstr(v.title,"Runtime smoke"));assert(!v.model);runtime_close(r);puts("PASS: QuickJS start, interactive choice, saved state across restart, back");
 return 0;
}

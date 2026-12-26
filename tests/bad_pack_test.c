#include "pack.h"
#include <assert.h>
#include <stdio.h>
int main(int argc,char **argv){assert(argc==3);Pack p;size_t n;assert(!pack_open(&p,argv[1]));assert(pack_open(&p,argv[2]));assert(!pack_read(&p,"empty.txt",100,&n));pack_close(&p);puts("PASS: malformed header and invalid payload bounds rejected");}

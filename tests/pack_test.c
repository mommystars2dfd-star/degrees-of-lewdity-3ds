#include "pack.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
int main(int argc,char **argv){
 assert(argc==2);Pack p;size_t n;unsigned char *buf;
 assert(pack_open(&p,argv[1]));assert(p.count==17002);
 buf=pack_read(&p,"passages/p00000.txt",32,&n);assert(buf&&n==7&&!memcmp(buf,"entry 0",7));free(buf);
 buf=pack_read(&p,"passages/p16999.txt",32,&n);assert(buf&&n==11&&!memcmp(buf,"entry 16999",11));free(buf);
 buf=pack_read(&p,"passages/p08420.txt",32,&n);assert(buf&&n==10&&!memcmp(buf,"entry 8420",10));free(buf);
 assert(!pack_read(&p,"missing.txt",100,&n));
 assert(!pack_read(&p,"large.bin",524288,&n));
 uint32_t sz;assert(pack_resource_size(&p,"large.bin",&sz)&&sz==1048576);
 unsigned char region[16];assert(pack_read_range(&p,"large.bin",sz-16,region,16));
 for(size_t i=0;i<sizeof region;i++)assert(region[i]=='x');
 assert(!pack_read_range(&p,"large.bin",sz-8,region,16));
 assert(!pack_read_range(&p,"large.bin",UINT32_MAX,region,1));
 buf=pack_read(&p,"empty.txt",0,&n);assert(buf&&n==0);free(buf);
 pack_close(&p);printf("PASS: 17,002-resource index, random lookups, missing and oversized files, empty file\n");
 return 0;
}

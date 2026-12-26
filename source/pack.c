#include "pack.h"
#include <stdlib.h>
#include <string.h>
#define HEADER 12u
#define RECORD 264u
static uint32_t u32(const unsigned char *b) {
    return (uint32_t)b[0]|((uint32_t)b[1]<<8)|((uint32_t)b[2]<<16)|((uint32_t)b[3]<<24);
}
void pack_close(Pack *p){if(p->file)fclose(p->file);memset(p,0,sizeof *p);}
int pack_open(Pack *p,const char *path){
    unsigned char h[HEADER];long size;
    memset(p,0,sizeof *p);
    p->file=fopen(path,"rb");if(!p->file)return 0;
    if(fseek(p->file,0,SEEK_END)||(size=ftell(p->file))<HEADER||size>0x7fffffffL||
       fseek(p->file,0,SEEK_SET)||fread(h,1,HEADER,p->file)!=HEADER||memcmp(h,"T3PACK01",8))goto fail;
    p->size=(uint32_t)size;p->count=u32(h+8);
    if(p->count>(p->size-HEADER)/RECORD)goto fail;
    p->payload_start=HEADER+RECORD*p->count;return 1;
fail:pack_close(p);return 0;
}
static int find(Pack *p,const char *key,uint32_t *offset,uint32_t *size){
    unsigned char rec[RECORD];uint32_t lo=0,hi=p->count;
    if(!p->file||!key||strlen(key)>255)return 0;
    while(lo<hi){
        uint32_t i=lo+(hi-lo)/2;
        if(fseek(p->file,(long)(HEADER+RECORD*i),SEEK_SET)||fread(rec,1,RECORD,p->file)!=RECORD||!memchr(rec,0,256))return 0;
        int c=strcmp(key,(char*)rec);
        if(c<0){hi=i;continue;}if(c>0){lo=i+1;continue;}
        uint32_t off=u32(rec+256),n=u32(rec+260);
        if(off<p->payload_start||off>p->size||n>p->size-off)return 0;
        *offset=off;*size=n;return 1;
    }
    return 0;
}
int pack_resource_size(Pack *p,const char *key,uint32_t *size){
    uint32_t offset;return find(p,key,&offset,size);
}
static int read_at(Pack *p,uint32_t off,void *buffer,size_t count){
    if(fseek(p->file,(long)off,SEEK_SET)||fread(buffer,1,count,p->file)!=count)return 0;
    p->bytes_read+=count;return 1;
}
int pack_read_range(Pack *p,const char *key,uint32_t start,void *buffer,size_t count){
    uint32_t off,n;
    if(!find(p,key,&off,&n)||start>n||count>n-start||(!buffer&&count))return 0;
    if(!count)return 1;
    return read_at(p,off+start,buffer,count);
}
unsigned char *pack_read(Pack *p,const char *key,size_t limit,size_t *length){
    uint32_t off,n;*length=0;
    if(!find(p,key,&off,&n)||n>limit)return NULL;
    unsigned char *data=malloc((size_t)n+1);
    if(!data)return NULL;
    if(!read_at(p,off,data,n)){free(data);return NULL;}
    data[n]=0;*length=n;return data;
}

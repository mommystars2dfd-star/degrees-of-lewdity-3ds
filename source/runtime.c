#include "runtime.h"
#include "pack.h"
#include "model.h"
#include "quickjs.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdint.h>
#define TEXT_LIMIT (2u*1024*1024)
#define SCRIPT_LIMIT (8u*1024*1024)
#define SAVE_LIMIT (256u*1024)
#ifndef JS_LIMIT
#define JS_LIMIT (20u*1024*1024)
#endif
#define JS_NATIVE_MAX (40u*1024*1024)
#ifdef __3DS__
extern uint32_t __ctru_heap_size;
#endif
struct Runtime { JSRuntime *rt; JSContext *ctx; Pack pack; View *view; uint32_t *model; const char *save_path; clock_t started; unsigned revision; size_t heap_current,heap_peak; };
/* Track allocations without relying on malloc_usable_size (unavailable on 3DS). */
typedef union { max_align_t alignment; size_t size; } AllocHeader;
static size_t mem_size(const void *p){return p?((const AllocHeader*)p-1)->size:0;}
static void mem_track(JSMallocState *s){Runtime *r=s->opaque;if(r){r->heap_current=s->malloc_size;if(r->heap_current>r->heap_peak)r->heap_peak=r->heap_current;}}
static void *mem_alloc(JSMallocState *s,size_t n){
    if(!n||n>SIZE_MAX-sizeof(AllocHeader))return NULL;
    size_t total=n+sizeof(AllocHeader);
    if(s->malloc_size>s->malloc_limit||total>s->malloc_limit-s->malloc_size)return NULL;
    AllocHeader *p=malloc(total);if(!p)return NULL;
    p->size=n;s->malloc_count++;s->malloc_size+=total;mem_track(s);return p+1;
}
static void mem_free(JSMallocState *s,void *ptr){
    if(!ptr)return;
    AllocHeader *p=(AllocHeader*)ptr-1;
    s->malloc_size-=p->size+sizeof(AllocHeader);s->malloc_count--;mem_track(s);free(p);
}
static void *mem_realloc(JSMallocState *s,void *ptr,size_t n){
    if(!ptr)return mem_alloc(s,n);
    if(!n){mem_free(s,ptr);return NULL;}
    if(n>SIZE_MAX-sizeof(AllocHeader))return NULL;
    AllocHeader *p=(AllocHeader*)ptr-1;
    size_t old=p->size+sizeof(AllocHeader),total=n+sizeof(AllocHeader);
    size_t base=s->malloc_size-old;
    if(base>s->malloc_limit||total>s->malloc_limit-base)return NULL;
    p=realloc(p,total);if(!p)return NULL;
    p->size=n;s->malloc_size=base+total;mem_track(s);return p+1;
}
static const JSMallocFunctions allocator={mem_alloc,mem_free,mem_realloc,mem_size};
static int timeout(JSRuntime *rt,void *opaque){
 (void)rt;Runtime *r=opaque;return (clock()-r->started)>2*CLOCKS_PER_SEC;
}
static void set_error(Runtime *r,const char *s){snprintf(r->view->error,sizeof(r->view->error),"%s",s);r->revision++;}
static int result(Runtime *r,JSValue value){
 int ok=!JS_IsException(value);
 if(!ok){JSValue e=JS_GetException(r->ctx);const char *s=JS_ToCString(r->ctx,e);set_error(r,s?s:"JavaScript error");if(s)JS_FreeCString(r->ctx,s);JS_FreeValue(r->ctx,e);}
 JS_FreeValue(r->ctx,value);
 if(ok){
    JSContext *pending=NULL;int n;
    while((n=JS_ExecutePendingJob(r->rt,&pending))>0){
        if(timeout(r->rt,r)){set_error(r,"JavaScript time budget exhausted");return 0;}
    }
    if(n<0){if(pending){JSValue e=JS_GetException(pending);const char *s=JS_ToCString(pending,e);set_error(r,s?s:"Pending job failed");if(s)JS_FreeCString(pending,s);JS_FreeValue(pending,e);}else set_error(r,"Pending job failed");return 0;}
 }
 return ok;
}
static JSValue read_text_limit(JSContext *ctx,int argc,JSValueConst *argv,size_t limit){
 Runtime *r=JS_GetContextOpaque(ctx);if(argc!=1)return JS_ThrowTypeError(ctx,"read requires one resource key");
 const char *name=JS_ToCString(ctx,argv[0]);if(!name)return JS_EXCEPTION;
 size_t n;unsigned char *buf=pack_read(&r->pack,name,limit,&n);JS_FreeCString(ctx,name);
 if(!buf)return JS_ThrowReferenceError(ctx,"Resource unavailable or too large");
 JSValue v=JS_NewStringLen(ctx,(char*)buf,n);free(buf);return v;
}
static JSValue read_text(JSContext *ctx,JSValueConst self,int argc,JSValueConst *argv){
 (void)self;return read_text_limit(ctx,argc,argv,TEXT_LIMIT);
}
static JSValue read_script(JSContext *ctx,JSValueConst self,int argc,JSValueConst *argv){
 (void)self;return read_text_limit(ctx,argc,argv,SCRIPT_LIMIT);
}
static JSValue resource_size(JSContext *ctx,JSValueConst self,int argc,JSValueConst *argv){
 (void)self;Runtime *r=JS_GetContextOpaque(ctx);if(argc!=1)return JS_ThrowTypeError(ctx,"resourceSize(key)");
 const char *key=JS_ToCString(ctx,argv[0]);if(!key)return JS_EXCEPTION;
 uint32_t n;int ok=pack_resource_size(&r->pack,key,&n);JS_FreeCString(ctx,key);
 return ok?JS_NewInt64(ctx,n):JS_NULL;
}
static JSValue read_resource(JSContext *ctx,JSValueConst self,int argc,JSValueConst *argv){
 (void)self;Runtime *r=JS_GetContextOpaque(ctx);if(argc!=3)return JS_ThrowTypeError(ctx,"readResource(key, offset, length)");
 int64_t start,n;
 if(JS_ToInt64(ctx,&start,argv[1])||JS_ToInt64(ctx,&n,argv[2]))return JS_EXCEPTION;
 if(start<0||start>UINT32_MAX||n<0||n>256*1024)return JS_ThrowRangeError(ctx,"Resource range exceeds limit");
 const char *key=JS_ToCString(ctx,argv[0]);if(!key)return JS_EXCEPTION;
 unsigned char *buf=malloc(n?(size_t)n:1);if(!buf){JS_FreeCString(ctx,key);return JS_ThrowOutOfMemory(ctx);}
 int ok=pack_read_range(&r->pack,key,(uint32_t)start,buf,(size_t)n);JS_FreeCString(ctx,key);
 if(!ok){free(buf);return JS_ThrowReferenceError(ctx,"Invalid resource range");}
 JSValue value=JS_NewArrayBufferCopy(ctx,buf,(size_t)n);free(buf);return value;
}
static int strcopy(JSContext *ctx,JSValueConst value,char *out,size_t cap){
 const char *s=JS_ToCString(ctx,value);if(!s)return 0;
 snprintf(out,cap,"%s",s);JS_FreeCString(ctx,s);return 1;
}
static JSValue screen(JSContext *ctx,JSValueConst self,int argc,JSValueConst *argv){
 (void)self;Runtime *r=JS_GetContextOpaque(ctx);
 if((argc!=3&&argc!=4)||JS_IsArray(ctx,argv[2])!=1||(argc==4&&JS_IsArray(ctx,argv[3])!=1))return JS_ThrowTypeError(ctx,"screen(title, body, choices, optionalInputs)");
 View next={0}; next.model=r->model;if(!strcopy(ctx,argv[0],next.title,sizeof next.title)||!strcopy(ctx,argv[1],next.body,sizeof next.body))return JS_EXCEPTION;
 JSValue len=JS_GetPropertyStr(ctx,argv[2],"length");uint32_t n=0;
 int rc=JS_ToUint32(ctx,&n,len);JS_FreeValue(ctx,len);if(rc<0)return JS_EXCEPTION;
 if(n>VIEW_CHOICES)return JS_ThrowRangeError(ctx,"Too many choices");
 for(uint32_t i=0;i<n;i++){JSValue v=JS_GetPropertyUint32(ctx,argv[2],i);int ok=strcopy(ctx,v,next.choices[i],sizeof next.choices[i]);JS_FreeValue(ctx,v);if(!ok)return JS_EXCEPTION;}
 if(argc==4){
  for(uint32_t i=0;i<n;i++){JSValue v=JS_GetPropertyUint32(ctx,argv[3],i);
    if(JS_IsException(v))return JS_EXCEPTION;
    if(JS_IsString(v)){next.input[i]=1;if(!strcopy(ctx,v,next.values[i],sizeof next.values[i])){JS_FreeValue(ctx,v);return JS_EXCEPTION;}}
    JS_FreeValue(ctx,v);
  }
 }
 next.count=(int)n;*r->view=next;r->revision++;return JS_UNDEFINED;
}
static JSValue clear_model(JSContext *ctx,JSValueConst self,int argc,JSValueConst *argv){
 (void)self;(void)argc;(void)argv;Runtime *r=JS_GetContextOpaque(ctx);
 free(r->model);r->model=NULL;r->view->model=NULL;r->revision++;return JS_UNDEFINED;
}
static JSValue set_model(JSContext *ctx,JSValueConst self,int argc,JSValueConst *argv){
 (void)self;Runtime *r=JS_GetContextOpaque(ctx);
 if(argc!=1||JS_IsArray(ctx,argv[0])!=1)return JS_ThrowTypeError(ctx,"setModel expects a layer-key array");
 JSValue len=JS_GetPropertyStr(ctx,argv[0],"length");uint32_t n=0;
 int rc=JS_ToUint32(ctx,&n,len);JS_FreeValue(ctx,len);if(rc<0)return JS_EXCEPTION;
 if(!n||n>16)return JS_ThrowRangeError(ctx,"Expected 1 to 16 layers");
 uint32_t *next=malloc(MODEL_PIXELS*sizeof(uint32_t));if(!next)return JS_ThrowOutOfMemory(ctx);
 model_fill(next,0x182132);
 for(uint32_t i=0;i<n;i++){
  JSValue value=JS_GetPropertyUint32(ctx,argv[0],i);
  const char *key=JS_ToCString(ctx,value);JS_FreeValue(ctx,value);
  if(!key){free(next);return JS_EXCEPTION;}
  size_t keylen=strlen(key);int rle=keylen>4&&!strcmp(key+keylen-4,".rle"),png=keylen>4&&!strcmp(key+keylen-4,".png");
  size_t size;unsigned char *rgba=pack_read(&r->pack,key,png?MODEL_PNG_LIMIT:(rle?MODEL_RLE_LIMIT:MODEL_LAYER_BYTES),&size);JS_FreeCString(ctx,key);
  if(!rgba||!(png?model_overlay_png(next,rgba,size):(rle?model_overlay_rle(next,rgba,size):model_overlay(next,rgba,size)))){free(rgba);free(next);return JS_ThrowTypeError(ctx,"Missing/invalid model layer");}
  free(rgba);
  if(timeout(r->rt,r)){free(next);return JS_ThrowInternalError(ctx,"Model composition time budget exhausted");}
 }
 free(r->model);r->model=next;r->view->model=next;r->revision++;return JS_UNDEFINED;
}
static JSValue write_save(JSContext *ctx,const char *path,JSValueConst value){
 size_t n;const char *s=JS_ToCStringLen(ctx,&n,value);if(!s)return JS_EXCEPTION;
 if(n>SAVE_LIMIT){JS_FreeCString(ctx,s);return JS_ThrowRangeError(ctx,"Save too large");}
 char tmp[512],bak[512];if(snprintf(tmp,sizeof tmp,"%s.tmp",path)>=(int)sizeof tmp||snprintf(bak,sizeof bak,"%s.bak",path)>=(int)sizeof bak){JS_FreeCString(ctx,s);return JS_ThrowInternalError(ctx,"Save path too long");}
 FILE *f=fopen(tmp,"wb");int ok=0;
 if(f){ok=fwrite(s,1,n,f)==n;if(fclose(f))ok=0;}
 JS_FreeCString(ctx,s);
 if(!ok){remove(tmp);return JS_ThrowInternalError(ctx,"Save write failed");}
 FILE *old=fopen(path,"rb");
 if(old){fclose(old);remove(bak);if(rename(path,bak)){remove(tmp);return JS_ThrowInternalError(ctx,"Save backup failed");}}
 if(rename(tmp,path)){rename(bak,path);remove(tmp);return JS_ThrowInternalError(ctx,"Save rename failed");}
 return JS_UNDEFINED;
}
static JSValue read_save(JSContext *ctx,const char *path){
 FILE *f=fopen(path,"rb");if(!f){char bak[512];if(snprintf(bak,sizeof bak,"%s.bak",path)<(int)sizeof bak)f=fopen(bak,"rb");}if(!f)return JS_NULL;
 char *s=malloc(SAVE_LIMIT+1);if(!s){fclose(f);return JS_ThrowOutOfMemory(ctx);}
 size_t n=fread(s,1,SAVE_LIMIT+1,f);int ok=!ferror(f)&&n<=SAVE_LIMIT;fclose(f);
 if(!ok){free(s);return JS_ThrowInternalError(ctx,"Invalid save");}
 JSValue v=JS_NewStringLen(ctx,s,n);free(s);return v;
}

static JSValue save(JSContext *ctx,JSValueConst self,int argc,JSValueConst *argv){
 (void)self;Runtime *r=JS_GetContextOpaque(ctx);
 if(argc!=1)return JS_ThrowTypeError(ctx,"save requires text");
 return write_save(ctx,r->save_path,argv[0]);
}
static JSValue load(JSContext *ctx,JSValueConst self,int argc,JSValueConst *argv){
 (void)self;(void)argc;(void)argv;Runtime *r=JS_GetContextOpaque(ctx);
 return read_save(ctx,r->save_path);
}
static int storage_path(JSContext *ctx,JSValueConst key,char *path,size_t cap){
 Runtime *r=JS_GetContextOpaque(ctx);size_t n;const char *name=JS_ToCStringLen(ctx,&n,key);
 if(!name)return 0;
 if(n==0||n>1024){JS_FreeCString(ctx,name);JS_ThrowRangeError(ctx,"Invalid storage namespace");return 0;}
 uint64_t hash=UINT64_C(14695981039346656037);
 for(size_t i=0;i<n;i++){hash^=(unsigned char)name[i];hash*=UINT64_C(1099511628211);}
 JS_FreeCString(ctx,name);
 if(snprintf(path,cap,"%s.browser-%016llx",r->save_path,(unsigned long long)hash)>=(int)cap){JS_ThrowRangeError(ctx,"Storage path too long");return 0;}
 return 1;
}
static JSValue storage_read(JSContext *ctx,JSValueConst self,int argc,JSValueConst *argv){
 (void)self;char path[480];
 if(argc!=1)return JS_ThrowTypeError(ctx,"browserStorageRead(namespace)");
 if(!storage_path(ctx,argv[0],path,sizeof path))return JS_EXCEPTION;
 return read_save(ctx,path);
}
static JSValue storage_write(JSContext *ctx,JSValueConst self,int argc,JSValueConst *argv){
 (void)self;char path[480];
 if(argc!=2)return JS_ThrowTypeError(ctx,"browserStorageWrite(namespace, text)");
 if(!storage_path(ctx,argv[0],path,sizeof path))return JS_EXCEPTION;
 return write_save(ctx,path,argv[1]);
}
/* Load ES modules only from the currently selected, read-only resource pack. */
static JSModuleDef *module_loader(JSContext *ctx,const char *name,void *opaque){
 Runtime *r=opaque;
 // No filesystem, network, or absolute-path fallback.
 if(strncmp(name,"modules/",8)||strstr(name,"..")||strchr(name,'\\')){
    JS_ThrowReferenceError(ctx,"Module outside pack namespace");return NULL;
 }
 size_t n;unsigned char *source=pack_read(&r->pack,name,TEXT_LIMIT,&n);
 if(!source){JS_ThrowReferenceError(ctx,"Module missing or exceeds limit");return NULL;}
 JSValue v=JS_Eval(ctx,(char*)source,n,name,JS_EVAL_TYPE_MODULE|JS_EVAL_FLAG_COMPILE_ONLY);
 free(source);
 if(JS_IsException(v))return NULL;
 JSModuleDef *m=JS_VALUE_GET_PTR(v);JS_FreeValue(ctx,v);return m;
}
Runtime *runtime_open(const char *pack_path,const char *save_path,View *view){
 memset(view,0,sizeof *view);Runtime *r=calloc(1,sizeof *r);if(!r){snprintf(view->error,sizeof view->error,"Out of memory");return NULL;}
 r->view=view;r->save_path=save_path;
 if(!pack_open(&r->pack,pack_path)){set_error(r,"Could not open story.pack");goto fail;}
 r->rt=JS_NewRuntime2(&allocator,r);if(!r->rt){set_error(r,"Could not create JavaScript runtime");goto fail;}
 size_t js_limit=JS_LIMIT;
#ifdef __3DS__
 // Reserve at least 10 MiB for native decoder, framebuffers, temporary reads,
 // filesystem and library allocations outside the QuickJS allocator.
 const size_t reserve=10u*1024*1024;
 if(__ctru_heap_size<=reserve){set_error(r,"Insufficient native heap");goto fail;}
 js_limit=__ctru_heap_size-reserve;
 if(js_limit>JS_NATIVE_MAX)js_limit=JS_NATIVE_MAX;
#endif
 JS_SetMemoryLimit(r->rt,js_limit);JS_SetMaxStackSize(r->rt,256*1024);JS_SetInterruptHandler(r->rt,timeout,r);JS_SetModuleLoaderFunc(r->rt,NULL,module_loader,r);
 r->ctx=JS_NewContext(r->rt);if(!r->ctx){set_error(r,"Could not create JavaScript context");goto fail;}
 JS_SetContextOpaque(r->ctx,r);
 JSValue g=JS_GetGlobalObject(r->ctx);
 JS_SetPropertyStr(r->ctx,g,"readText",JS_NewCFunction(r->ctx,read_text,"readText",1));
 JS_SetPropertyStr(r->ctx,g,"readScript",JS_NewCFunction(r->ctx,read_script,"readScript",1));
 JS_SetPropertyStr(r->ctx,g,"resourceSize",JS_NewCFunction(r->ctx,resource_size,"resourceSize",1));
 JS_SetPropertyStr(r->ctx,g,"readResource",JS_NewCFunction(r->ctx,read_resource,"readResource",3));
 JS_SetPropertyStr(r->ctx,g,"screen",JS_NewCFunction(r->ctx,screen,"screen",3));
 JS_SetPropertyStr(r->ctx,g,"saveText",JS_NewCFunction(r->ctx,save,"saveText",1));
 JS_SetPropertyStr(r->ctx,g,"loadText",JS_NewCFunction(r->ctx,load,"loadText",0));
 JS_SetPropertyStr(r->ctx,g,"setModel",JS_NewCFunction(r->ctx,set_model,"setModel",1));
 JS_SetPropertyStr(r->ctx,g,"clearModel",JS_NewCFunction(r->ctx,clear_model,"clearModel",0));
 JS_SetPropertyStr(r->ctx,g,"browserStorageRead",JS_NewCFunction(r->ctx,storage_read,"browserStorageRead",1));
 JS_SetPropertyStr(r->ctx,g,"browserStorageWrite",JS_NewCFunction(r->ctx,storage_write,"browserStorageWrite",2));
 JS_FreeValue(r->ctx,g);
 size_t n;unsigned char *script=pack_read(&r->pack,"app.js",TEXT_LIMIT,&n);
 if(!script){set_error(r,"Missing app.js");goto fail;}
 r->started=clock();JSValue v=JS_Eval(r->ctx,(char*)script,n,"app.js",JS_EVAL_TYPE_GLOBAL);free(script);
 if(!result(r,v))goto fail;
 return r;
fail:runtime_close(r);return NULL;
}
static int call(Runtime *r,const char *name,int argc,JSValue *args){
 if(!r)return 0;
 r->view->error[0]=0;r->started=clock();
 JSValue g=JS_GetGlobalObject(r->ctx),fn=JS_GetPropertyStr(r->ctx,g,name);
 JSValue v=JS_Call(r->ctx,fn,g,argc,args);JS_FreeValue(r->ctx,fn);JS_FreeValue(r->ctx,g);return result(r,v);
}
int runtime_choose(Runtime *r,int choice){if(!r||choice<0||choice>=r->view->count)return 0;JSValue v=JS_NewInt32(r->ctx,choice);int ok=call(r,"onChoose",1,&v);JS_FreeValue(r->ctx,v);return ok;}
int runtime_text(Runtime *r,int choice,const char *text){
 if(!r||!text||choice<0||choice>=r->view->count||!r->view->input[choice]||strlen(text)>=sizeof r->view->values[0])return 0;
 JSValue args[2]={JS_NewInt32(r->ctx,choice),JS_NewString(r->ctx,text)};
 int ok=call(r,"onText",2,args);JS_FreeValue(r->ctx,args[0]);JS_FreeValue(r->ctx,args[1]);return ok;
}
int runtime_back(Runtime *r){return call(r,"onBack",0,NULL);}
int runtime_tick(Runtime *r){
 if(!r)return 0;
 unsigned before=r->revision;r->started=clock();
 JSValue g=JS_GetGlobalObject(r->ctx),fn=JS_GetPropertyStr(r->ctx,g,"onTick");
 if(JS_IsFunction(r->ctx,fn))result(r,JS_Call(r->ctx,fn,g,0,NULL));
 JS_FreeValue(r->ctx,fn);JS_FreeValue(r->ctx,g);return before!=r->revision;
}
int runtime_stats(Runtime *r,RuntimeStats *stats){if(!r||!stats)return 0;*stats=(RuntimeStats){r->heap_current,r->heap_peak,r->pack.bytes_read};return 1;}
void runtime_close(Runtime *r){if(!r)return;if(r->ctx)JS_FreeContext(r->ctx);if(r->rt)JS_FreeRuntime(r->rt);pack_close(&r->pack);free(r->model);r->view->model=NULL;free(r);}

#include <3ds.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "runtime.h"
#include "model.h"
u32 __stacksize__ = 512 * 1024;
// CPU-rendered text/graphics require little linear memory; reserve 8 MiB and
// let libctru assign the remaining application memory to the normal heap.
u32 __ctru_linear_heap_size = 8 * 1024 * 1024;
static View view;
static void safe_print(const char *s){
 for(;*s;s++){unsigned char c=(unsigned char)*s;if(c=='\n'||(c>=32&&c<127))putchar(c);else if(c>=128)putchar('?');}
}
static void body(int scroll,int lines,int cols){
 const char *p=view.body;int line=0,col=0;
 for(;*p&&line<scroll+lines;p++){
    char c=*p;if(line>=scroll){if(c=='\n')putchar('\n');else if((unsigned char)c>=32&&(unsigned char)c<127)putchar(c);else if((unsigned char)c>=128)putchar('?');}
    if(c=='\n'){line++;col=0;}else if(++col==cols){if(line>=scroll)putchar('\n');line++;col=0;}
 }
}
static int render(PrintConsole *top,PrintConsole *bottom,int selected,int scroll){
 consoleSelect(top);consoleClear();
 if(view.model){
   // libctru console uses a rotated RGB565 framebuffer.
   uint16_t *fb=(uint16_t*)gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL);
   for(unsigned y=0;y<MODEL_H;y++)for(unsigned x=0;x<MODEL_W;x++)
     fb[x*MODEL_H+(MODEL_H-1-y)]=model_rgb565(view.model[y*MODEL_W+x]);
 }else{
   safe_print(view.title);printf("\n\n");body(scroll,23,49);
 }
 consoleSelect(bottom);consoleClear();
 printf("A choose B back L/R scroll\nSTART quit\n");
 int firstrow=2;
 if(view.model){
   printf("%.38s\n",view.title);body(scroll,8,39);printf("\x1b[13;1H");firstrow=12;
 }
 int first=selected/7*7;
 for(int i=first;i<view.count&&i<first+7;i++){printf("%c ",i==selected?'>':' ');char tmp[37];snprintf(tmp,sizeof tmp,"%.36s",view.choices[i]);safe_print(tmp);printf("\n\n");}
 if(view.error[0]){printf("\x1b[29;1HError: %.30s",view.error);}
 gfxFlushBuffers();
 return firstrow;
}
static void activate(Runtime *r,int selected){
 if(selected<0||selected>=view.count)return;
 if(!view.input[selected]){runtime_choose(r,selected);return;}
 SwkbdState keyboard;char text[128]={0};
 swkbdInit(&keyboard,SWKBD_TYPE_NORMAL,2,127);
 swkbdSetInitialText(&keyboard,view.values[selected]);
 swkbdSetHintText(&keyboard,"Enter text");
 if(swkbdInputText(&keyboard,text,sizeof text)==SWKBD_BUTTON_CONFIRM)runtime_text(r,selected,text);
}
int main(void){
 gfxInitDefault();gfxSetDoubleBuffering(GFX_TOP,false);gfxSetDoubleBuffering(GFX_BOTTOM,false);PrintConsole top,bottom;consoleInit(GFX_TOP,&top);consoleInit(GFX_BOTTOM,&bottom);
 consoleSelect(&top);consoleClear();printf("Twine3DS startup\nGraphics initialized\n");
 gfxFlushBuffers();gspWaitForVBlank();
 // External pack takes priority; CIA includes the original smoke-test pack in RomFS.
 mkdir("sdmc:/3ds",0777);mkdir("sdmc:/3ds/twine3ds",0777);
 const char *pack_path="sdmc:/3ds/twine3ds/story.pack";
 FILE *external=fopen(pack_path,"rb");int mounted=0;
 if(external)fclose(external);
 else if(R_SUCCEEDED(romfsInit())){mounted=1;pack_path="romfs:/story.pack";}
 consoleSelect(&top);printf("Opening runtime pack...\n");gfxFlushBuffers();gspWaitForVBlank();
 Runtime *r=runtime_open(pack_path,"sdmc:/3ds/twine3ds/save.json",&view);
 int selected=0,scroll=0,row=render(&top,&bottom,selected,scroll);
 while(aptMainLoop()){
   hidScanInput();u32 k=hidKeysDown();if(k&KEY_START)break;
   if(r&&k){if((k&KEY_DUP)&&selected>0)selected--;if((k&KEY_DDOWN)&&selected+1<view.count)selected++;
     if(k&KEY_L){scroll-=3;if(scroll<0)scroll=0;}if(k&KEY_R){scroll+=3;if(scroll>200)scroll=200;}
     if(k&KEY_A){activate(r,selected);selected=scroll=0;}
     if(k&KEY_B){runtime_back(r);selected=scroll=0;}
     if(k&KEY_TOUCH){touchPosition t;hidTouchRead(&t);int tr=t.py/8;if(tr>=row&&tr<row+14){int i=(selected/7)*7+(tr-row)/2;if(i<view.count){activate(r,i);selected=scroll=0;}}}
     row=render(&top,&bottom,selected,scroll);
   }
   if(runtime_tick(r)){if(selected>=view.count)selected=0;row=render(&top,&bottom,selected,scroll);}
   gspWaitForVBlank();
 }
 runtime_close(r);if(mounted)romfsExit();gfxExit();return 0;
}

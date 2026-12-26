#include <3ds.h>
#include <stdio.h>
#include <string.h>
#include "runtime.h"
// Console-based hardware smoke test, not the future graphical interface.
u32 __stacksize__ = 512 * 1024;
static View view;
static void safe_print(const char *s){
 // Avoid letting story content inject terminal control sequences.
 for(;*s;s++){unsigned char c=(unsigned char)*s;if(c=='\n'||(c>=32&&c<127))putchar(c);else if(c>=128)putchar('?');}
}
static void render(PrintConsole *top,PrintConsole *bottom,int selected,int scroll){
 consoleSelect(top);consoleClear();safe_print(view.title);printf("\n\n");
 const char *p=view.body;int line=0,col=0;for(;*p&&line<scroll+23;p++){
    char c=*p;if(line>=scroll){if(c=='\n')putchar('\n');else if((unsigned char)c>=32&&(unsigned char)c<127)putchar(c);else if((unsigned char)c>=128)putchar('?');}
    if(c=='\n'){line++;col=0;}else if(++col==49){if(line>=scroll)putchar('\n');line++;col=0;}
 }
 consoleSelect(bottom);consoleClear();printf("A choose  B back  L/R scroll\nSTART quit\n");
 int first=selected/8*8;for(int i=first;i<view.count&&i<first+8;i++){printf("%c ",i==selected?'>':' ');char tmp[37];snprintf(tmp,sizeof tmp,"%.36s",view.choices[i]);safe_print(tmp);printf("\n\n");}
 if(view.error[0]){printf("\nError: ");safe_print(view.error);}
}
int main(void){
 gfxInitDefault();PrintConsole top,bottom;consoleInit(GFX_TOP,&top);consoleInit(GFX_BOTTOM,&bottom);
 Runtime *r=runtime_open("sdmc:/3ds/twine3ds/story.pack","sdmc:/3ds/twine3ds/save.json",&view);
 int selected=0,scroll=0;render(&top,&bottom,selected,scroll);
 while(aptMainLoop()){
   hidScanInput();u32 k=hidKeysDown();if(k&KEY_START)break;
   if(r&&k){if((k&KEY_DUP)&&selected>0)selected--;if((k&KEY_DDOWN)&&selected+1<view.count)selected++;
     if(k&KEY_L){scroll-=3;if(scroll<0)scroll=0;}if(k&KEY_R){scroll+=3;if(scroll>200)scroll=200;}
     if(k&KEY_A){runtime_choose(r,selected);selected=scroll=0;}
     if(k&KEY_B){runtime_back(r);selected=scroll=0;}
     if(k&KEY_TOUCH){touchPosition t;hidTouchRead(&t);int row=t.py/8;if(row>=2&&row<18){int i=(selected/8)*8+(row-2)/2;if(i<view.count){runtime_choose(r,i);selected=scroll=0;}}}
     render(&top,&bottom,selected,scroll);
   }
   gspWaitForVBlank();
 }
 runtime_close(r);gfxExit();return 0;
}

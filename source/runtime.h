#ifndef RUNTIME_H
#define RUNTIME_H
#include <stddef.h>
#include <stdint.h>
#define VIEW_CHOICES 32
typedef struct {
 char title[128], body[8192], choices[VIEW_CHOICES][160], error[512];
 int count;
 const uint32_t *model; /* NULL outside model display; runtime owns pixels. */
} View;
typedef struct Runtime Runtime;
Runtime *runtime_open(const char *pack_path,const char *save_path,View *view);
int runtime_choose(Runtime *r,int choice);
int runtime_back(Runtime *r);
/* Drive asynchronous callbacks; return nonzero if the view changed. */
int runtime_tick(Runtime *r);
void runtime_close(Runtime *r);
#endif

#ifndef RUNTIME_H
#define RUNTIME_H
#include <stddef.h>
#include <stdint.h>
#define VIEW_CHOICES 32
typedef struct {
 char title[128], body[8192], choices[VIEW_CHOICES][160], error[512];
 int count;
 unsigned char input[VIEW_CHOICES];
 char values[VIEW_CHOICES][128];
 const uint32_t *model; /* NULL outside model display; runtime owns pixels. */
} View;
typedef struct Runtime Runtime;
Runtime *runtime_open(const char *pack_path,const char *save_path,View *view);
int runtime_choose(Runtime *r,int choice);
int runtime_back(Runtime *r);
int runtime_text(Runtime *r,int choice,const char *text);
/* Drive asynchronous callbacks; return nonzero if the view changed. */
int runtime_tick(Runtime *r);
typedef struct { size_t heap_current,heap_peak; uint64_t resource_bytes; } RuntimeStats;
int runtime_stats(Runtime *r,RuntimeStats *stats);
void runtime_close(Runtime *r);
#endif

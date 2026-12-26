#ifndef PACK_H
#define PACK_H
#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
typedef struct { FILE *file; uint32_t count, size, payload_start; } Pack;
int pack_open(Pack *p,const char *path);
void pack_close(Pack *p);
/* Caller owns returned buffer; extra NUL is appended. NULL = missing, corrupt, or over limit. */
unsigned char *pack_read(Pack *p,const char *key,size_t limit,size_t *length);
#endif

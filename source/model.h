#ifndef TWINE3DS_MODEL_H_INCLUDED
#define TWINE3DS_MODEL_H_INCLUDED
#include <stdint.h>
#include <stddef.h>
#define MODEL_W 400
#define MODEL_H 240
#define MODEL_PIXELS ((size_t)MODEL_W*MODEL_H)
#define MODEL_LAYER_BYTES (MODEL_PIXELS*4)
#define MODEL_RLE_LIMIT (4+MODEL_PIXELS*6)
#define MODEL_PNG_LIMIT (2u*1024*1024)
/* Opaque 0xRRGGBB target; each overlay is row-major straight RGBA. */
void model_fill(uint32_t *dst,uint32_t background);
int model_overlay(uint32_t *dst,const unsigned char *rgba,size_t n);
int model_overlay_rle(uint32_t *dst,const unsigned char *data,size_t n);
int model_overlay_png(uint32_t *dst,const unsigned char *png,size_t n);
uint16_t model_rgb565(uint32_t color);
#endif

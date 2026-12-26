#include "model.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
int main(void){
 uint32_t *dst=malloc(MODEL_PIXELS*sizeof(uint32_t));unsigned char *src=calloc(1,MODEL_LAYER_BYTES);
 assert(dst&&src);
 model_fill(dst,0x0000ff);src[0]=255;src[3]=128;
 assert(model_overlay(dst,src,MODEL_LAYER_BYTES));assert(dst[0]==0x80007f);assert(dst[1]==0x0000ff);
 src[0]=0;src[1]=255;src[3]=255;assert(model_overlay(dst,src,MODEL_LAYER_BYTES));assert(dst[0]==0x00ff00);
 assert(!model_overlay(dst,src,MODEL_LAYER_BYTES-1));assert(model_rgb565(0xff0000)==0xf800);assert(model_rgb565(0x00ff00)==0x07e0);assert(model_rgb565(0x0000ff)==0x001f);
 free(dst);free(src);puts("PASS: model transparency, layer ordering, pixel format, invalid resource guard");return 0;
}

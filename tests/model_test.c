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
 unsigned char rle[]={82,76,69,49,1,0,255,0,0,128,255,255,0,0,0,0,0,119,0,0,0,0};
 // 1 + 65535 + 30464 == 96000 pixels.
 model_fill(dst,0x0000ff);assert(model_overlay_rle(dst,rle,sizeof rle));assert(dst[0]==0x80007f&&dst[1]==0x0000ff&&dst[95999]==0x0000ff);
 assert(!model_overlay_rle(dst,rle,sizeof rle-1));rle[4]=0;assert(!model_overlay_rle(dst,rle,sizeof rle));
 free(dst);free(src);puts("PASS: model transparency, layer ordering, pixel format, invalid resource guard");return 0;
}

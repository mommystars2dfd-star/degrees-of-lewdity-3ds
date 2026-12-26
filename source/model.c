#include "model.h"
#include <string.h>
void model_fill(uint32_t *dst,uint32_t color){for(size_t i=0;i<MODEL_PIXELS;i++)dst[i]=color&0xffffff;}
static void blend(uint32_t *dst,const unsigned char *p){
 unsigned a=p[3];if(!a)return;
 uint32_t old=*dst;unsigned r=(p[0]*a+((old>>16)&255)*(255-a)+127)/255;
 unsigned g=(p[1]*a+((old>>8)&255)*(255-a)+127)/255;
 unsigned b=(p[2]*a+(old&255)*(255-a)+127)/255;
 *dst=(r<<16)|(g<<8)|b;
}
int model_overlay(uint32_t *dst,const unsigned char *rgba,size_t n){
 if(n!=MODEL_LAYER_BYTES||!dst||!rgba)return 0;
 for(size_t i=0;i<MODEL_PIXELS;i++)blend(&dst[i],rgba+4*i);
 return 1;
}
/* RLE1: four-byte magic, then little-endian u16 count and straight RGBA.
   Every run must cover at least one pixel; exact frame coverage is required. */
int model_overlay_rle(uint32_t *dst,const unsigned char *data,size_t n){
 if(!dst||!data||n<10||n>MODEL_RLE_LIMIT||memcmp(data,"RLE1",4)||(n-4)%6)return 0;
 size_t pixels=0;
 for(size_t at=4;at<n;at+=6){
  unsigned count=data[at]|((unsigned)data[at+1]<<8);
  if(!count||count>MODEL_PIXELS-pixels)return 0;
  pixels+=count;
 }
 if(pixels!=MODEL_PIXELS)return 0;
 pixels=0;
 for(size_t at=4;at<n;at+=6){
  unsigned count=data[at]|((unsigned)data[at+1]<<8);
  for(unsigned i=0;i<count;i++)blend(&dst[pixels++],data+at+2);
 }
 return 1;
}
uint16_t model_rgb565(uint32_t c){return (uint16_t)(((c>>19)&31)<<11|((c>>10)&63)<<5|((c>>3)&31));}

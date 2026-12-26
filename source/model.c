#include "model.h"
#include <string.h>
#include <limits.h>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#define STBI_NO_LINEAR
#define STBI_NO_HDR
#define STBI_MAX_DIMENSIONS 2048
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#include "../third_party/stb/stb_image.h"
#pragma GCC diagnostic pop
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
int model_overlay_png(uint32_t *dst,const unsigned char *png,size_t n){
 int w=0,h=0,components=0;
 if(!dst||!png||!n||n>MODEL_PNG_LIMIT||n>INT_MAX)return 0;
 if(!stbi_info_from_memory(png,(int)n,&w,&h,&components)||w<1||h<1||w>2048||h>2048||(uint64_t)w*h>1024*1024)return 0;
 unsigned char *decoded=stbi_load_from_memory(png,(int)n,&w,&h,&components,4);
 if(!decoded)return 0;
 // Fit in the display; preserve aspect ratio and alpha without creating a second RGBA frame.
 int dw=MODEL_W,dh=(int)((int64_t)h*dw/w);
 if(dh>MODEL_H){dh=MODEL_H;dw=(int)((int64_t)w*dh/h);}
 if(dw<1)dw=1;
 if(dh<1)dh=1;
 int ox=(MODEL_W-dw)/2,oy=(MODEL_H-dh)/2;
 for(int y=0;y<dh;y++)for(int x=0;x<dw;x++){
   int sy=(int)((int64_t)y*h/dh),sx=(int)((int64_t)x*w/dw);
   blend(&dst[(size_t)(y+oy)*MODEL_W+x+ox],decoded+4*((size_t)sy*w+sx));
 }
 stbi_image_free(decoded);
 return 1;
}
uint16_t model_rgb565(uint32_t c){return (uint16_t)(((c>>19)&31)<<11|((c>>10)&63)<<5|((c>>3)&31));}

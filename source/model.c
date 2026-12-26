#include "model.h"
void model_fill(uint32_t *dst,uint32_t color){for(size_t i=0;i<MODEL_PIXELS;i++)dst[i]=color&0xffffff;}
int model_overlay(uint32_t *dst,const unsigned char *rgba,size_t n){
 if(n!=MODEL_LAYER_BYTES||!dst||!rgba)return 0;
 for(size_t i=0;i<MODEL_PIXELS;i++){
  const unsigned char *p=rgba+4*i;unsigned a=p[3];if(!a)continue;
  uint32_t old=dst[i];unsigned r=(p[0]*a+((old>>16)&255)*(255-a)+127)/255;
  unsigned g=(p[1]*a+((old>>8)&255)*(255-a)+127)/255;
  unsigned b=(p[2]*a+(old&255)*(255-a)+127)/255;
  dst[i]=(r<<16)|(g<<8)|b;
 }
 return 1;
}
uint16_t model_rgb565(uint32_t c){return (uint16_t)(((c>>19)&31)<<11|((c>>10)&63)<<5|((c>>3)&31));}

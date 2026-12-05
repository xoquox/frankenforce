#include "visuals.h"
#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#define HEAD_START (3+8*SOLDIER_FRAMES)
#define PREVIEW_START (HEAD_START+8*FACE_COUNT)
#define PORTRAIT_START (PREVIEW_START+WEAPON_COUNT*KIT_COUNT*8)
#define VISUAL_COUNT (PORTRAIT_START+FACE_COUNT)
static Visual images[VISUAL_COUNT];
static uint32_t palette[FACE_COUNT+1][256];
static size_t memory;
static bool ready;
static unsigned little16(const unsigned char *p){return p[0]|((unsigned)p[1]<<8);}
static uint32_t little32(const unsigned char *p){return p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void release(void) {
  for(unsigned i=0;i<VISUAL_COUNT;i++){free(images[i].pixels);free(images[i].indices);images[i]=(Visual){0};}
  memory=0;ready=false;
}
bool visuals_load(void) {
  if(ready)return true;
  char path[128];ff_native_path(path,sizeof path,"assets/visuals.ffz");
  gzFile f=gzopen(path,"rb");if(!f){fprintf(stderr,"Missing prepared graphics: assets/visuals.ffz\n");return false;}
  unsigned char header[12],colors[1024];
  bool ok=gzread(f,header,12)==12 && !memcmp(header,"FFART003",8) && little32(header+8)==VISUAL_COUNT;
  ok=ok && gzread(f,colors,sizeof colors)==sizeof colors;
  if(ok)for(unsigned i=0;i<256;i++)palette[0][i]=i?little32(colors+i*4):0;
  static const unsigned char skins[FACE_COUNT][3]={
    {190,153,119},{122,83,60},{218,180,145},{157,111,78},{96,65,49},{201,161,119},{177,132,95},{230,192,161},
    {214,171,139},{132,89,65},{232,195,160},{174,125,89},{103,69,52},{204,162,117},{188,143,107},{225,185,158}};
  for(unsigned face=0;face<FACE_COUNT;face++)for(unsigned i=0;i<256;i++) {
    uint32_t c=palette[0][i];unsigned r=(c>>16)&255,g=(c>>8)&255,b=c&255;
    if(r>g+12 && g>b+15) {
      r=(unsigned)clampf(skins[face][0]*(g/148.f),0,255);
      b=(unsigned)clampf(skins[face][2]*(g/148.f),0,255);
      g=(unsigned)clampf(skins[face][1]*(g/148.f),0,255);
      c=RGB(r,g,b);
    }
    palette[face+1][i]=c;
  }
  for(unsigned i=0;i<VISUAL_COUNT && ok;i++) {
    unsigned char wh[4];if(gzread(f,wh,4)!=4){ok=false;break;}
    Visual *v=&images[i];v->w=little16(wh);v->h=little16(wh+2);
    unsigned w=i<3?384:i<HEAD_START?((i-3)/8>=POSE_DIE?128:100):i<PREVIEW_START?32:i<PORTRAIT_START?128:96;
    unsigned h=i<3?384:i<HEAD_START?112:i<PREVIEW_START?40:i<PORTRAIT_START?160:112;
    if(v->w!=w || v->h!=h){ok=false;break;}
    size_t bytes=(size_t)w*h*(i<3?4:1);
    void *data=malloc(bytes);if(!data){ok=false;break;}
    if(i<3)v->pixels=data;else v->indices=data;
    if(gzread(f,data,(unsigned)bytes)!=(int)bytes){ok=false;break;}
    if(i<3)for(unsigned at=0;at<w*h;at++)v->pixels[at]=little32((unsigned char *)data+at*4);
    memory+=bytes;
  }
  if(ok && gzgetc(f)!=-1)ok=false;
  int error;gzerror(f,&error);if(error!=Z_OK && error!=Z_STREAM_END)ok=false;
  if(gzclose(f)!=Z_OK)ok=false;
  if(!ok){release();fprintf(stderr,"Invalid prepared graphics\n");return false;}
  memory+=sizeof palette;ready=true;atexit(release);return true;
}
size_t visuals_bytes(void){return memory;}
const uint32_t *visual_colors(int face){return palette[face<0?0:1+(unsigned)face%FACE_COUNT];}
const Visual *visual_weapon(unsigned weapon){return &images[weapon%WEAPON_COUNT];}
const Visual *visual_soldier(unsigned direction,unsigned frame){return &images[3+(frame%SOLDIER_FRAMES)*8+direction%8];}
const Visual *visual_head(unsigned face,unsigned direction){return &images[HEAD_START+(face%FACE_COUNT)*8+direction%8];}
const Visual *visual_preview(unsigned weapon,unsigned kit,unsigned frame){return &images[PREVIEW_START+((weapon%WEAPON_COUNT)*KIT_COUNT+kit%KIT_COUNT)*8+frame%8];}
const Visual *visual_portrait(unsigned face){return &images[PORTRAIT_START+face%FACE_COUNT];}

#include "visuals.h"
#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <zlib.h>
#define HEAD_START (WEAPON_COUNT+8*SOLDIER_FRAMES)
#define PREVIEW_START (HEAD_START+8*FACE_COUNT)
#define PORTRAIT_START (PREVIEW_START+PRIMARY_COUNT*KIT_COUNT*8)
#define VISUAL_COUNT (PORTRAIT_START+FACE_COUNT)
static Visual images[VISUAL_COUNT];
static uint32_t palette[FACE_COUNT+1][256];
static CorpseFace *bodies[8];
static unsigned body_count[8];
static size_t memory;
static bool ready;
static Visual logo;
static unsigned little16(const unsigned char *p){return p[0]|((unsigned)p[1]<<8);}
static uint32_t little32(const unsigned char *p){return p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void release(void) {
  free(logo.pixels);logo=(Visual){0};
  for(unsigned i=0;i<VISUAL_COUNT;i++){free(images[i].pixels);free(images[i].indices);images[i]=(Visual){0};}
  for(unsigned i=0;i<8;i++){free(bodies[i]);bodies[i]=NULL;body_count[i]=0;}
  memory=0;ready=false;
}
bool visuals_load(void) {
  if(ready)return true;
  char path[128];ff_native_path(path,sizeof path,"assets/visuals.ffz");
  gzFile f=gzopen(path,"rb");if(!f){fprintf(stderr,"Missing prepared graphics: assets/visuals.ffz\n");return false;}
  unsigned char header[12],colors[1024];
  bool ok=gzread(f,header,12)==12 && !memcmp(header,"FFART007",8) && little32(header+8)==VISUAL_COUNT;
  ok=ok && gzread(f,colors,sizeof colors)==sizeof colors;
  if(ok)for(unsigned i=0;i<256;i++)palette[0][i]=i?little32(colors+i*4):0;
  for(unsigned face=0;face<FACE_COUNT;face++)for(unsigned i=0;i<256;i++)
    palette[face+1][i]=visual_skin_color(palette[0][i],(int)face);
  for(unsigned i=0;i<VISUAL_COUNT && ok;i++) {
    unsigned char wh[4];if(gzread(f,wh,4)!=4){ok=false;break;}
    Visual *v=&images[i];v->w=little16(wh);v->h=little16(wh+2);
    unsigned w=i<WEAPON_COUNT?384:i<HEAD_START?((i-WEAPON_COUNT)/8>=POSE_DIE?128:100):i<PREVIEW_START?32:i<PORTRAIT_START?128:96;
    unsigned h=i<WEAPON_COUNT?384:i<HEAD_START?112:i<PREVIEW_START?40:i<PORTRAIT_START?160:112;
    if(v->w!=w || v->h!=h){ok=false;break;}
    size_t bytes=(size_t)w*h*(i<WEAPON_COUNT?4:1);
    void *data=malloc(bytes);if(!data){ok=false;break;}
    if(i<WEAPON_COUNT)v->pixels=data;else v->indices=data;
    if(gzread(f,data,(unsigned)bytes)!=(int)bytes){ok=false;break;}
    if(i<WEAPON_COUNT)for(unsigned at=0;at<w*h;at++)v->pixels[at]=little32((unsigned char *)data+at*4);
    memory+=bytes;
  }
  for(unsigned pose=0;pose<8 && ok;pose++) {
    unsigned char raw[40];if(gzread(f,raw,4)!=4){ok=false;break;}
    unsigned count=little32(raw);if(count<64 || count>8192){ok=false;break;}
    bodies[pose]=calloc(count,sizeof(CorpseFace));body_count[pose]=count;
    if(!bodies[pose]){ok=false;break;}
    memory+=(size_t)count*sizeof(CorpseFace);
    for(unsigned i=0;i<count && ok;i++) {
      if(gzread(f,raw,40)!=40){ok=false;break;}
      CorpseFace *face=&bodies[pose][i];
      for(unsigned j=0;j<9;j++) {
        uint32_t bits=little32(raw+j*4);float value;memcpy(&value,&bits,4);
        if(!isfinite(value) || fabsf(value)>4){ok=false;break;}
        face->p[j/3][j%3]=value;
      }
      face->color=little32(raw+36);
      float ax=face->p[1][0]-face->p[0][0],ay=face->p[1][1]-face->p[0][1],az=face->p[1][2]-face->p[0][2];
      float bx=face->p[2][0]-face->p[0][0],by=face->p[2][1]-face->p[0][1],bz=face->p[2][2]-face->p[0][2];
      float nx=ay*bz-az*by,ny=az*bx-ax*bz,nz=ax*by-ay*bx;
      float length=sqrtf(nx*nx+ny*ny+nz*nz);if(length<1e-7f){ok=false;break;}
      face->nx=nx/length;face->ny=ny/length;face->nz=nz/length;
    }
  }
  if(ok && gzgetc(f)!=-1)ok=false;
  int error;gzerror(f,&error);if(error!=Z_OK && error!=Z_STREAM_END)ok=false;
  if(gzclose(f)!=Z_OK)ok=false;
  if(!ok){release();fprintf(stderr,"Invalid prepared graphics\n");return false;}
  ff_native_path(path,sizeof path,"assets/logo.ffz");
  f=gzopen(path,"rb");
  if(f) {
    unsigned char h[12];
    if(gzread(f,h,12)==12 && !memcmp(h,"FFLOGO01",8) && little16(h+8)==370 && little16(h+10)==65) {
      size_t bytes=370*65*4;
      logo.pixels=malloc(bytes);
      if(logo.pixels && gzread(f,logo.pixels,(unsigned)bytes)==(int)bytes && gzgetc(f)==-1) {
        logo.w=370;logo.h=65;
        for(unsigned i=0;i<370*65;i++)logo.pixels[i]=little32((unsigned char *)logo.pixels+i*4);
        memory+=bytes;
      } else {free(logo.pixels);logo=(Visual){0};}
    }
    gzclose(f);
  }
  memory+=sizeof palette;ready=true;atexit(release);return true;
}
const Visual *visual_logo(void){return &logo;}
size_t visuals_bytes(void){return memory;}
const uint32_t *visual_colors(int face){return palette[face<0?0:1+(unsigned)face%FACE_COUNT];}
const Visual *visual_weapon(unsigned weapon){return &images[weapon%WEAPON_COUNT];}
const Visual *visual_soldier(unsigned direction,unsigned frame){return &images[WEAPON_COUNT+(frame%SOLDIER_FRAMES)*8+direction%8];}
const Visual *visual_head(unsigned face,unsigned direction){return &images[HEAD_START+(face%FACE_COUNT)*8+direction%8];}
const Visual *visual_preview(unsigned weapon,unsigned kit,unsigned frame){return &images[PREVIEW_START+((weapon%PRIMARY_COUNT)*KIT_COUNT+kit%KIT_COUNT)*8+frame%8];}
const Visual *visual_portrait(unsigned face){return &images[PORTRAIT_START+face%FACE_COUNT];}

const CorpseFace *visual_corpse(unsigned frame,unsigned *count) {
  frame=frame>7?7:frame;*count=body_count[frame];return bodies[frame];
}
uint32_t visual_skin_color(uint32_t c,int face) {
  static const unsigned char skins[FACE_COUNT][3]={
    {190,153,119},{122,83,60},{218,180,145},{157,111,78},{96,65,49},{201,161,119},{177,132,95},{230,192,161},
    {214,171,139},{132,89,65},{232,195,160},{174,125,89},{103,69,52},{204,162,117},{188,143,107},{225,185,158}};
  unsigned r=(c>>16)&255,g=(c>>8)&255,b=c&255;face=(int)((unsigned)face%FACE_COUNT);
  if(r>g+12 && g>b+15) {
    float level=g/148.f;r=(unsigned)clampf(skins[face][0]*level,0,255);
    g=(unsigned)clampf(skins[face][1]*level,0,255);b=(unsigned)clampf(skins[face][2]*level,0,255);
    return RGB(r,g,b);
  }
  return c;
}

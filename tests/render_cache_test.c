#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(void) {
  View v;if(SDL_Init(SDL_INIT_TIMER)<0 || !map_load("data/sector-01.dcm.gz") || !view_init(&v,640,480))return 1;
  view_distance(&v,1200);game_init();actor_spawn(0);v.hide_hud=true;
  size_t bytes=(size_t)v.w*v.h*4;uint32_t *pixels=malloc(bytes);if(!pixels)return 1;
  static const float camera[][3]={{2055,2055,1},{2047,2047,1},{2049,2049,1},{2700,1700,1},{719,2688,1},{2055,2055,48}};
  char off[]="FRANKENFORCE_BUILDING_CACHE=0",on[]="FRANKENFORCE_BUILDING_CACHE=1";
  for(unsigned i=0;i<sizeof camera/sizeof *camera;i++)for(int dir=0;dir<8;dir++) {
    Actor *a=&game.actors[0];a->x=camera[i][0];a->z=camera[i][1];a->y=ground_at(a->x,a->z)+1.75f;view_zoom(&v,camera[i][2]);
    SDL_putenv(off);render(&v,0,dir*PI/4+dir*.007f,-.08f,false,false,"",60);memcpy(pixels,v.pixels,bytes);
    SDL_putenv(on);render(&v,0,dir*PI/4+dir*.007f,-.08f,false,false,"",60);
    if(memcmp(pixels,v.pixels,bytes)){fprintf(stderr,"CACHE FAIL camera %u direction %d\n",i,dir);return 1;}
  }
  free(pixels);view_free(&v);map_free();SDL_Quit();puts("CACHE PASS: identical pixels at 48 views, cell boundaries, ferry and 48x zoom");return 0;
}

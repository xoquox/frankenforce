#include "game.h"
#include <stdio.h>
#include <string.h>
int main(void){
 if(SDL_Init(SDL_INIT_TIMER)<0 || !map_load("data/stettfeld.dcm.gz"))return 1;
 char off[]="FRANKENFORCE_BUILDING_CACHE=0",on[]="FRANKENFORCE_BUILDING_CACHE=1";
 for(int scene=0;scene<3;scene++) {
   View v;if(!view_init(&v,scene==1?1280:640,scene==1?720:480))return 1;
   view_distance(&v,scene==1?1700:1200);game_init();actor_spawn(0);Actor *a=&game.actors[0];a->x=scene==2?2490.30f:2055;a->z=scene==2?1978.95f:2055;a->y=ground_at(a->x,a->z)+1.75f;
   float yaw=scene==2?-2.601f:PI,pitch=scene==2?.12f:0;
   for(int repeat=0;repeat<3;repeat++)for(int mode=0;mode<2;mode++) {
     bool enabled=(mode+repeat)%2==1;SDL_putenv(enabled?on:off);render(&v,0,yaw,pitch,false,false,"",60);
     uint64_t start=ff_perf_counter();
     for(int frame=0;frame<180;frame++)render(&v,0,yaw,pitch,false,false,"",60);
     double seconds=(double)(ff_perf_counter()-start)/ff_perf_frequency();
     printf("CACHE_PERF {\"scene\":\"%s\",\"enabled\":%s,\"repeat\":%d,\"frames\":180,\"seconds\":%.6f,\"fps\":%.2f}\n",scene==0?"village_low":scene==1?"village_hd":"forest",enabled?"true":"false",repeat,seconds,180/seconds);fflush(stdout);
   }
   view_free(&v);
 }
 map_free();SDL_Quit();return 0;
}

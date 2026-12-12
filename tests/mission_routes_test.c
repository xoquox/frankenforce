#include "game.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if(!(x)) { fprintf(stderr,"MISSION ROUTE FAIL %d: %s\n",__LINE__,#x); return 1; } } while(0)

int main(void) {
  CHECK(SDL_Init(SDL_INIT_TIMER)==0);
  CHECK(map_load("data/sector-01.dcm.gz"));
  CHECK(missions_load("missions/index.txt"));
  int convoy=-1;
  for(int m=0;m<mission_count;m++) {
    game_init_mission(m);actor_spawn(0);
    const Mission *mission=&missions[m];Actor *player=&game.actors[0];
    CHECK(hypotf(player->x-mission->spawn_x,player->z-mission->spawn_z)<4);
    CHECK(water_state_at(player->x,player->z,player->y-1.75f)==WATER_DRY);
    float nearest=1e9f;
    for(int e=PLAYERS;e<ACTORS;e++)if(game.actors[e].active)
      nearest=fminf(nearest,hypotf(player->x-game.actors[e].x,player->z-game.actors[e].z));
    CHECK(nearest>=300);
    int health=player->hp;
    for(int t=0;t<30*60;t++)game_step(STEP);
    CHECK(player->hp==health);
    for(int e=PLAYERS;e<ACTORS;e++)if(game.actors[e].active)CHECK(game.actors[e].alert_state==GUARD);
    printf("%s: start %.0f m from nearest guard, quiet approach\n",mission->name,nearest);
    if(strstr(mission->path,"strassensperre.lua"))convoy=m;
  }
  CHECK(convoy>=0);game_init_mission(convoy);
  for(int p=0;p<PLAYERS;p++)game.actors[p].active=false;
  float start[3][2];
  for(int i=0;i<3;i++){start[i][0]=game.objects[i].x;start[i][1]=game.objects[i].z;}
  for(int t=0;t<60*600;t++) {
    mission_scene_step(STEP);
    if(t==60*30)for(int i=0;i<3;i++)CHECK(hypotf(game.objects[i].x-start[i][0],game.objects[i].z-start[i][1])>35);
  }
  for(int i=0;i<3;i++) {
    ObjectState *object=&game.objects[i];
    if(!(object->state&OBJECT_ESCAPED)) {
      fprintf(stderr,"Vehicle %d stuck at %.2f %.2f, route %d\n",i,object->x,object->z,object->route);
      const MissionObject *d=&missions[convoy].objects[i];Point p=d->route[object->route];
      float dx=p.x-object->x,dz=p.z-object->z,length=hypotf(dx,dz);dx/=length;dz/=length;
      for(int edge=-1;edge<=1;edge++) {
        float front=d->kind==OBJ_TRUCK?4.1f:3.f,x=object->x+dx*front-dz*edge*.85f,z=object->z+dz*front+dx*edge*.85f;
        int cell=(int)(z/32)*map.block_n+(int)(x/32);
        for(int ref=map.building_heads[cell];ref>=0;ref=map.building_refs[ref].next) {
          unsigned index=map.building_refs[ref].building;Building *b=&map.buildings[index];
          if(index<map.scene_base && building_blocks(b,x,z,object->y,2.6f)) {
            fprintf(stderr,"Blocked by building %u style %u:",index,BUILDING_STYLE(b));
            for(unsigned j=0;j<b->point_count;j++)fprintf(stderr," %.2f,%.2f",b->points[j].x,b->points[j].z);
            fputc('\n',stderr);
          }
        }
      }
    }
    CHECK(object->state&OBJECT_ESCAPED);
  }
  puts("MISSION ROUTES PASS: safe starts and complete three-vehicle convoy route on prepared map");
  map_free();SDL_Quit();return 0;
}

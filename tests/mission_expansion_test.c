#include "game.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"EXPANSION FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
static void script(const char*body){
  FILE*f=fopen("missions/expansion-test.lua","wb");if(!f)exit(2);
  fputs("mission(\"TEST\",\"Mission\",\"SEKTOR\",\"data/sector-01.dcm.gz\")\nstart(2048,2048)\n",f);fputs(body,f);
  fputs("\n-- LOGIC\nfunction on_tick() for i=1,goal_count do if not done(i) then update_goal(i) end end end\n",f);fclose(f);
  f=fopen("missions/expansion-index.txt","wb");if(!f)exit(2);fputs("missions/expansion-test.lua\n",f);fclose(f);
  if(!missions_load("missions/expansion-index.txt"))exit(3);
  game_init_mission(0);actor_spawn(0);
}
static void secure_all(void){for(int k=0;k<game.goal_count;k++){Actor*a=&game.actors[0];a->x=game.objectives[k].x;a->z=game.objectives[k].z;a->input.buttons=INTERACT;for(int t=0;t<310;t++)mission_tick(STEP);}}
static bool walk_to(float x,float z){
  Actor*a=&game.actors[0];
  for(int t=0;t<1500;t++){float dx=x-a->x,dz=z-a->z;if(hypotf(dx,dz)<.10f){a->input=(Input){0};fprintf(stderr,"Stair waypoint %.2f %.2f feet %.3f\n",a->x,a->z,a->y-1.75f);return true;}a->input=(Input){.yaw=atan2f(dx,dz),.forward=.4f};game_step(STEP);}
  fprintf(stderr,"Stairs blocked at %.2f %.2f / feet %.2f, target %.2f %.2f\n",a->x,a->z,a->y-1.75f,x,z);return false;
}
int main(void){
  CHECK(SDL_Init(SDL_INIT_TIMER)==0);CHECK(map_load("data/sector-01.dcm.gz"));uint32_t hash=map.hash,base=map.building_count;
  int counts[]={0,1,7,16};
  for(unsigned n=0;n<sizeof counts/sizeof *counts;n++){
    char text[4096]="";for(int i=0;i<counts[n];i++){char line[160];snprintf(line,sizeof line,"goal(%d,2200,0,\"FLAGGE\")\n",2100+i*5);strcat(text,line);}script(text);
    CHECK(game.goal_count==counts[n]);secure_all();CHECK(game.won==(counts[n]>0));
    CHECK(mission_save("missions/expansion-copy.lua",&missions[0]));Mission saved;CHECK(mission_read("missions/expansion-copy.lua",&saved));CHECK(saved.goal_count==counts[n]);
  }
  script("goal(2200,2200,6,\"ALLE GEGNER\")\nenemy(2200,2200,0,0,0,0)\nenemy(2205,2200,0,0,0,1)\n");
  mission_tick(STEP);CHECK(!game.won);game.actors[PLAYERS].hp=0;mission_tick(STEP);CHECK(!game.won);game.actors[PLAYERS+1].hp=0;mission_tick(STEP);CHECK(game.won);
  script("goal(2048,2048,4,\"GEISEL RETTEN\",0,6)\nobject(7,2070,2048,0,0)\n");
  game.actors[0].x=2070;game.actors[0].input.buttons=INTERACT;mission_scene_step(.05f);CHECK(game.objects[0].state==HOSTAGE_FOLLOW);
  game.actors[0].x=2048;game.actors[0].input.buttons=0;
  for(int t=0;t<240;t++){mission_scene_step(.05f);mission_tick(.05f);}CHECK(game.won && game.objects[0].state==HOSTAGE_SAFE);
  game_restart();CHECK(game.objects[0].state==HOSTAGE_BOUND && game.objects[0].hp==100);mission_object_damage(0,200);mission_tick(STEP);CHECK(game.failed==1 && !game.won);
  script("goal(1850,1900,5,\"TURM\",1,12)\nobject(0,1850,1900,0,0)\nenemy(1850,1900,0,0,0,0,9)\n");
  CHECK(map.building_count>base+65);CHECK(actor_can_place(1850,1900,0,1.75f));CHECK(support_at(1850,1900,0)<.01f);
  game.actors[0].x=1850;game.actors[0].z=1900;game.actors[0].input.buttons=INTERACT;for(int t=0;t<310;t++)mission_tick(STEP);CHECK(!game.won);
  game.actors[PLAYERS].active=0;Actor*a=&game.actors[0];a->x=1847.8f;a->z=1897.25f;a->y=1.75f;
  CHECK(walk_to(1847.8f,1902.35f));CHECK(a->y-1.75f>2.8f);fprintf(stderr,"Cross support samples %.3f %.3f %.3f\n",support_at(1848.4f,1902.35f,3),support_at(1848.6f,1902.35f,3),support_at(1850,1902.35f,3));CHECK(walk_to(1850,1902.35f));
  CHECK(walk_to(1850,1897.65f));CHECK(a->y-1.75f>5.8f);CHECK(walk_to(1852.2f,1897.65f));
  CHECK(walk_to(1852.2f,1902.35f));CHECK(a->y-1.75f>8.8f);CHECK(walk_to(1850,1902.35f));CHECK(walk_to(1850,1900));
  game.actors[PLAYERS].active=1;game.actors[PLAYERS].hp=100;a->input.buttons=INTERACT;for(int t=0;t<310;t++)mission_tick(STEP);CHECK(!game.won);
  game.actors[PLAYERS].hp=0;for(int t=0;t<310;t++)mission_tick(STEP);CHECK(game.won);
  size_t memory=map.memory_bytes;for(int i=0;i<20;i++)game_restart();CHECK(map.memory_bytes==memory);
  script("goal(2100,2080,7,\"KONVOI\")\nobject(1,2100,2048,0,4)\nobject_route(1,2100,2080)\nobject(4,2100,2065,0,0)\n");
  for(int t=0;t<160;t++)mission_scene_step(.05f);
  CHECK(game.objects[0].z>2055 && game.objects[0].z<2062 && !(game.objects[0].state&OBJECT_ESCAPED));
  float before=game.objects[0].hp;mission_object_blast(2100,1,game.objects[0].z,260);CHECK(game.objects[0].hp<before);
  mission_object_damage(0,1000);mission_tick(STEP);CHECK(game.won && game.objects[0].hp==0);
  CHECK(mission_save("missions/expansion-copy.lua",&missions[0]));Mission copy;CHECK(mission_read("missions/expansion-copy.lua",&copy));CHECK(copy.object_count==2 && copy.objects[0].route_count==1 && copy.objects[0].speed==4);
  script("goal(2100,2080,7,\"KONVOI\")\nobject(2,2100,2048,0,4)\nobject_route(1,2100,2080)\n");
  for(int t=0;t<200;t++){mission_scene_step(.05f);mission_tick(.05f);}CHECK(game.failed==2 && !game.won);
  game_restart();a=&game.actors[0];a->x=2048;a->z=2048;a->yaw=PI/2;a->weapon=0;inventory_init(a);
  game.objects[0].x=2070;game.objects[0].z=2048;game.objects[0].yaw=0;game.objects[0].state=0;mission_scene_sync();
  combat_shoot(0);for(int t=0;t<20;t++)combat_advance(.01f);CHECK(game.objects[0].hp<220);
  script("goal(2300,2300,0,\"ZIEL\")\nobject(3,2050,2048,0,0)\nobject(5,2070,2048,0,0)\nobject(6,2090,2048,0,0)\n");
  a=&game.actors[0];a->reserve[0]=0;a->input.buttons=INTERACT;mission_scene_step(.05f);CHECK(a->reserve[0]==150 && game.objects[0].uses==2);
  mission_scene_step(.05f);CHECK(game.objects[0].uses==2);CHECK(!actor_can_place(2070,2048,0,1.75f));
  a->input.buttons=0;mission_scene_step(.05f);a->x=2090;a->z=2048.5f;float hp=a->hp;mission_scene_step(.5f);CHECK(a->hp<hp);
  mission_scene_clear();CHECK(map.building_count==base && map.hash==hash);CHECK(actor_can_place(2070,2048,0,1.75f));
  map_free();SDL_Quit();puts("EXPANSION PASS: 0/1/7/16 goals, rescue/escort/failure, all enemies, three flights of stairs, guarded tower, convoy route/block/destruction/escape, ballistic vehicle hit, supplies, barbed wire, persistence and cleanup");return 0;
}

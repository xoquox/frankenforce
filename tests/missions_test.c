#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if(!(x)){fprintf(stderr,"MISSION FAIL %d: %s\n",__LINE__,#x);return 1;} }while(0)
static void write_script(const char *s){FILE*f=fopen("/tmp/frankenforce-script-test.lua","wb");if(!f)exit(1);fputs(s,f);fclose(f);}
int main(void){
  CHECK(map_load("data/sector-01.dcm.gz"));CHECK(missions_load("missions/index.txt"));CHECK(mission_count==4);
  CHECK(missions[0].enemy_count==9 && missions[3].enemy_count==BOTS);
  CHECK(missions[3].ferry_goal==1 && missions[3].waypoint_count==2);
  uint32_t hash=missions_hash();CHECK(hash!=0);
  Mission m;
  write_script("while 1 do end\n");CHECK(!mission_read("/tmp/frankenforce-script-test.lua",&m));
  write_script("mission(\"broken\",\"\",\"\",\"../secret\")\n");CHECK(!mission_read("/tmp/frankenforce-script-test.lua",&m));
  write_script("complete(1)\n");game.objectives[0].done=0;CHECK(!mission_read("/tmp/frankenforce-script-test.lua",&m));CHECK(!game.objectives[0].done);
  write_script("dofile(\"secret\")\n");CHECK(!mission_read("/tmp/frankenforce-script-test.lua",&m));
  write_script("local a={} while 1 do a={a,a,a,a,a,a,a,a,a,a,a,a,a,a,a,a} end\n");CHECK(!mission_read("/tmp/frankenforce-script-test.lua",&m));
  game_init_mission(0);actor_spawn(0);for(int i=PLAYERS;i<ACTORS;i++)game.actors[i].active=0;
  for(int k=0;k<OBJECTIVES;k++){game.actors[0].x=game.objectives[k].x;game.actors[0].z=game.objectives[k].z;game.actors[0].input.buttons=INTERACT;for(int t=0;t<310;t++)mission_tick(STEP);CHECK(game.objectives[k].done);}
  CHECK(game.won);game_init_mission(0);CHECK(!game.won && !game.objectives[0].done);
  game_init_mission(3);actor_spawn(0);game.actors[0].x=game.objectives[0].x;game.actors[0].z=game.objectives[0].z;mission_tick(STEP);CHECK(game.objectives[0].done);
  game.actors[0].x=game.objectives[1].x;game.actors[0].z=game.objectives[1].z;game.actors[0].input.buttons=INTERACT;
  for(int t=0;t<310;t++)mission_tick(STEP);
  CHECK(!game.objectives[1].done);
  for(int i=PLAYERS+6;i<PLAYERS+12;i++)game.actors[i].hp=0;
  for(int t=0;t<310;t++)mission_tick(STEP);
  CHECK(game.objectives[1].done);
  game.actors[0].x=game.objectives[2].x;game.actors[0].z=game.objectives[2].z;game.ferry_position=1;mission_tick(STEP);CHECK(!game.objectives[2].done);
  game.ferry_passengers=1;mission_tick(STEP);CHECK(game.won);
  m=missions[3];m.spawn_x+=4;CHECK(mission_save("/tmp/frankenforce-script-copy.lua",&m));Mission copy;CHECK(mission_read("/tmp/frankenforce-script-copy.lua",&copy));CHECK(copy.ferry_goal==1 && copy.enemy_count==BOTS && copy.spawn_x==m.spawn_x);
  FILE*f=fopen("/tmp/frankenforce-script-copy.lua","rb");CHECK(f);char buffer[65537];size_t n=fread(buffer,1,sizeof buffer-1,f);fclose(f);buffer[n]=0;CHECK(strstr(buffer,"if done(2) and arrived() then complete(3) end"));
  f=fopen("/tmp/frankenforce-script-copy.lua","wb");CHECK(f);
  for(size_t i=0;i<n;i++){if(buffer[i]=='\n')fputc('\r',f);fputc(buffer[i],f);}CHECK(fclose(f)==0);
  CHECK(mission_save("/tmp/frankenforce-script-crlf.lua",&copy));CHECK(mission_read("/tmp/frankenforce-script-crlf.lua",&m));
  remove("/tmp/frankenforce-script-crlf.lua");
  Map old=map;CHECK(!map_replace("data/missing.dcm.gz"));CHECK(map.ground==old.ground && map.hash==old.hash);
  CHECK(missions_hash()==hash);remove("/tmp/frankenforce-script-test.lua");remove("/tmp/frankenforce-script-copy.lua");map_free();
  puts("MISSIONS PASS: four scripts, bounded execution, runtime isolation, objectives, ferry guards/passengers, restart, save-as logic, transactional map replacement");return 0;
}

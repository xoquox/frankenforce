#include "game.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if(!(x)){fprintf(stderr,"COMBAT FAIL %d: %s\n",__LINE__,#x);return 1;} }while(0)
static Actor *player,*enemy;
static void scene(void) {
  memset(&game,0,sizeof game);player=&game.actors[0];enemy=&game.actors[PLAYERS];
  *player=(Actor){.x=2000,.z=2000,.y=1.2f,.active=1,.hp=100};inventory_init(player);
  *enemy=(Actor){.x=2000,.z=2100,.y=1.75f,.active=1,.hp=100};
}
int main(void) {
  map.n=2048;map.cell=2;map.extent=4096;map.block_n=128;map.ferry_building=-1;
  map.ground=calloc(2048*2048,2);map.kind=calloc(2048*2048,1);CHECK(map.ground && map.kind);
  scene();CHECK(player->ammo==30 && inventory_reserve(player)==150);
  player->ammo=17;inventory_select(player,1);CHECK(player->weapon==W_PISTOL && player->ammo==15);
  inventory_select(player,0);CHECK(player->ammo==17);
  enemy->active=0;player->y=1.75f;
  for(int magazine=0;magazine<5;magazine++) {
    player->ammo=0;player->input.buttons=RELOAD;game_step(STEP);CHECK(player->reload>0);
    for(int tick=0;tick<120;tick++)game_step(STEP);
    CHECK(player->ammo==30 && inventory_reserve(player)==(4-magazine)*30);
  }
  player->ammo=0;game_step(STEP);CHECK(player->reload<=0 && player->ammo==0);
  player->secondary=player->utility=2;inventory_init(player);CHECK(player->reserve[0]==210);
  inventory_select(player,1);CHECK(player->slot==0);
  player->secondary=player->utility=0;player->kit=3;inventory_init(player);CHECK(player->reserve[0]==300 && player->loaded[2]==5 && kits[3].regen==0);
  scene();combat_shoot(0);CHECK(enemy->hp==100 && player->ammo==29);
  combat_advance(.05f);game_animate(.05f);CHECK(enemy->hp==100);
  Projectile *bullet=&game.projectiles[0];Tracer *trace=&game.tracers[bullet->serial%TRACERS];
  CHECK(fabsf(bullet->z-(trace->z+(trace->tz-trace->z)*trace->age))<.001f);
  CHECK(fabsf(bullet->y-(trace->y+(trace->ty-trace->y)*trace->age-4.905f*trace->age*trace->age))<.001f);
  combat_advance(.05f);CHECK(enemy->hp==100);combat_advance(.03f);CHECK(enemy->wounds==3 && !bullet->active);
  CHECK(trace->duration>.11f && trace->duration<.12f);
  scene();combat_shoot(0);combat_advance(.05f);enemy->x+=2;combat_advance(.10f);CHECK(enemy->hp==100);
  scene();player->weapon=W_HEAVY;inventory_init(player);combat_shoot(0);combat_advance(.13f);CHECK(enemy->hp==0);
  CHECK(weapon_zoom(W_SNIPER,4)==12 && weapon_zoom(W_HEAVY,4)==48 && weapons[W_HEAVY].hearing>=500);
  scene();enemy->active=0;inventory_select(player,2);combat_shoot(0);CHECK(player->ammo==2);
  for(int i=0;i<182;i++)combat_advance(STEP);
  CHECK(game.blast_serial==1 && !game.blasts[1].smoke);
  scene();enemy->active=0;player->utility=1;inventory_init(player);inventory_select(player,2);combat_shoot(0);
  for(int i=0;i<182;i++)combat_advance(STEP);
  CHECK(game.blasts[1].smoke);
  Blast *smoke=&game.blasts[1];smoke->age=2;CHECK(vegetation_visibility(smoke->x-8,smoke->y+1.5f,smoke->z,smoke->x+8,smoke->y+1.5f,smoke->z)<.1f);
  scene();enemy->z=2001;inventory_select(player,3);combat_shoot(0);CHECK(enemy->wounds==3 && player->ammo==1);
  /* A trunk across a 32 m boundary blocks both bullets and movement. */
  scene();enemy->active=0;map.trees=calloc(1,sizeof(Tree));map.tree_ground=calloc(1,sizeof(float));map.forest=calloc(128*128,sizeof(ForestPatch));CHECK(map.trees && map.tree_ground && map.forest);
  map.tree_count=1;map.trees[0]=(Tree){2016.2f,2000,24,16};
  map.forest[62*128+63]=(ForestPatch){.first=0,.count=1};
  CHECK(!visible(2015,1.2f,2000,2016,1.2f,2000));
  player->x=2014;player->z=2000;player->y=1.75f;player->input=(Input){.yaw=PI/2,.forward=1};
  for(int i=0;i<90;i++)game_step(STEP);
  CHECK(player->x<2015.6f);
  map.trees[0]=(Tree){2016.2f,2000,2,3};
  CHECK(vegetation_visibility(2015,1,1999.5f,2018,1,1999.5f)<.4f);
  CHECK(visible(2015,1,1999.5f,2018,1,1999.5f));
  map_free();puts("COMBAT PASS: finite magazines, loadout tradeoffs, slots, delayed ballistic hits, moving targets, heavy rifle, grenades, smoke, knife, vegetation cover and trunk collision");return 0;
}

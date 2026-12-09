#include "game.h"
#define main ff_embedded_game_main
#include "../src/main.c"
#undef main
#undef CHECK
#define CHECK(x) do {if(!(x)){fprintf(stderr,"RESULT FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
static void win(void){for(int k=0;k<OBJECTIVES;k++)game.objectives[k].done=1;mission_tick(STEP);}
static void choose_result(App*a,int selected){
  a->menu.selected=selected;FFEvent e={0};e.type=FF_KEYDOWN;e.data.key.keysym.sym=SDLK_RETURN;
  action(a,menu_event(&a->menu,&e,&a->view,0,0));
}
int main(int argc,char**argv){
  CHECK(argc==2);CHECK(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER)==0);
  CHECK(map_load("data/sector-01.dcm.gz"));CHECK(missions_load("missions/index.txt"));
  App a={0};settings_defaults(&a.settings);menu_init(&a.menu,&a.settings);
  a.window=ff_create_window("Frankenforce",640,480);CHECK(a.window);CHECK(view_init(&a.view,640,480));
  a.menu.mode=MODE_SINGLE;a.menu.weapon=1;a.menu.kit=1;a.menu.secondary=1;a.menu.utility=1;a.menu.settings.face=12;
  CHECK(start_session(&a));win();mission_result(&a);
  CHECK(a.menu.page==UI_SUCCESS && !a.captured && a.menu.selected==1);
  uint32_t tick=game.tick;game_step(STEP);CHECK(game.tick>tick);
  choose_result(&a,1);CHECK(a.menu.page==UI_CLOSED && a.captured && game.won);
  for(int i=0;i<20;i++)mission_result(&a);
  CHECK(a.menu.page==UI_CLOSED);
  menu_open(&a.menu,UI_SUCCESS);game.actors[0].hp=4;game.actors[0].ammo=0;game.actors[PLAYERS].hp=0;
  game.blasts[0].serial=1;game.impacts[0].serial=1;game.projectiles[0].active=1;
  choose_result(&a,0);
  CHECK(game.round==2 && !game.won && !game.objectives[0].done && game.actors[PLAYERS].hp>0);
  CHECK(a.active && a.menu.page==UI_CLOSED && a.captured && !a.victory_seen);
  CHECK(game.actors[0].weapon==1 && game.actors[0].kit==1 && game.actors[0].face==12 && game.actors[0].hp==125 && game.actors[0].ammo==10);
  CHECK(game.actors[0].secondary==1 && game.actors[0].utility==1);
  CHECK(!game.blasts[0].serial && !game.impacts[0].serial && !game.projectiles[0].active);
  win();mission_result(&a);CHECK(a.menu.page==UI_SUCCESS);choose_result(&a,2);
  CHECK(!a.active && a.menu.page==UI_MAIN && !a.net);
  a.active=true;a.mode=MODE_JOIN;a.round=1;game.round=2;
  a.menu.mode=MODE_JOIN;menu_open(&a.menu,UI_SUCCESS);mission_result(&a);
  CHECK(a.menu.page==UI_CLOSED && a.captured && !a.victory_seen);
  end_session(&a);
  a.menu.mode=MODE_JOIN;menu_open(&a.menu,UI_SUCCESS);CHECK(a.menu.selected==0);
  choose_result(&a,0);CHECK(a.menu.page==UI_CLOSED);
  menu_open(&a.menu,UI_SUCCESS);choose_result(&a,1);CHECK(a.menu.page==UI_MAIN);
  a.menu.mode=MODE_HOST;snprintf(a.menu.port,sizeof a.menu.port,"%s",argv[1]);CHECK(start_session(&a));
  puts("RESULT HOST READY");fflush(stdout);
  double start=game_ticks()/1000.;int restarted=0;uint32_t joined=0;
  while(game_ticks()/1000.-start<4.5){
    net_poll(a.net,(Input){0});
    if(net_peers(a.net)>0 && !joined)joined=SDL_GetTicks();
    if(joined && !restarted && SDL_GetTicks()-joined>250){
      win();mission_result(&a);CHECK(a.menu.page==UI_SUCCESS);choose_result(&a,0);
      CHECK(net_peers(a.net)==1 && game.actors[1].active && game.round==2);
      CHECK(game.actors[1].weapon==2 && game.actors[1].kit==1);
      puts("RESULT HOST RESTARTED");fflush(stdout);restarted=1;
    }
    game_step(STEP);net_tick(a.net,STEP);SDL_Delay(16);
  }
  CHECK(restarted);end_session(&a);view_free(&a.view);ff_destroy_window(a.window);map_free();SDL_Quit();
  puts("RESULT PASS: one-shot prompt, live simulation, continue, restart, loadout, enemies, effects, menu exit, host restart keeps peer");return 0;
}

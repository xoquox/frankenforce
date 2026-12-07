#include "game.h"
#include "menu.h"
#include "licenses.h"
#include "visuals.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc,char **argv) {
  if(argc!=2 || SDL_Init(SDL_INIT_TIMER)<0 || !map_load("data/sector-01.dcm.gz"))return 1;
  View v;if(!view_init(&v,960,540))return 1;
  game_init();actor_spawn(0);
  if(!visual_logo()->pixels || visual_logo()->w!=370)return 2;
  for(int doc=0;doc<license_count();doc++) {
    int n=license_lines(doc);
    if(n<2 || strstr(license_line(doc,0),"DATEI FEHLT") || strstr(license_line(doc,n-1),"DOKUMENT ZU LANG"))return 3;
  }
  Settings settings;settings_defaults(&settings);Menu menu;menu_init(&menu,&settings);
  char path[1024];
  menu_draw(&v,&menu,"");snprintf(path,sizeof path,"%s/title.ppm",argv[1]);save_ppm(&v,path);
  menu.parent=UI_MAIN;menu_open(&menu,UI_LICENSE);
  menu_draw(&v,&menu,"");snprintf(path,sizeof path,"%s/licenses.ppm",argv[1]);save_ppm(&v,path);
  FFEvent event={0};event.type=FF_KEYDOWN;event.data.key.keysym.sym=SDLK_PAGEDOWN;
  menu_event(&menu,&event,&v,0,0);if(menu.license_line!=15)return 4;
  event.data.key.keysym.sym=SDLK_END;menu_event(&menu,&event,&v,0,0);
  if(menu.license_line%15 || menu.license_line>=license_lines(0))return 5;
  event.data.key.keysym.sym=SDLK_RIGHT;menu_event(&menu,&event,&v,0,0);
  if(menu.license_document!=1 || menu.license_line!=0)return 6;
  event.data.key.keysym.sym=SDLK_ESCAPE;menu_event(&menu,&event,&v,0,0);if(menu.page!=UI_MAIN)return 7;
  const float scenes[][5]={{2055,2055,0,PI,0},{2055,2055,90,.3f,-.25f},{1370,3450,2,0,0}};
  for(int i=0;i<3;i++) {
    Actor *a=&game.actors[0];a->x=scenes[i][0];a->z=scenes[i][1];a->y=ground_at(a->x,a->z)+1.75f+scenes[i][2];
    render(&v,0,scenes[i][3],scenes[i][4],false,false,"",60);
    snprintf(path,sizeof path,"%s/scene-%d.ppm",argv[1],i+1);save_ppm(&v,path);
  }
  view_free(&v);map_free();SDL_Quit();puts("PRESENTATION PASS: logo, complete license files, navigation, captures");return 0;
}

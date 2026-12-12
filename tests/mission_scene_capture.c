#include "game.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc,char**argv){
  if(argc!=2 || SDL_Init(SDL_INIT_TIMER)<0 || !map_load("data/sector-01.dcm.gz"))return 1;
  mission_count=1;Mission*m=&missions[0];memset(m,0,sizeof *m);m->object_count=10;
  m->objects[0]=(MissionObject){.kind=OBJ_TOWER,.x=2010,.z=1985};
  m->objects[1]=(MissionObject){.kind=OBJ_TRUCK,.x=2048,.z=2000};
  m->objects[2]=(MissionObject){.kind=OBJ_PICKUP,.x=2056,.z=1990,.yaw=-.25f};
  int kinds[]={OBJ_AMMO,OBJ_BARRIER,OBJ_SANDBAGS,OBJ_WIRE,OBJ_HOSTAGE,OBJ_CRATE,OBJ_TANKTRAP};
  for(int i=0;i<7;i++)m->objects[i+3]=(MissionObject){.kind=kinds[i],.x=2030+i*5.f,.z=2010};
  game.mission=0;mission_scene_begin();game.actors[0]=(Actor){.active=1,.hp=100,.weapon=0};inventory_init(&game.actors[0]);
  View v;if(!view_init(&v,960,540))return 2;view_distance(&v,1200);v.hide_hud=true;
  const float camera[][5]={{2048,2029,8,PI,-.12f},{2037,2009,1.75f,2.25f,.03f},{2050,2002,1.75f,2.68f,.03f},{2000,1972,1.75f,.655f,.30f}};
  for(int i=0;i<4;i++){Actor*a=&game.actors[0];a->x=camera[i][0];a->z=camera[i][1];a->y=camera[i][2];render(&v,0,camera[i][3],camera[i][4],false,false,"",60);char path[512];snprintf(path,sizeof path,"%s/model-%d.ppm",argv[1],i);save_ppm(&v,path);}
  view_free(&v);map_free();SDL_Quit();return 0;
}

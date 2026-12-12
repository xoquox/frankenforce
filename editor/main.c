#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

enum { SELECT, START, WAYPOINT, ENEMY, GOAL, OBJECT, DRIVE };
typedef struct {
  Mission mission, undo[16];
  int history,tool,selected,kind,dirty,field,quit_armed,browser;
  int goal_index,object_kind,popup,scene_dirty;
  char files[MAX_MISSIONS][192];int file_count;
  float cx,cz,scale;
  char path[192],status[192];
} Editor;
static Editor ed;
static View canvas;
static const int panel=744;
static void box(int x,int y,int w,int h,uint32_t color){
  for(int yy=y;yy<y+h;yy++)if(yy>=0 && yy<canvas.h)for(int xx=x;xx<x+w;xx++)if(xx>=0 && xx<canvas.w)canvas.pixels[yy*canvas.stride+xx]=color;
}
static void text(int x,int y,const char*s){text_draw(&canvas,x,y,s,0xffdce0c7,1);}
static void button(int y,const char*s,int active){box(panel+8,y,264,24,active?0xff566b43:0xff303d2d);text(panel+15,y+8,s);}
static int px(float x){return (int)(panel*.5f+(x-ed.cx)/ed.scale);}
static int py(float z){return (int)(384+(z-ed.cz)/ed.scale);}
static Point world(int x,int y){return (Point){ed.cx+(x-panel*.5f)*ed.scale,ed.cz+(y-384)*ed.scale};}
static void line(Point a,Point b,uint32_t c){int x=px(a.x),y=py(a.z),dx=px(b.x)-x,dy=py(b.z)-y,n=abs(dx)>abs(dy)?abs(dx):abs(dy);if(n>100000)return;for(int i=0;i<=n;i++){int xx=x+(n?dx*i/n:0),yy=y+(n?dy*i/n:0);if(xx>=0 && xx<panel)box(xx,yy,1,1,c);}}
static void mark(float x,float z,const char*label,uint32_t c){int sx=px(x),sy=py(z);if(sx<5 || sx>panel-40 || sy<5 || sy>733)return;box(sx-3,sy-3,7,7,c);text(sx+7,sy-3,label);}
static void remember(void){if(ed.history==16){memmove(ed.undo,ed.undo+1,15*sizeof(Mission));ed.history--;}ed.undo[ed.history++]=ed.mission;ed.dirty=1;ed.quit_armed=0;ed.scene_dirty=1;}
static void undo(void){if(ed.history){ed.mission=ed.undo[--ed.history];ed.dirty=1;ed.selected=-1;ed.scene_dirty=1;}}
static Point *selected_point(void){
  static Point p;
  if(ed.selected<0)return NULL;
  if(ed.kind==START){p=(Point){ed.mission.spawn_x,ed.mission.spawn_z};return &p;}
  if(ed.kind==WAYPOINT && ed.selected<ed.mission.waypoint_count)return &ed.mission.waypoints[ed.selected];
  if(ed.kind==ENEMY && ed.selected<ed.mission.enemy_count){MissionEnemy*e=&ed.mission.enemies[ed.selected];p=(Point){e->x,e->z};return &p;}
  if(ed.kind==GOAL && ed.selected<ed.mission.goal_count){MissionGoal*g=&ed.mission.goals[ed.selected];p=(Point){g->x,g->z};return &p;}
  if(ed.kind==OBJECT && ed.selected<ed.mission.object_count){MissionObject*d=&ed.mission.objects[ed.selected];p=(Point){d->x,d->z};return &p;}
  return NULL;
}
static void move_selected(Point p){
  if(ed.kind==START){ed.mission.spawn_x=p.x;ed.mission.spawn_z=p.z;}
  else if(ed.kind==WAYPOINT)ed.mission.waypoints[ed.selected]=p;
  else if(ed.kind==ENEMY){ed.mission.enemies[ed.selected].x=p.x;ed.mission.enemies[ed.selected].z=p.z;}
  else if(ed.kind==GOAL){ed.mission.goals[ed.selected].x=p.x;ed.mission.goals[ed.selected].z=p.z;}
  else if(ed.kind==OBJECT){ed.mission.objects[ed.selected].x=p.x;ed.mission.objects[ed.selected].z=p.z;}
  ed.scene_dirty=1;
}
static void choose(Point p){float best=16*ed.scale;ed.selected=-1;
  for(int kind=START;kind<=OBJECT;kind++){
    int n=kind==WAYPOINT?ed.mission.waypoint_count:kind==ENEMY?ed.mission.enemy_count:kind==GOAL?ed.mission.goal_count:kind==OBJECT?ed.mission.object_count:1;
    for(int i=0;i<n;i++){
      Point q=kind==START?(Point){ed.mission.spawn_x,ed.mission.spawn_z}:kind==WAYPOINT?ed.mission.waypoints[i]:kind==ENEMY?(Point){ed.mission.enemies[i].x,ed.mission.enemies[i].z}:kind==GOAL?(Point){ed.mission.goals[i].x,ed.mission.goals[i].z}:(Point){ed.mission.objects[i].x,ed.mission.objects[i].z};
      float d=hypotf(q.x-p.x,q.z-p.z);if(d<=best){best=d;ed.kind=kind;ed.selected=i;if(kind==GOAL)ed.goal_index=i;}
    }
  }
}
static void count_goals(int delta){
  int n=ed.mission.goal_count;if(n+delta<0 || n+delta>MAX_OBJECTIVES)return;remember();
  if(delta>0){MissionGoal*g=&ed.mission.goals[n];*g=(MissionGoal){.x=ed.mission.spawn_x,.z=ed.mission.spawn_z-60*(n+1),.kind=GOAL_CAPTURE};snprintf(g->label,sizeof g->label,"%c: FLAGGE SICHERN",'A'+n);ed.goal_index=n;}
  ed.mission.goal_count+=delta;
  if(ed.goal_index>=ed.mission.goal_count)ed.goal_index=ed.mission.goal_count?ed.mission.goal_count-1:0;
  if(ed.mission.ferry_goal>=ed.mission.goal_count)ed.mission.ferry_goal=-1;
  ed.kind=GOAL;ed.selected=ed.mission.goal_count?ed.goal_index:-1;
}
static void goal_type(int delta){if(ed.selected<0 || ed.kind!=GOAL || ed.selected>=ed.mission.goal_count)return;remember();MissionGoal*g=&ed.mission.goals[ed.selected];g->kind=(g->kind+delta+GOAL_TYPES)%GOAL_TYPES;snprintf(g->label,sizeof g->label,"%c: %s",'A'+ed.selected,mission_goal_type(g->kind));}
static void place(Point p){
  p.x=clampf(p.x,1,map.extent-1);p.z=clampf(p.z,1,map.extent-1);
  if(ed.tool==SELECT){choose(p);return;}
  if(ed.tool==DRIVE){
    if(ed.kind!=OBJECT || ed.selected<0)return;
    MissionObject*d=&ed.mission.objects[ed.selected];
    if((d->kind!=OBJ_TRUCK && d->kind!=OBJ_PICKUP) || d->route_count==OBJECT_ROUTES)return;
    remember();d->route[d->route_count++]=p;return;
  }
  if(ed.tool==GOAL && !ed.mission.goal_count)count_goals(1);
  remember();ed.kind=ed.tool;ed.selected=0;
  if(ed.tool==START){ed.mission.spawn_x=p.x;ed.mission.spawn_z=p.z;}
  if(ed.tool==WAYPOINT){if(ed.mission.waypoint_count==32)return;ed.selected=ed.mission.waypoint_count;ed.mission.waypoints[ed.mission.waypoint_count++]=p;}
  if(ed.tool==ENEMY){if(ed.mission.enemy_count==BOTS)return;ed.selected=ed.mission.enemy_count;ed.mission.enemies[ed.mission.enemy_count++]=(MissionEnemy){.x=p.x,.z=p.z,.yaw=PI};}
  if(ed.tool==GOAL){ed.selected=ed.goal_index;ed.mission.goals[ed.selected].x=p.x;ed.mission.goals[ed.selected].z=p.z;}
  if(ed.tool==OBJECT){if(ed.mission.object_count==MISSION_OBJECTS)return;ed.selected=ed.mission.object_count;ed.mission.objects[ed.mission.object_count++]=(MissionObject){.x=p.x,.z=p.z,.kind=ed.object_kind};}
}
static void erase(void){if(ed.selected<0)return;
  remember();int i=ed.selected;
  if(ed.kind==WAYPOINT){memmove(ed.mission.waypoints+i,ed.mission.waypoints+i+1,(ed.mission.waypoint_count-i-1)*sizeof(Point));ed.mission.waypoint_count--;}
  if(ed.kind==ENEMY){memmove(ed.mission.enemies+i,ed.mission.enemies+i+1,(ed.mission.enemy_count-i-1)*sizeof(MissionEnemy));ed.mission.enemy_count--;}
  if(ed.kind==GOAL){memmove(ed.mission.goals+i,ed.mission.goals+i+1,(ed.mission.goal_count-i-1)*sizeof(MissionGoal));ed.mission.goal_count--;ed.goal_index=0;if(ed.mission.ferry_goal==i)ed.mission.ferry_goal=-1;else if(ed.mission.ferry_goal>i)ed.mission.ferry_goal--;}
  if(ed.kind==OBJECT){memmove(ed.mission.objects+i,ed.mission.objects+i+1,(ed.mission.object_count-i-1)*sizeof(MissionObject));ed.mission.object_count--;for(int k=0;k<ed.mission.goal_count;k++){int*t=&ed.mission.goals[k].target;if(*t==i+1)*t=0;else if(*t>i+1)(*t)--;}}
  ed.selected=-1;
}
static char *field(size_t*size){switch(ed.field){case 1:*size=sizeof ed.path;return ed.path;case 2:*size=sizeof ed.mission.name;return ed.mission.name;case 3:*size=sizeof ed.mission.description;return ed.mission.description;case 4:*size=sizeof ed.mission.route;return ed.mission.route;case 5:*size=sizeof ed.mission.map_path;return ed.mission.map_path;case 6:if(ed.kind==GOAL && ed.selected>=0 && ed.selected<ed.mission.goal_count){*size=sizeof ed.mission.goals[0].label;return ed.mission.goals[ed.selected].label;}break;}*size=0;return NULL;}
static void load(void){
  if(ed.dirty && !ed.quit_armed){ed.quit_armed=1;snprintf(ed.status,sizeof ed.status,"UNGESPEICHERT. LADEN ERNEUT BESTAETIGEN.");return;}
  Mission m;if(!mission_read(ed.path,&m)){snprintf(ed.status,sizeof ed.status,"MISSION NICHT GELADEN");return;}
  char old[192];snprintf(old,sizeof old,"%s",ed.mission.map_path);
  if(strcmp(m.map_path,old) && !map_replace(m.map_path)){snprintf(ed.status,sizeof ed.status,"KARTE NICHT GELADEN");return;}
  ed.mission=m;ed.history=ed.dirty=0;ed.selected=-1;ed.goal_index=0;ed.scene_dirty=1;ed.cx=m.spawn_x;ed.cz=m.spawn_z;ed.scale=2;snprintf(ed.status,sizeof ed.status,"GELADEN");}
static void new_mission(int preset){
  if(ed.dirty && !ed.quit_armed){ed.quit_armed=1;snprintf(ed.status,sizeof ed.status,"UNGESPEICHERT. NEU ERNEUT ANKLICKEN.");return;}
  remember();memset(&ed.mission,0,sizeof ed.mission);ed.mission.ferry_goal=-1;
  for(int n=1;n<10000;n++){
    char native[256];snprintf(ed.path,sizeof ed.path,"missions/einsatz-%02d.lua",n);ff_native_path(native,sizeof native,ed.path);
    FILE*f=fopen(native,"rb");if(!f)break;fclose(f);
  }
  snprintf(ed.mission.name,sizeof ed.mission.name,"NEUER EINSATZ");
  snprintf(ed.mission.description,sizeof ed.mission.description,"Drei Kontrollpunkte sichern.");snprintf(ed.mission.route,sizeof ed.mission.route,"EINSATZGEBIET");
  snprintf(ed.mission.map_path,sizeof ed.mission.map_path,"%s",map.path);
  ed.mission.spawn_x=map.spawn_x;ed.mission.spawn_z=map.spawn_z;
  ed.mission.goal_count=preset==0?3:1;
  int types[]={GOAL_CAPTURE,GOAL_RESCUE,GOAL_TOWER,GOAL_ELIMINATE,GOAL_DESTROY};
  for(int i=0;i<ed.mission.goal_count;i++){MissionGoal*g=&ed.mission.goals[i];g->x=map.spawn_x;g->z=map.spawn_z-60*(i+1);g->kind=types[preset];snprintf(g->label,sizeof g->label,"%c: %s",'A'+i,mission_goal_type(g->kind));}
  if(preset==1){ed.mission.object_count=2;for(int i=0;i<2;i++)ed.mission.objects[i]=(MissionObject){.kind=OBJ_HOSTAGE,.x=map.spawn_x+20*i,.z=map.spawn_z-100};ed.mission.goals[0].x=map.spawn_x;ed.mission.goals[0].z=map.spawn_z;}
  if(preset==2){ed.mission.object_count=1;ed.mission.objects[0]=(MissionObject){.kind=OBJ_TOWER,.x=map.spawn_x,.z=map.spawn_z-80};ed.mission.goals[0].z=map.spawn_z-80;ed.mission.goals[0].target=1;}
  if(preset==3){ed.mission.enemy_count=6;for(int i=0;i<6;i++)ed.mission.enemies[i]=(MissionEnemy){.x=map.spawn_x+(i%3-1)*25,.z=map.spawn_z-80-(i/3)*40,.yaw=PI,.face=i};}
  if(preset==4){ed.mission.object_count=3;for(int i=0;i<3;i++){MissionObject*d=&ed.mission.objects[i];*d=(MissionObject){.kind=i==1?OBJ_TRUCK:OBJ_PICKUP,.x=map.spawn_x+80+i*12,.z=map.spawn_z-100,.yaw=-PI/2,.speed=3,.route_count=1};d->route[0]=(Point){map.spawn_x-160,map.spawn_z-100};}}
  snprintf(ed.mission.description,sizeof ed.mission.description,"%s.",mission_goal_type(types[preset]));
  ed.selected=-1;ed.goal_index=0;ed.field=2;ed.history=0;ed.popup=0;ed.scene_dirty=1;
}

static void browse(void){
  if(ed.dirty && !ed.quit_armed){ed.quit_armed=1;snprintf(ed.status,sizeof ed.status,"UNGESPEICHERT. LADEN ERNEUT ANKLICKEN.");return;}
  char native[256];ff_native_path(native,sizeof native,"missions/index.txt");FILE*f=fopen(native,"rb");ed.file_count=0;if(!f)return;
  while(ed.file_count<MAX_MISSIONS && fgets(ed.files[ed.file_count],192,f)){char*p=ed.files[ed.file_count];p[strcspn(p,"\r\n")]=0;if(*p && *p!='#')ed.file_count++;}fclose(f);ed.browser=1;
}
static void save(void){
  if(strncmp(ed.path,"missions/",9) || strstr(ed.path,"..") || strlen(ed.path)<5 || strcmp(ed.path+strlen(ed.path)-4,".lua")){snprintf(ed.status,sizeof ed.status,"DATEI: missions/name.lua");return;}
  if(mission_save(ed.path,&ed.mission)){ed.dirty=0;snprintf(ed.mission.path,sizeof ed.mission.path,"%s",ed.path);snprintf(ed.status,sizeof ed.status,"GESPEICHERT");}else snprintf(ed.status,sizeof ed.status,"SPEICHERN FEHLGESCHLAGEN");
}
static void register_mission(void){
  if(ed.dirty){snprintf(ed.status,sizeof ed.status,"ZUERST SPEICHERN");return;}
  char native[256];ff_native_path(native,sizeof native,"missions/index.txt");FILE*f=fopen(native,"rb");char linebuf[192];int n=0;if(!f)return;
  while(fgets(linebuf,sizeof linebuf,f)){linebuf[strcspn(linebuf,"\r\n")]=0;if(!strcmp(linebuf,ed.path)){fclose(f);snprintf(ed.status,sizeof ed.status,"IN MISSIONSLISTE");return;}if(linebuf[0])n++;}fclose(f);
  if(n>=MAX_MISSIONS){snprintf(ed.status,sizeof ed.status,"MISSIONSLISTE VOLL");return;}
  f=fopen(native,"ab");if(!f)return;int bad=fprintf(f,"\n%s\n",ed.path)<0;if(fclose(f))bad=1;snprintf(ed.status,sizeof ed.status,"%s",bad?"SCHREIBFEHLER":"IN MISSIONSLISTE");
}
static void modal_row(int row,const char*s){int y=96+row*52;box(40,y,664,40,0xff35452f);text(52,y+15,s);}
static void modal_draw(void){
  box(20,40,704,680,0xff202b20);text(40,61,ed.popup==2?"NEUE MISSION / AUFTRAG WAEHLEN":"EIGENSCHAFTEN / LINKS -   RECHTS +");
  if(ed.popup==2){const char*names[]={"FLAGGEN SICHERN","GEISELN BEFREIEN","WACHTURM EROBERN","ALLE GEGNER ELIMINIEREN","KONVOI STOPPEN UND ZERSTOEREN"};for(int i=0;i<5;i++)modal_row(i,names[i]);modal_row(7,"ZURUECK");return;}
  char s[160];
  if(ed.kind==GOAL && ed.selected>=0 && ed.selected<ed.mission.goal_count){MissionGoal*g=&ed.mission.goals[ed.selected];
    snprintf(s,sizeof s,"ZIEL < %d / %d >",ed.selected+1,ed.mission.goal_count);modal_row(0,s);
    snprintf(s,sizeof s,"AKTION < %s >",mission_goal_type(g->kind));modal_row(1,s);
    snprintf(s,sizeof s,"TEXT: %.79s",g->label);modal_row(2,s);
    snprintf(s,sizeof s,"RADIUS < %.0f M > / 0: STANDARD",g->radius);modal_row(3,s);
    snprintf(s,sizeof s,"ZIELOBJEKT < %d > / 0: ALLE PASSENDEN OBJEKTE",g->target);modal_row(4,s);
    snprintf(s,sizeof s,"ANZAHL MISSIONSZIELE < %d >",ed.mission.goal_count);modal_row(5,s);
    modal_row(6,"DIESES ZIEL ENTFERNEN");
  }else if(ed.kind==OBJECT && ed.selected>=0){MissionObject*d=&ed.mission.objects[ed.selected];
    snprintf(s,sizeof s,"OBJEKT < %d / %d >",ed.selected+1,ed.mission.object_count);modal_row(0,s);
    snprintf(s,sizeof s,"TYP < %s >",mission_object_type(d->kind));modal_row(1,s);
    snprintf(s,sizeof s,"BLICKRICHTUNG < %.0f GRAD >",d->yaw*180/PI);modal_row(2,s);
    if(d->kind==OBJ_TRUCK || d->kind==OBJ_PICKUP){
    snprintf(s,sizeof s,"FAHRGESCHWINDIGKEIT < %.1f M/S >",d->speed);modal_row(3,s);
    snprintf(s,sizeof s,"FAHRROUTE AUF KARTE SETZEN / %d PUNKTE",d->route_count);modal_row(4,s);
    modal_row(5,"FAHRROUTE LOESCHEN");}
    modal_row(6,"OBJEKT ENTFERNEN");
  }else if(ed.kind==ENEMY && ed.selected>=0){MissionEnemy*e=&ed.mission.enemies[ed.selected];
    snprintf(s,sizeof s,"GEGNER < %d / %d >",ed.selected+1,ed.mission.enemy_count);modal_row(0,s);
    snprintf(s,sizeof s,"WAFFE < %s >",weapons[e->weapon].name);modal_row(1,s);
    snprintf(s,sizeof s,"AUSRUESTUNG < %d >",e->kit+1);modal_row(2,s);
    snprintf(s,sizeof s,"GESICHT < %d >",e->face+1);modal_row(3,s);
    snprintf(s,sizeof s,"HOEHE UEBER GELANDE < %.1f M >",e->height);modal_row(4,s);
    snprintf(s,sizeof s,"BLICKRICHTUNG < %.0f GRAD >",e->yaw*180/PI);modal_row(5,s);modal_row(6,"GEGNER ENTFERNEN");
  }
  modal_row(7,"ZURUECK");
}
static void modal_click(int x,int y){
  if(x<40 || x>704 || y<96 || y>=96+8*52)return;
  int row=(y-96)/52,delta=x<372?-1:1;
  if(row==7){ed.popup=0;ed.field=0;return;}
  if(ed.popup==2){if(row<5)new_mission(row);return;}
  if(ed.selected<0)return;
  if(row==6){erase();ed.popup=0;return;}
  if(ed.kind==GOAL){MissionGoal*g=&ed.mission.goals[ed.selected];
    if(row==0){ed.selected=(ed.selected+delta+ed.mission.goal_count)%ed.mission.goal_count;ed.goal_index=ed.selected;}
    if(row==1)goal_type(delta);
    if(row==2){ed.field=6;return;}
    if(row==3){remember();g->radius=clampf(g->radius+delta*2,0,200);}
    if(row==4){remember();g->target=(g->target+delta+ed.mission.object_count+1)%(ed.mission.object_count+1);}
    if(row==5){count_goals(delta);if(!ed.mission.goal_count)ed.popup=0;}
  }else if(ed.kind==OBJECT){MissionObject*d=&ed.mission.objects[ed.selected];
    if(row==0)ed.selected=(ed.selected+delta+ed.mission.object_count)%ed.mission.object_count;
    if(row==1){remember();d->kind=(d->kind+delta+OBJECT_TYPES)%OBJECT_TYPES;}
    if(row==2){remember();d->yaw+=delta*PI/12;}
    if((row==3 || row==4 || row==5) && d->kind!=OBJ_TRUCK && d->kind!=OBJ_PICKUP)return;
    if(row==3){remember();d->speed=clampf(d->speed+delta*.5f,0,20);}
    if(row==4){ed.tool=DRIVE;ed.popup=0;}
    if(row==5){remember();d->route_count=0;}
  }else if(ed.kind==ENEMY){MissionEnemy*e=&ed.mission.enemies[ed.selected];
    if(row==0)ed.selected=(ed.selected+delta+ed.mission.enemy_count)%ed.mission.enemy_count;
    if(row==1){remember();e->weapon=(e->weapon+delta+PRIMARY_COUNT)%PRIMARY_COUNT;}
    if(row==2){remember();e->kit=(e->kit+delta+KIT_COUNT)%KIT_COUNT;}
    if(row==3){remember();e->face=(e->face+delta+FACE_COUNT)%FACE_COUNT;}
    if(row==4){remember();e->height=clampf(e->height+delta*3,0,30);}
    if(row==5){remember();e->yaw+=delta*PI/12;}
  }
  ed.field=0;
}
static void draw(void){
  if(ed.scene_dirty){mission_scene_prepare(&ed.mission);ed.scene_dirty=0;}
  for(int y=0;y<768;y++)for(int x=0;x<panel;x++){
    Point p=world(x,y);uint32_t c=0xff162019;
    if(p.x>=0 && p.z>=0 && p.x<map.extent && p.z<map.extent){int i=cell_at(p.x,p.z);c=color32(map.color[i]);if(map.kind[i]==3)c=0xffb5aa87;}
    canvas.pixels[y*canvas.stride+x]=c;
  }
  /* Footprints use the same prepared geometry as the game. */
  for(unsigned i=0;i<map.building_count;i++){Building*b=&map.buildings[i];if(px(b->xmax)<0 || px(b->xmin)>=panel || py(b->zmax)<0 || py(b->zmin)>=768)continue;for(unsigned j=0;j<b->point_count;j++)line(b->points[j],b->points[(j+1)%b->point_count],BUILDING_STYLE(b)==BRIDGE?0xffd6d3bc:0xff6a6251);}
  for(int i=0;i<ed.mission.enemy_count;i++){MissionEnemy*e=&ed.mission.enemies[i];char s[12];snprintf(s,sizeof s,"G%d",i+1);mark(e->x,e->z,s,0xffef8975);line((Point){e->x,e->z},(Point){e->x+sinf(e->yaw)*18,e->z+cosf(e->yaw)*18},0xffef8975);}
  Point prev={ed.mission.spawn_x,ed.mission.spawn_z};
  for(int i=0;i<ed.mission.waypoint_count;i++){Point p=ed.mission.waypoints[i];line(prev,p,0xffdfc581);prev=p;char label[16];snprintf(label,sizeof label,"W%d",i+1);mark(p.x,p.z,label,0xffdfc581);}
  for(int i=0;i<ed.mission.goal_count;i++){MissionGoal*g=&ed.mission.goals[i];Point p={g->x,g->z};line(prev,p,0xffdfc581);prev=p;char label[2]={(char)('A'+i),0};mark(g->x,g->z,label,0xffffdf7b);}
  for(int i=0;i<ed.mission.object_count;i++){
    MissionObject*d=&ed.mission.objects[i];char label[20];snprintf(label,sizeof label,"O%d",i+1);mark(d->x,d->z,label,0xff9ec7dc);
    if(ed.kind==OBJECT && ed.selected==i){Point prev={d->x,d->z};for(int k=0;k<d->route_count;k++){line(prev,d->route[k],0xffb3dded);prev=d->route[k];snprintf(label,sizeof label,"F%d",k+1);mark(prev.x,prev.z,label,0xffb3dded);}}
  }
  mark(ed.mission.spawn_x,ed.mission.spawn_z,"START",0xff9fefab);

  Point*p=selected_point();if(p){int x=px(p->x),y=py(p->z);if(x>8 && x<panel-8){box(x-7,y-7,15,1,0xffffffff);box(x-7,y+7,15,1,0xffffffff);box(x-7,y-7,1,15,0xffffffff);box(x+7,y-7,1,15,0xffffffff);}}
  box(panel,0,280,768,0xff202b20);text(panel+12,12,"FRANKENFORCE MISSIONSEDITOR");
  const char*tools[]={"AUSWAHL / VERSCHIEBEN","SPIELERSTART","WEGPUNKT","GEGNER"};for(int i=0;i<4;i++)button(34+i*27,tools[i],ed.tool==i);
  char toolname[96];snprintf(toolname,sizeof toolname,"< ZIEL %d / %d >",ed.mission.goal_count?ed.goal_index+1:0,ed.mission.goal_count);button(142,toolname,ed.tool==GOAL);
  snprintf(toolname,sizeof toolname,"< %s >",mission_object_type(ed.object_kind));button(169,toolname,ed.tool==OBJECT);button(196,"FAHRROUTE SETZEN",ed.tool==DRIVE);
  button(230,"NEUE MISSION    /    LADEN",0);button(257,"SPEICHERN  [CTRL+S]",0);button(284,"IN MISSIONSLISTE AUFNEHMEN",0);
  const char*labels[]={"DATEI","NAME","BESCHREIBUNG","GEBIET","KARTE"};const char*values[]={ed.path,ed.mission.name,ed.mission.description,ed.mission.route,ed.mission.map_path};
  for(int i=0;i<5;i++){int y=319+i*37;text(panel+10,y,labels[i]);box(panel+8,y+12,264,21,ed.field==i+1?0xff536145:0xff303d2d);char s[44];snprintf(s,sizeof s,"%.43s",values[i]);text(panel+12,y+18,s);}
  if(ed.selected>=0 && ed.kind==ENEMY){MissionEnemy*e=&ed.mission.enemies[ed.selected];char s[96];snprintf(s,sizeof s,"GEGNER %d / EIGENSCHAFTEN",ed.selected+1);button(506,s,0);button(533,"BLICK -15         BLICK +15",0);snprintf(s,sizeof s,"WAFFE: %s",weapons[e->weapon].name);button(560,s,0);snprintf(s,sizeof s,"AUSRUESTUNG %d   GESICHT %d",e->kit+1,e->face+1);button(587,s,0);}
  if(ed.tool==GOAL || (ed.selected>=0 && ed.kind==GOAL)){
    char s[96];button(506,"ZIEL / EIGENSCHAFTEN",0);snprintf(s,sizeof s,"-  ZIELANZAHL %d  +",ed.mission.goal_count);button(533,s,0);
    if(ed.mission.goal_count){MissionGoal*g=&ed.mission.goals[ed.goal_index];snprintf(s,sizeof s,"%c: %s",'A'+ed.goal_index,mission_goal_type(g->kind));button(560,s,0);button(587,"TEXT / RADIUS / ZIELOBJEKT",0);}
  }
  if(ed.selected>=0 && ed.kind==OBJECT){MissionObject*d=&ed.mission.objects[ed.selected];char s[96];snprintf(s,sizeof s,"OBJEKT %d / EIGENSCHAFTEN",ed.selected+1);button(506,s,0);button(533,mission_object_type(d->kind),0);button(560,"BLICK -15         BLICK +15",0);button(587,"TEMPO / FAHRROUTE",0);}
  button(621,"AUSWAHL ENTFERNEN [ENTF]",0);button(648,"RUECKGAENGIG [CTRL+Z]",0);
  text(panel+10,685,"MAUSRAD: ZOOM / MITTE: KARTE");text(panel+10,698,"RECHTSKLICK: AUSWAHL");text(panel+10,711,"PFEILTASTEN: KARTE VERSCHIEBEN");text(panel+10,732,ed.dirty?"* UNGESPEICHERT":"GESPEICHERT");
  box(0,744,panel,24,0xff202b20);text(10,752,ed.status);
  if(ed.browser){box(20,40,panel-40,680,0xff202b20);text(36,56,"MISSION LADEN / ESC: ZURUECK");for(int i=0;i<ed.file_count;i++){int x=36+(i/16)*350,y=84+(i%16)*36;box(x,y,330,28,0xff3d5137);text(x+8,y+10,ed.files[i]);}}

  if(ed.popup)modal_draw();
}
static int click(int x,int y){
  if(ed.popup){modal_click(x,y);return 0;}
  if(ed.browser){if(x>=36 && x<736 && y>=84){int i=(x-36)/350*16+(y-84)/36;if(i<ed.file_count){snprintf(ed.path,sizeof ed.path,"%s",ed.files[i]);load();ed.browser=0;ed.quit_armed=0;}}return 0;}
  if(x<panel){place(world(x,y));ed.field=0;return 0;}
  if(y>=34 && y<223){int tool=(y-34)/27;
    if(tool==GOAL){ed.tool=GOAL;ed.kind=GOAL;if(ed.mission.goal_count){int delta=x<panel+75?-1:x>panel+200?1:0;ed.goal_index=(ed.goal_index+delta+ed.mission.goal_count)%ed.mission.goal_count;ed.selected=ed.goal_index;}else ed.selected=-1;}
    else if(tool==OBJECT){ed.tool=OBJECT;if(x<panel+75 || x>panel+200)ed.object_kind=(ed.object_kind+(x<panel+75?-1:1)+OBJECT_TYPES)%OBJECT_TYPES;}
    else if(tool==DRIVE){if(ed.kind==OBJECT && ed.selected>=0 && (ed.mission.objects[ed.selected].kind==OBJ_TRUCK || ed.mission.objects[ed.selected].kind==OBJ_PICKUP))ed.tool=DRIVE;else snprintf(ed.status,sizeof ed.status,"FAHRZEUG MIT RECHTSKLICK AUSWAEHLEN");}
    else ed.tool=tool;
    ed.field=0;return 0;
  }
  if(y>=230 && y<254){if(x<panel+140)ed.popup=2;else browse();return 0;}if(y>=257 && y<281){save();return 0;}if(y>=284 && y<308){register_mission();return 0;}
  if(y>=319 && y<504){ed.field=(y-319)/37+1;return 0;}
  if(ed.selected>=0 && ed.kind==ENEMY){MissionEnemy*e=&ed.mission.enemies[ed.selected];if(y>=533 && y<557){remember();e->yaw+=x<panel+140?-PI/12:PI/12;}if(y>=560 && y<584){remember();e->weapon=(e->weapon+1)%PRIMARY_COUNT;}if(y>=587 && y<611){remember();if(x<panel+140)e->kit=(e->kit+1)%KIT_COUNT;else e->face=(e->face+1)%FACE_COUNT;}}
  if(y>=506 && y<530 && ed.selected>=0){ed.popup=1;return 0;}
  if((ed.tool==GOAL || ed.kind==GOAL) && y>=533 && y<557){count_goals(x<panel+140?-1:1);return 0;}
  if(ed.kind==GOAL && ed.selected>=0){if(y>=560 && y<584)goal_type(1);if(y>=587 && y<611)ed.popup=1;}
  if(ed.kind==OBJECT && ed.selected>=0){MissionObject*d=&ed.mission.objects[ed.selected];
    if(y>=533 && y<557){remember();d->kind=(d->kind+1)%OBJECT_TYPES;}
    if(y>=560 && y<584){remember();d->yaw+=(x<panel+140?-1:1)*PI/12;}
    if(y>=587 && y<611)ed.popup=1;
  }

  if(y>=621 && y<645)erase();
  if(y>=648 && y<672)undo();
  return 0;
}
int main(int argc,char**argv){
  const char *path="missions/funkstille.lua",*map_path="data/sector-01.dcm.gz";int self=0;
  for(int i=1;i<argc;i++){if(!strcmp(argv[i],"--self-test"))self=1;else if(!strcmp(argv[i],"--map") && i+1<argc)map_path=argv[++i];else if(!strcmp(argv[i],"--mission") && i+1<argc)path=argv[++i];else {fprintf(stderr,"frankenforce-editor [--mission missions/name.lua] [--map data/name.dcm.gz]\n");return 2;}}
  if(SDL_Init(SDL_INIT_TIMER | (self?0:SDL_INIT_VIDEO))<0){fprintf(stderr,"SDL: %s\n",SDL_GetError());return 1;}
  if(!map_load(map_path) || !mission_read(path,&ed.mission)){SDL_Quit();return 1;}
  snprintf(ed.path,sizeof ed.path,"%s",path);ed.cx=ed.mission.spawn_x;ed.cz=ed.mission.spawn_z;ed.scale=2;ed.selected=-1;ed.scene_dirty=1;
  if(self){int n=ed.mission.enemy_count;ed.tool=ENEMY;place((Point){2000,2000});if(ed.mission.enemy_count!=n+1)return 1;erase();if(ed.mission.enemy_count!=n)return 1;undo();if(ed.mission.enemy_count!=n+1)return 1;ed.tool=WAYPOINT;place((Point){2100,2100});ed.tool=START;place((Point){1900,1950});if(!mission_save("/tmp/frankenforce-editor-test.lua",&ed.mission))return 1;Mission m;if(!mission_read("/tmp/frankenforce-editor-test.lua",&m) || m.spawn_x!=1900 || m.enemy_count!=n+1 || m.waypoint_count!=ed.mission.waypoint_count)return 1;remove("/tmp/frankenforce-editor-test.lua");ed.mission.goal_count=0;ed.mission.object_count=1;ed.kind=OBJECT;ed.selected=0;click(870,154);if(ed.selected!=-1)return 1;map_free();SDL_Quit();puts("EDITOR PASS: placement, deletion, undo, Lua save/load");return 0;}
  FFWindow*w=ff_create_window("Frankenforce Missionseditor",1024,768);if(!w){fprintf(stderr,"Fenster: %s\n",SDL_GetError());map_free();SDL_Quit();return 1;}
  SDL_Surface*s=SDL_CreateRGBSurface(SDL_SWSURFACE,1024,768,32,0xff0000,0xff00,0xff,0);if(!s)return 1;
  canvas=(View){.w=1024,.h=768,.stride=s->pitch/4,.ui_scale=1,.pixels=s->pixels};
  ff_start_text();int run=1,drag=0,lastx=0,lasty=0,refresh=1,window_w=1024,window_h=768;
  while(run){FFEvent e;while(ff_poll_event(&e)){
    refresh=1;ff_window_size(w,&window_w,&window_h);
    if(e.type==FF_MOUSEBUTTONDOWN){e.data.button.x=e.data.button.x*1024/window_w;e.data.button.y=e.data.button.y*768/window_h;}
    if(e.type==FF_MOUSEMOTION){e.data.motion.x=e.data.motion.x*1024/window_w;e.data.motion.y=e.data.motion.y*768/window_h;}

    if(e.type==FF_QUIT){if(!ed.dirty || ed.quit_armed)run=0;else {ed.quit_armed=1;snprintf(ed.status,sizeof ed.status,"UNGESPEICHERT. ERNEUT SCHLIESSEN ZUM BEENDEN.");}}
    if(e.type==FF_MOUSEBUTTONDOWN){int x=e.data.button.x,y=e.data.button.y;if(e.data.button.button==SDL_BUTTON_LEFT){click(x,y);if(x<panel && ed.tool==SELECT && selected_point()){remember();drag=1;}}if(e.data.button.button==SDL_BUTTON_RIGHT && x<panel){ed.tool=SELECT;choose(world(x,y));}lastx=x;lasty=y;}
    if(e.type==FF_MOUSEWHEEL){int x,y;SDL_GetMouseState(&x,&y);x=x*1024/window_w;y=y*768/window_h;Point anchor=world(x,y);ed.scale=clampf(ed.scale*(e.data.wheel.y>0?.8f:1.25f),.2f,16);Point after=world(x,y);ed.cx+=anchor.x-after.x;ed.cz+=anchor.z-after.z;}
    if(e.type==FF_MOUSEMOTION){int x=e.data.motion.x,y=e.data.motion.y;unsigned buttons=SDL_GetMouseState(NULL,NULL);if(buttons&SDL_BUTTON(SDL_BUTTON_MIDDLE)){ed.cx-=(x-lastx)*ed.scale;ed.cz-=(y-lasty)*ed.scale;}if(drag && (buttons&SDL_BUTTON(SDL_BUTTON_LEFT)) && x<panel){Point*p=selected_point();if(p){Point q=world(x,y);q.x=clampf(q.x,1,map.extent-1);q.z=clampf(q.z,1,map.extent-1);move_selected(q);}}if(!(buttons&SDL_BUTTON(SDL_BUTTON_LEFT)))drag=0;lastx=x;lasty=y;}
    if(e.type==FF_KEYDOWN){int k=e.data.key.keysym.sym,ctrl=e.data.key.keysym.mod&KMOD_CTRL;
      if(ctrl && k==SDLK_s)save();else if(ctrl && k==SDLK_z)undo();else if(k==SDLK_ESCAPE){if(ed.field)ed.field=0;else if(ed.popup)ed.popup=0;else if(ed.browser)ed.browser=0;else if(!ed.dirty || ed.quit_armed)run=0;else {ed.quit_armed=1;snprintf(ed.status,sizeof ed.status,"UNGESPEICHERT. ESC ZUM BEENDEN.");}}
      else if(k==SDLK_RETURN){if(ed.field==1)load();else if(ed.field==5){if(!map_replace(ed.mission.map_path))snprintf(ed.status,sizeof ed.status,"KARTE NICHT GELADEN");}ed.field=0;}else if(ed.field && ctrl && k==SDLK_a){size_t cap;char*p=field(&cap);if(p){remember();p[0]=0;}}else if(ed.field && k==SDLK_BACKSPACE){size_t cap;char*p=field(&cap);if(p && *p){remember();p[strlen(p)-1]=0;}}
      else if(!ed.field){if(k==SDLK_p && ed.selected>=0)ed.popup=1;if(k==SDLK_DELETE)erase();if(k==SDLK_UP)ed.cz-=40*ed.scale;if(k==SDLK_DOWN)ed.cz+=40*ed.scale;if(k==SDLK_LEFT)ed.cx-=40*ed.scale;if(k==SDLK_RIGHT)ed.cx+=40*ed.scale;}
    }
    if(e.type==FF_TEXTINPUT && ed.field){size_t cap;char*p=field(&cap);const char*t=e.data.text.text;if(p && strlen(p)+strlen(t)<cap){remember();strcat(p,t);}}
  }
  int ww,wh;ff_window_size(w,&ww,&wh);if(ww!=window_w || wh!=window_h){window_w=ww;window_h=wh;refresh=1;}
  if(refresh){draw();SDL_Rect dst={0,0,(Uint16)window_w,(Uint16)window_h};ff_blit_scaled(s,ff_window_surface(w),&dst);ff_update_window(w);refresh=0;}SDL_Delay(20);
  }
  SDL_FreeSurface(s);ff_destroy_window(w);map_free();SDL_Quit();return 0;
}

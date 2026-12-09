#include "game.h"
#include "../vendor/lua/lua.h"
#include "../vendor/lua/lstate.h"
#include "../vendor/lua/lualib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <zlib.h>

Mission missions[MAX_MISSIONS];
int mission_count;
static lua_State *states[MAX_MISSIONS];
static Mission *reading;
static int goal_count;
static char last_error[256];
static float tick_dt;
static int executing;
static void runtime(lua_State *L){if(!executing)lua_error(L,"runtime function outside on_tick");}
static int error_message(lua_State *L) {
  const char *s=lua_tostring(L,1);snprintf(last_error,sizeof last_error,"%s",s?s:"Lua error");return 0;
}
static float number(lua_State *L,int i) {
  double n=lua_tonumber(L,i);
  if(!lua_isnumber(L,i) || !isfinite(n) || fabs(n)>1000000)lua_error(L,"invalid number");
  return (float)n;
}
static int integer(lua_State *L,int i,int lo,int hi) {
  float n=number(L,i);if(n<lo || n>hi || n!=(int)n)lua_error(L,"invalid index");return (int)n;
}
static void string(lua_State *L,int i,char *s,size_t size) {
  const char *v=lua_tostring(L,i);
  if(!v || lua_strlen(L,i)>=size || strlen(v)!=lua_strlen(L,i))lua_error(L,"invalid text");
  strcpy(s,v);
}
static int meta(lua_State *L) {
  string(L,1,reading->name,sizeof reading->name);string(L,2,reading->description,sizeof reading->description);
  string(L,3,reading->route,sizeof reading->route);string(L,4,reading->map_path,sizeof reading->map_path);
  if(strstr(reading->map_path,"..") || reading->map_path[0]=='/' || strchr(reading->map_path,':'))lua_error(L,"invalid map path");
  return 0;
}
static int start(lua_State *L){reading->spawn_x=number(L,1);reading->spawn_z=number(L,2);return 0;}
static int enemy(lua_State *L){
  if(reading->enemy_count==BOTS)lua_error(L,"enemy limit");
  MissionEnemy *e=&reading->enemies[reading->enemy_count++];
  e->x=number(L,1);e->z=number(L,2);e->yaw=number(L,3);
  e->weapon=integer(L,4,0,PRIMARY_COUNT-1);e->kit=integer(L,5,0,KIT_COUNT-1);e->face=integer(L,6,0,FACE_COUNT-1);return 0;
}
static int goal(lua_State *L){
  if(goal_count==OBJECTIVES)lua_error(L,"objective limit");
  MissionGoal *g=&reading->goals[goal_count++];g->x=number(L,1);g->z=number(L,2);g->kind=integer(L,3,0,3);
  string(L,4,g->label,sizeof g->label);return 0;
}
static int waypoint(lua_State *L){if(reading->waypoint_count==32)lua_error(L,"waypoint limit");reading->waypoints[reading->waypoint_count++]=(Point){number(L,1),number(L,2)};return 0;}
static int ferry_lock(lua_State *L){reading->ferry_goal=integer(L,1,1,OBJECTIVES)-1;return 0;}
static int done(lua_State *L){runtime(L);int k=integer(L,1,1,OBJECTIVES)-1;if(game.objectives[k].done)lua_pushnumber(L,1);else lua_pushnil(L);return 1;}
static int complete(lua_State *L){runtime(L);game.objectives[integer(L,1,1,OBJECTIVES)-1].done=1;return 0;}
static int near(lua_State *L){runtime(L);int k=integer(L,1,1,OBJECTIVES)-1;float r=number(L,2);int yes=0;
  for(int i=0;i<PLAYERS;i++){Actor*a=&game.actors[i];if(a->active && a->hp>0 && hypotf(a->x-game.objectives[k].x,a->z-game.objectives[k].z)<r)yes=1;}
  if(yes)lua_pushnumber(L,1);else lua_pushnil(L);return 1;
}
static int alive(lua_State *L){runtime(L);int first=integer(L,1,1,BOTS)-1,last=integer(L,2,1,BOTS)-1,n=0;for(int i=first;i<=last;i++)if(game.actors[PLAYERS+i].active && game.actors[PLAYERS+i].hp>0)n++;lua_pushnumber(L,n);return 1;}
static int secure(lua_State *L){runtime(L);int k=integer(L,1,1,OBJECTIVES)-1;Objective *o=&game.objectives[k];int using=0;
  for(int i=0;i<PLAYERS;i++){Actor*a=&game.actors[i];if(a->active && a->hp>0 && (a->input.buttons&INTERACT) && hypotf(a->x-o->x,a->z-o->z)<12)using=1;}
  o->progress=using?o->progress+tick_dt:fmaxf(0,o->progress-tick_dt*.3f);if(o->progress>=5)o->done=1;return 0;
}
static int arrived(lua_State *L){runtime(L);int yes=0;for(int i=0;i<PLAYERS;i++){Actor*a=&game.actors[i];Objective*o=&game.objectives[2];if(a->active && a->hp>0 && game.ferry_position>.98f && (game.ferry_passengers&(1u<<i)) && hypotf(a->x-o->x,a->z-o->z)<14)yes=1;}if(yes)lua_pushnumber(L,1);else lua_pushnil(L);return 1;}
static int update_goal(lua_State *L){
  runtime(L);int k=integer(L,1,1,OBJECTIVES)-1;Objective*o=&game.objectives[k];
  const MissionGoal*g=&missions[game.mission].goals[k];
  if(o->done)return 0;
  if(g->kind==0)return secure(L);
  if(g->kind==2){
    if(k && !game.objectives[k-1].done)return 0;
    for(int i=PLAYERS;i<ACTORS;i++){Actor*a=&game.actors[i];if(a->active && a->hp>0 && hypotf(a->x-o->x,a->z-o->z)<65)return 0;}
    return secure(L);
  }
  for(int i=0;i<PLAYERS;i++){
    Actor*a=&game.actors[i];if(!a->active || a->hp<=0)continue;
    if(g->kind==1 && hypotf(a->x-o->x,a->z-o->z)<32)o->done=1;
    if(g->kind==3 && (!k || game.objectives[k-1].done) && game.ferry_position>.98f && (game.ferry_passengers&(1u<<i)) && hypotf(a->x-o->x,a->z-o->z)<14)o->done=1;
  }
  return 0;
}
static void global(lua_State *L,const char *name,float value){lua_pushnumber(L,value);lua_setglobal(L,name);}
static lua_State *load(const char *path,Mission *out){
  char native[256],buffer[65537];ff_native_path(native,sizeof native,path);FILE*f=fopen(native,"rb");if(!f)return NULL;
  size_t n=fread(buffer,1,sizeof buffer,f);int bad=ferror(f);fclose(f);if(bad || n==sizeof buffer || !n || (unsigned char)buffer[0]==27)return NULL;
  memset(out,0,sizeof *out);out->ferry_goal=-1;snprintf(out->path,sizeof out->path,"%s",path);
  out->hash=(uint32_t)crc32(0,(const unsigned char*)buffer,(uInt)n);
  lua_State *L=lua_open(256);if(!L)return NULL;L->ff_budget=200000;reading=out;goal_count=0;last_error[0]=0;
  lua_mathlibopen(L);
  lua_register(L,LUA_ERRORMESSAGE,error_message);
  lua_register(L,"mission",meta);lua_register(L,"start",start);lua_register(L,"enemy",enemy);lua_register(L,"goal",goal);lua_register(L,"waypoint",waypoint);lua_register(L,"ferry_lock",ferry_lock);
  lua_register(L,"update_goal",update_goal);lua_register(L,"done",done);lua_register(L,"complete",complete);lua_register(L,"near",near);lua_register(L,"alive",alive);lua_register(L,"secure",secure);lua_register(L,"arrived",arrived);
  global(L,"map_spawn_x",map.spawn_x);global(L,"map_spawn_z",map.spawn_z);
  for(int i=0;i<4;i++){char key[24];snprintf(key,sizeof key,"ferry_%d",i+1);global(L,key,map.ferry_route[i]);}
  int status=lua_dobuffer(L,buffer,n,path);
  lua_getglobal(L,"on_tick");int has_tick=lua_isfunction(L,-1);lua_pop(L,1);
  if(status || !has_tick || goal_count!=OBJECTIVES || !out->name[0] || !out->map_path[0]){
    fprintf(stderr,"Mission %s: %s\n",path,last_error[0]?last_error:"invalid mission");lua_close(L);return NULL;
  }
  /* Declarations are closed before runtime callbacks can mutate their storage. */
  const char *decl[]={"mission","start","enemy","goal","waypoint","ferry_lock"};for(unsigned i=0;i<sizeof decl/sizeof *decl;i++){lua_pushnil(L);lua_setglobal(L,decl[i]);}
  return L;
}
bool mission_read(const char *path,Mission *out){lua_State*L=load(path,out);if(!L)return false;lua_close(L);return true;}
bool missions_load(const char *path){
  char native[256],line[192];ff_native_path(native,sizeof native,path);FILE*f=fopen(native,"rb");
  if(!f){fprintf(stderr,"Mission list missing: %s\n",path);return false;}
  Mission *next=calloc(MAX_MISSIONS,sizeof *next);lua_State *next_states[MAX_MISSIONS]={0};int count=0;
  if(!next){fclose(f);return false;}
  while(fgets(line,sizeof line,f)){
    if(!strchr(line,'\n') && !feof(f)){int c=fgetc(f);if(c!='\n' && c!=EOF)goto failure;}
    line[strcspn(line,"\r\n")]=0;if(!line[0] || line[0]=='#')continue;
    if(count==MAX_MISSIONS || strstr(line,"..") || strncmp(line,"missions/",9))goto failure;
    next_states[count]=load(line,&next[count]);if(!next_states[count])goto failure;count++;
  }
  if(ferror(f) || !count)goto failure;
  fclose(f);
  for(int i=0;i<MAX_MISSIONS;i++){if(states[i])lua_close(states[i]);states[i]=next_states[i];}
  memcpy(missions,next,(size_t)count*sizeof *next);mission_count=count;free(next);return true;
failure:
  fclose(f);for(int i=0;i<MAX_MISSIONS;i++)if(next_states[i])lua_close(next_states[i]);free(next);return false;
}
uint32_t missions_hash(void){uint32_t hash=0;for(int i=0;i<mission_count;i++)hash=hash*16777619u^missions[i].hash;return hash;}
void mission_tick(float dt){
  if(game.mission<0 || game.mission>=mission_count)return;
  lua_State*L=states[game.mission];if(!L)return;tick_dt=dt;L->ff_budget=20000;
  global(L,"time",game.time);global(L,"dt",dt);lua_getglobal(L,"on_tick");
  if(lua_isfunction(L,-1)){executing=1;if(lua_call(L,0,0)){fprintf(stderr,"Mission: %s\n",last_error);lua_pushnil(L);lua_setglobal(L,"on_tick");}executing=0;}else lua_pop(L,1);
  game.won=1;for(int k=0;k<OBJECTIVES;k++)if(!game.objectives[k].done)game.won=0;
}
static void quote(FILE*f,const char*s){fputc('"',f);for(;*s;s++){if(*s=='"' || *s=='\\')fputc('\\',f);if(*s=='\n')fputs("\\n",f);else if(*s=='\r')fputs("\\r",f);else fputc(*s,f);}fputc('"',f);}
void mission_restart(int index){
  if(index<0 || index>=mission_count)return;
  Mission fresh;lua_State*L=load(missions[index].path,&fresh);
  if(L){if(states[index])lua_close(states[index]);states[index]=L;missions[index]=fresh;}
}
bool mission_save(const char *path,const Mission*m){
  const char *marker="-- LOGIC\n";char previous[65537],native[256],tmp[272];size_t n=0;
  char source[256];ff_native_path(source,sizeof source,m->path[0]?m->path:path);
  ff_native_path(native,sizeof native,path);FILE*f=m->path[0]?fopen(source,"rb"):NULL;if(f){n=fread(previous,1,sizeof previous-1,f);int bad=ferror(f);fclose(f);if(bad || n==sizeof previous-1)return false;}previous[n]=0;
  char*logic=strstr(previous,marker);size_t marker_size=strlen(marker);
  if(!logic){marker="-- LOGIC\r\n";marker_size=strlen(marker);logic=strstr(previous,marker);}
  if(n && !logic)return false;
  if(logic)logic+=marker_size;
  snprintf(tmp,sizeof tmp,"%s.tmp",native);f=fopen(tmp,"wb");if(!f)return false;
  fputs("mission(",f);quote(f,m->name);fputs(", ",f);quote(f,m->description);fputs(", ",f);quote(f,m->route);fputs(", ",f);quote(f,m->map_path);fputs(")\n",f);
  fprintf(f,"start(%.9g, %.9g)\n",m->spawn_x,m->spawn_z);
  if(m->ferry_goal>=0)fprintf(f,"ferry_lock(%d)\n",m->ferry_goal+1);
  for(int i=0;i<m->waypoint_count;i++)fprintf(f,"waypoint(%.9g, %.9g)\n",m->waypoints[i].x,m->waypoints[i].z);
  for(int i=0;i<OBJECTIVES;i++){const MissionGoal*g=&m->goals[i];fprintf(f,"goal(%.9g, %.9g, %d, ",g->x,g->z,g->kind);quote(f,g->label);fputs(")\n",f);}
  for(int i=0;i<m->enemy_count;i++){const MissionEnemy*e=&m->enemies[i];fprintf(f,"enemy(%.9g, %.9g, %.9g, %d, %d, %d)\n",e->x,e->z,e->yaw,e->weapon,e->kit,e->face);}
  fputs("\n-- LOGIC\n",f);if(logic)fputs(logic,f);else fputs("function on_tick()\n  for i=1,3 do\n    if not done(i) then update_goal(i) end\n  end\nend\n",f);
  int bad=ferror(f);if(fclose(f))bad=1;if(bad){remove(tmp);return false;}
  /* Validate the complete replacement before touching the destination. */
  Mission check;if(!mission_read(tmp,&check)){remove(tmp);return false;}
  if(ff_replace_file(tmp,native))return true;
  remove(tmp);return false;
}

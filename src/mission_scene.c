#include "game.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

typedef struct { float x,y,z,w,h,d;uint32_t color;int object;unsigned building;int shape;float tilt; } Part;
static Part parts[SCENE_PARTS];
static unsigned part_count;
static unsigned first_part[MISSION_OBJECTS],end_part[MISSION_OBJECTS];
static ObjectState previous[MISSION_OBJECTS];
static const Mission *definition;
static bool held[PLAYERS];
static bool vehicle_kind(int kind);
static const char *goal_names[]={"FLAGGE SICHERN","POSITION ERREICHEN","POSTEN EROBERN","FAEHRANKUNFT","GEISELN BEFREIEN","WACHTURM EROBERN","ALLE GEGNER ELIMINIEREN","FAHRZEUGE ZERSTOEREN"};
static const char *object_names[]={"WACHTURM / DREI ETAGEN","MILITAER-LKW","PICKUP","MUNITIONSKISTE","BETONSPERRE","SANDSACKMAUER","STACHELDRAHTZAUN","GEISEL","TRANSPORTKISTEN","PANZERSPERRE"};
const char *mission_goal_type(int kind){return kind>=0 && kind<GOAL_TYPES?goal_names[kind]:"ZIEL";}
const char *mission_object_type(int kind){return kind>=0 && kind<OBJECT_TYPES?object_names[kind]:"OBJEKT";}
void mission_scene_clear(void){
  if(map.scene_heads){
    for(unsigned i=map.scene_base;i<map.building_count;i++){
      Building*b=&map.buildings[i];free(b->points);free(b->faces);
      map.memory_bytes-=4*sizeof(Point)+32*sizeof(Face);
    }
    map.building_count=map.scene_base;world_scene_reindex();
  }
  part_count=0;definition=NULL;
}
static void cube(int object,float x,float y,float z,float w,float h,float d,uint32_t color){
  if(part_count>=SCENE_PARTS)return;
  Part*p=&parts[part_count++];*p=(Part){.x=x,.y=y,.z=z,.w=w,.h=h,.d=d,.color=color,.object=object,.building=map.building_count++};
  Building*b=&map.buildings[p->building];memset(b,0,sizeof *b);
  b->points=calloc(4,sizeof(Point));b->faces=calloc(32,sizeof(Face));
  if(!b->points || !b->faces){fprintf(stderr,"Mission geometry allocation failed\n");exit(1);}
  b->variant=MISSION_MESH<<16;b->half=.5f;b->point_count=4;b->face_count=12;
  map.memory_bytes+=4*sizeof(Point)+32*sizeof(Face);
}
static void wheel(int id,float x,float y,float z,float w,float diameter,uint32_t color){cube(id,x,y,z,w,diameter,diameter,color);parts[part_count-1].shape=1;}
static void slanted_beam(int id,float tilt){cube(id,0,.92f,0,.22f,2.4f,.22f,0xff555d50);parts[part_count-1].tilt=tilt;}
static void tower(int id){
  uint32_t wood=0xff746b4b,steel=0xff4a5043,deck=0xff85806a;
  for(int x=-1;x<=1;x+=2)for(int z=-1;z<=1;z+=2)cube(id,x*2.88f,5.75f,z*2.88f,.24f,11.5f,.24f,wood);
  for(int level=0;level<3;level++){
    float stair_x=(level-1)*2.2f,base=level*3.f;
    for(int step=0;step<16;step++){
      float height=(step+1)*.1875f;
      float z=level==1?2.25f-step*.3f:-2.25f+step*.3f;
      cube(id,stair_x,base+height*.5f,z,1.08f,height,.30f,deck);
    }
    float floor=base+3,left=stair_x-.52f,right=stair_x+.52f;
    if(left>-3)cube(id,(-3+left)*.5f,floor-.09f,0,left+3,.18f,6,deck);
    if(right<3)cube(id,(right+3)*.5f,floor-.09f,0,3-right,.18f,6,deck);
    cube(id,stair_x,floor-.09f,level==1?-2.65f:2.65f,1.08f,.18f,.7f,deck);
    for(int side=-1;side<=1;side+=2){
      cube(id,side*3,floor+.65f,0,.12f,.14f,6,steel);
      cube(id,0,floor+.65f,side*3,6,.14f,.12f,steel);
    }
  }
  cube(id,0,11.55f,0,6.6f,.22f,6.6f,wood);
  for(int side=-1;side<=1;side+=2){
    cube(id,side*3,9.45f,0,.13f,.9f,6,wood);
    cube(id,0,9.45f,side*3,6,.9f,.13f,wood);
  }
}
static void vehicle(int id,bool truck){
  float length=truck?7.2f:5.1f,width=truck?2.55f:2.05f;
  uint32_t paint=truck?0xff64704b:0xff7c7960,rubber=0xff242725,glass=0xff526b70;
  cube(id,0,.72f,0,width-.15f,.28f,length,0xff343b30);
  cube(id,0,1.05f,0,width,.55f,length-.2f,paint);
  float cab=truck?2.2f:.55f;
  cube(id,0,1.85f,cab,width-.14f,1.1f,truck?1.95f:1.75f,paint);
  cube(id,0,2.4f,cab,width+.04f,.13f,truck?2.05f:1.85f,paint);
  cube(id,0,1.9f,cab+(truck?.99f:.89f),width-.35f,.62f,.035f,glass);
  cube(id,0,1.12f,length*.5f-.35f,width,.28f,.6f,paint);
  cube(id,0,.8f,length*.5f+.02f,width+.12f,.17f,.18f,0xff34382f);
  cube(id,0,.8f,-length*.5f-.02f,width+.12f,.17f,.18f,0xff34382f);
  for(int side=-1;side<=1;side+=2){
    cube(id,side*(width*.5f-.06f),1.9f,cab,.035f,.6f,truck?1.5f:1.2f,glass);
    cube(id,side*(width*.5f+.11f),1.91f,cab+.65f,.2f,.25f,.2f,0xff34382f);
    cube(id,side*(width*.5f-.28f),1.12f,length*.5f-.02f,.35f,.22f,.035f,0xffe6dcb1);
    cube(id,side*(width*.5f-.2f),1.0f,-length*.5f,.22f,.17f,.035f,0xff983d2c);
    for(int axle=0;axle<(truck?3:2);axle++){
      float z=axle==0?length*.31f:axle==1?-length*.28f:-length*.06f;
      wheel(id,side*width*.49f,.52f,z,.31f,1.04f,rubber);
      wheel(id,side*(width*.49f+.16f),.52f,z,.035f,.48f,0xff6a705e);
    }
    cube(id,side*(width*.5f-.08f),1.48f,truck?-.65f:-1.25f,.16f,.48f,truck?4.4f:2.3f,paint);
  }
  cube(id,0,1.48f,-length*.5f+.12f,width,.48f,.16f,paint);
  if(truck){
    cube(id,0,2.03f,-.65f,width-.1f,1.15f,4.35f,0xff74775a);
    cube(id,0,2.67f,-.65f,width-.18f,.18f,4.35f,0xff7e8061);
    for(int i=0;i<5;i++)for(int side=-1;side<=1;side+=2)cube(id,side*(width*.5f-.02f),2.02f,-2.5f+i*.85f,.045f,1.18f,.065f,0xff4b5240);
  }else{
    cube(id,0,1.18f,-1.25f,1.65f,.12f,2.05f,0xff535943);
    cube(id,0,1.48f,-.2f,width,.48f,.12f,paint);
  }
}
static void model(int id,int kind){
  switch(kind){
  case OBJ_TOWER:tower(id);break;
  case OBJ_TRUCK:vehicle(id,true);break;
  case OBJ_PICKUP:vehicle(id,false);break;
  case OBJ_AMMO:
    cube(id,0,.36f,0,1.2f,.72f,.72f,0xff626b43);cube(id,0,.76f,0,1.25f,.1f,.77f,0xff798158);
    for(int s=-1;s<=1;s+=2){cube(id,s*.4f,.42f,0,.05f,.83f,.8f,0xff313c2b);cube(id,s*.635f,.4f,0,.1f,.22f,.35f,0xff343d2c);}break;
  case OBJ_BARRIER:
    cube(id,0,.24f,0,4,.48f,.9f,0xff999b8b);cube(id,0,.8f,0,4,.68f,.42f,0xffa4a493);
    for(int i=-2;i<=2;i++)cube(id,i*.75f,.91f,.23f,.22f,.3f,.03f,0xffd0c28e);
    break;
  case OBJ_SANDBAGS:
    for(int row=0;row<4;row++)for(int i=0;i<6;i++)cube(id,(i-2.5f)*.65f+(row%2)*.17f,.15f+row*.27f,0,.64f,.29f,.62f,(row+i)%3?0xff9f956b:0xffb0a378);
    break;
  case OBJ_WIRE:
    for(int post=-1;post<=1;post++)cube(id,post*2.5f,.85f,0,.09f,1.7f,.09f,0xff636a60);
    for(int h=0;h<5;h++)cube(id,0,.3f+h*.3f,0,5,.027f,.035f,0xff90948b);
    for(int i=0;i<25;i++)cube(id,-2.4f+i*.2f,1.55f+(i%2)*.12f,(i%3-1)*.08f,.055f,.19f,.17f,0xff8a8e83);
    break;
  case OBJ_CRATE:
    cube(id,0,.6f,0,1.5f,1.2f,1.2f,0xff8b7954);
    for(int side=-1;side<=1;side+=2)for(int i=-1;i<=1;i++)cube(id,side*.77f,.6f,i*.43f,.04f,1.23f,.07f,0xff655c42);
    break;
  case OBJ_TANKTRAP:
    slanted_beam(id,PI/4);slanted_beam(id,-PI/4);cube(id,0,.92f,0,.22f,.22f,2.4f,0xff555d50);break;
  default:break;
  }
}
static void position_part(const Part*p){
  const ObjectState*s=&game.objects[p->object];Building*b=&map.buildings[p->building];
  float cs=cosf(s->yaw),sn=sinf(s->yaw),w=p->w*.5f,d=p->d*.5f,h=p->h*.5f;
  bool dead=s->hp<=0;int kind=definition->objects[p->object].kind;
  bool hidden=dead && kind!=OBJ_TRUCK && kind!=OBJ_PICKUP;
  b->point_count=hidden?0:4;b->face_count=hidden?0:p->shape?28:12;if(hidden)return;
  float center_x=s->x+p->x*cs+p->z*sn,center_z=s->z-p->x*sn+p->z*cs;
  float middle=s->y+p->y,ct=cosf(p->tilt),st=sinf(p->tilt),vertical=fabsf(w*st)+fabsf(h*ct),horizontal=fabsf(w*ct)+fabsf(h*st);b->base=middle-vertical;b->eaves=middle+vertical;b->rise=0;b->ux=cs;b->uz=-sn;
  b->cx=center_x;b->cz=center_z;b->radius=hypotf(horizontal,d);b->xmin=b->zmin=1e9f;b->xmax=b->zmax=-1e9f;
  b->color=dead?0xff383a32:p->color;
  Vertex v[8];
  for(int i=0;i<8;i++){
    float lx=(i&1)?w:-w,lz=(i&2)?d:-d,ly=(i&4)?h:-h;
    float rx=lx*ct-ly*st,ry=lx*st+ly*ct;
    v[i]=(Vertex){center_x+rx*cs+lz*sn,middle+ry,center_z-rx*sn+lz*cs,0,0};
    if(i<4){b->points[i]=(Point){v[i].x,v[i].z};b->xmin=fminf(b->xmin,v[i].x);b->xmax=fmaxf(b->xmax,v[i].x);b->zmin=fminf(b->zmin,v[i].z);b->zmax=fmaxf(b->zmax,v[i].z);}
  }
  /* Box faces have outward winding; footprint order follows the perimeter. */
  b->points[2]=(Point){v[3].x,v[3].z};b->points[3]=(Point){v[2].x,v[2].z};
  for(int i=0;i<4;i++){float lx=(i==1 || i==2)?horizontal:-horizontal,lz=i>=2?d:-d;b->points[i]=(Point){center_x+lx*cs+lz*sn,center_z-lx*sn+lz*cs};}
  b->xmin=b->zmin=1e9f;b->xmax=b->zmax=-1e9f;
  for(int i=0;i<4;i++){b->xmin=fminf(b->xmin,b->points[i].x);b->xmax=fmaxf(b->xmax,b->points[i].x);b->zmin=fminf(b->zmin,b->points[i].z);b->zmax=fmaxf(b->zmax,b->points[i].z);}
  if(p->shape){
    Vertex ring[16];for(int side=0;side<2;side++)for(int k=0;k<8;k++){float angle=k*PI/4,lx=side?w:-w,lz=cosf(angle)*d;ring[side*8+k]=(Vertex){center_x+lx*cs+lz*sn,middle+sinf(angle)*h,center_z-lx*sn+lz*cs,0,0};}
    int count=0;
    for(int k=0;k<8;k++){int next=(k+1)%8;Face*f=&b->faces[count++];f->v[0]=ring[k];f->v[1]=ring[next];f->v[2]=ring[8+next];f=&b->faces[count++];f->v[0]=ring[k];f->v[1]=ring[8+next];f->v[2]=ring[8+k];}
    for(int side=0;side<2;side++)for(int k=1;k<7;k++){Face*f=&b->faces[count++];f->v[0]=ring[side*8];f->v[1]=ring[side*8+k];f->v[2]=ring[side*8+k+1];}
    for(int k=0;k<count;k++){Face*f=&b->faces[k];world_face_normal(f);float x=0,y=0,z=0;for(int j=0;j<3;j++){x+=f->v[j].x-center_x;y+=f->v[j].y-middle;z+=f->v[j].z-center_z;}if(x*f->nx+y*f->ny+z*f->nz<0){Vertex tmp=f->v[1];f->v[1]=f->v[2];f->v[2]=tmp;world_face_normal(f);}f->material=0x01000000u|(b->color&0xffffffu);}
    return;
  }
  static const int triangles[12][3]={{0,1,3},{0,3,2},{4,6,7},{4,7,5},{0,4,5},{0,5,1},{2,3,7},{2,7,6},{0,2,6},{0,6,4},{1,5,7},{1,7,3}};
  for(int i=0;i<12;i++){Face*f=&b->faces[i];for(int j=0;j<3;j++){f->v[j]=v[triangles[i][j]];f->v[j].u=(j==1)?p->w:0;f->v[j].v=j==2?p->h:0;}f->material=0x01000000u|(b->color&0xffffffu);world_face_normal(f);}
}
void mission_scene_prepare(const Mission*m){
  mission_scene_clear();definition=m;game.object_count=m->object_count;memset(held,0,sizeof held);
  memset(game.objects,0,sizeof game.objects);
  if(!m->object_count)return;
  if(!world_scene_reserve((unsigned)m->object_count*85)){game.failed=3;return;}
  for(int i=0;i<m->object_count;i++){
    const MissionObject*d=&m->objects[i];ObjectState*s=&game.objects[i];
    *s=(ObjectState){.x=d->x,.z=d->z,.y=ground_at(d->x,d->z),.yaw=d->yaw,.hp=d->kind==OBJ_TRUCK?350:d->kind==OBJ_PICKUP?220:d->kind==OBJ_HOSTAGE?100:d->kind==OBJ_AMMO?80:100000,.follow=-1,.uses=3};
    if(vehicle_kind(d->kind))s->y=support_at(d->x,d->z,s->y+30);
    if(d->kind==OBJ_HOSTAGE){free_spot(&s->x,&s->z);s->y=ground_at(s->x,s->z);}
    first_part[i]=part_count;model(i,d->kind);end_part[i]=part_count;
  }
  memset(previous,0xff,sizeof previous);mission_scene_sync();
}
void mission_scene_begin(void){mission_scene_prepare(&missions[game.mission]);}
void mission_scene_sync(void){
  if(!definition || !game.object_count || !map.scene_heads)return;
  bool changed=false;
  for(int i=0;i<game.object_count;i++)if(memcmp(&previous[i],&game.objects[i],sizeof(ObjectState))){
    for(unsigned j=first_part[i];j<end_part[i];j++)position_part(&parts[j]);
    previous[i]=game.objects[i];changed=true;
  }
  if(changed && !world_scene_reindex())game.failed=3;
}
int mission_object_at(float x,float z,float radius){
  int hit=-1;float best=radius;
  for(int i=0;i<game.object_count;i++){float d=hypotf(x-game.objects[i].x,z-game.objects[i].z);if(d<best){best=d;hit=i;}}
  return hit;
}
static bool vehicle_kind(int kind){return kind==OBJ_TRUCK || kind==OBJ_PICKUP;}
void mission_object_damage(int id,float amount){
  if(id<0 || id>=game.object_count || !definition)return;
  int kind=definition->objects[id].kind;if(!vehicle_kind(kind) && kind!=OBJ_HOSTAGE && kind!=OBJ_AMMO)return;
  ObjectState*s=&game.objects[id];if(s->hp<=0)return;s->hp=fmaxf(0,s->hp-amount);
  if(s->hp<=0 && kind==OBJ_HOSTAGE && !game.won)game.failed=1;
  if(s->hp<=0 && vehicle_kind(kind)){
    uint32_t serial=++game.blast_serial;game.blasts[serial%SMOKES]=(Blast){s->x,s->y+.8f,s->z,0,serial,0};
  }
  mission_scene_sync();
}
void mission_object_blast(float x,float y,float z,float amount){
  for(int i=0;i<game.object_count;i++){
    ObjectState*s=&game.objects[i];float d=hypotf(hypotf(s->x-x,s->z-z),s->y+.8f-y);
    if(d<9)mission_object_damage(i,amount*(1-d/10));
  }
}
int mission_object_ray(float x,float y,float z,float dx,float dy,float dz,float*distance){
  int hit=-1;if(!definition)return hit;
  for(int i=0;i<game.object_count;i++){
    const ObjectState*s=&game.objects[i];int kind=definition->objects[i].kind;if(s->hp<=0 || (!vehicle_kind(kind) && kind!=OBJ_AMMO && kind!=OBJ_HOSTAGE))continue;
    float sn=sinf(s->yaw),cs=cosf(s->yaw),ox=(x-s->x)*cs-(z-s->z)*sn,oz=(x-s->x)*sn+(z-s->z)*cs;
    float vx=dx*cs-dz*sn,vz=dx*sn+dz*cs;
    float hw=kind==OBJ_HOSTAGE?.3f:kind==OBJ_AMMO?.65f:kind==OBJ_TRUCK?1.3f:1.08f;
    float hd=kind==OBJ_HOSTAGE?.25f:kind==OBJ_AMMO?.4f:kind==OBJ_TRUCK?3.7f:2.6f;
    float height=kind==OBJ_HOSTAGE?1.8f:kind==OBJ_AMMO?.85f:2.75f;
    float origin[3]={ox,y-s->y,oz},dir[3]={vx,dy,vz},lo[3]={-hw,0,-hd},hi[3]={hw,height,hd};float enter=0,exit=*distance;
    for(int axis=0;axis<3;axis++){
      if(fabsf(dir[axis])<1e-8f){if(origin[axis]<lo[axis] || origin[axis]>hi[axis]){exit=-1;break;}}
      else {float a=(lo[axis]-origin[axis])/dir[axis],b=(hi[axis]-origin[axis])/dir[axis];if(a>b){float t=a;a=b;b=t;}enter=fmaxf(enter,a);exit=fminf(exit,b);}
    }
    if(enter<=exit && exit>=0 && enter<*distance){*distance=fmaxf(.001f,enter);hit=i;}
  }
  return hit;
}
static bool vehicle_blocked(int id,float x,float z,float y){
  if(x<5 || z<5 || x>=map.extent-5 || z>=map.extent-5)return true;
  if(!map.building_heads)return false;
  int cell=(int)(z/32)*map.block_n+(int)(x/32);
  for(int32_t ref=map.building_heads[cell];ref>=0;ref=map.building_refs[ref].next){
    unsigned index=map.building_refs[ref].building;
    if(map.scene_heads && index>=map.scene_base && index-map.scene_base<part_count && parts[index-map.scene_base].object==id)continue;
    const Building*b=&map.buildings[index];
    if(building_blocks(b,x,z,y,2.6f))return true;
  }
  return false;
}
void mission_scene_step(float dt){
  if(!definition)return;
  bool pressed[PLAYERS];for(int i=0;i<PLAYERS;i++)pressed[i]=(game.actors[i].input.buttons&INTERACT) && !held[i];
  for(int i=0;i<game.object_count;i++){
    const MissionObject*d=&definition->objects[i];ObjectState*s=&game.objects[i];if(s->hp<=0)continue;
    if(vehicle_kind(d->kind) && d->speed>0 && d->route_count && !(s->state&OBJECT_ESCAPED)){
      Point p=d->route[s->route];float vx=p.x-s->x,vz=p.z-s->z,dist=hypotf(vx,vz),step=fminf(dist,d->speed*dt);
      bool blocked=false;
      for(int player=0;player<PLAYERS;player++){Actor*a=&game.actors[player];if(a->active && a->hp>0 && hypotf(a->x-s->x,a->z-s->z)<6)blocked=true;}
      if(dist>.01f){
        float fx=vx/dist,fz=vz/dist,front=d->kind==OBJ_TRUCK?4.1f:3.f;
        for(int edge=-1;edge<=1;edge++)if(vehicle_blocked(i,s->x+fx*front-fz*edge*.85f,s->z+fz*front+fx*edge*.85f,s->y))blocked=true;
        if(!blocked){s->x+=fx*step;s->z+=fz*step;s->yaw=atan2f(vx,vz);s->y=support_at(s->x,s->z,s->y+.35f);}
      }
      if(dist<.5f){s->route++;if(s->route>=d->route_count){s->route=d->route_count-1;s->state|=OBJECT_ESCAPED;}}
    }
    if(d->kind==OBJ_HOSTAGE && s->state!=HOSTAGE_SAFE){
      for(int player=0;player<PLAYERS;player++){Actor*a=&game.actors[player];if(a->active && a->hp>0 && (a->input.buttons&INTERACT) && hypotf(a->x-s->x,a->z-s->z)<3 && visible(a->x,actor_eye(a),a->z,s->x,s->y+1.3f,s->z)){s->state=HOSTAGE_FOLLOW;s->follow=player;}}
      if(s->state==HOSTAGE_FOLLOW && s->follow>=0){Actor*a=&game.actors[s->follow];float vx=a->x-s->x,vz=a->z-s->z,dist=hypotf(vx,vz);
        if(a->active && a->hp>0 && dist>2 && dist<80){float step=fminf(dist-2,2.8f*dt),x=s->x+vx/dist*step,z=s->z+vz/dist*step;
          if(actor_can_place(x,s->z,s->y,1.7f))s->x=x;
          if(actor_can_place(s->x,z,s->y,1.7f))s->z=z;
          s->yaw=atan2f(vx,vz);s->y=support_at(s->x,s->z,s->y);s->stride=fmodf(s->stride+step/1.35f,1);
        }
      }
    }
    if(d->kind==OBJ_AMMO && s->uses>0){
      for(int player=0;player<PLAYERS;player++){Actor*a=&game.actors[player];if(!a->active || a->hp<=0 || !pressed[player] || hypotf(a->x-s->x,a->z-s->z)>=2.5f)continue;
        int weapon=a->primary,magazines=(a->kit==3?2:1)*weapons[weapon].magazines+(a->secondary==2)+(a->utility==2);
        int full=weapons[weapon].magazine*magazines;
        if(a->reserve[0]<full){a->reserve[0]=full;s->uses--;a->interact_held=true;break;}
      }
    }
    if(d->kind==OBJ_WIRE)for(int player=0;player<PLAYERS;player++){
      Actor*a=&game.actors[player];float sn=sinf(s->yaw),cs=cosf(s->yaw),vx=a->x-s->x,vz=a->z-s->z;
      if(a->active && a->hp>0 && fabsf(vx*cs-vz*sn)<2.8f && fabsf(vx*sn+vz*cs)<.65f && a->y-1.75f<s->y+1.7f)a->hp=fmaxf(0,a->hp-8*dt);
    }
  }
  for(int i=0;i<PLAYERS;i++)held[i]=(game.actors[i].input.buttons&INTERACT)!=0;
  mission_scene_sync();
}
bool mission_goal_update(int k,float dt){
  if(k<0 || k>=game.goal_count)return false;
  Objective*o=&game.objectives[k];const MissionGoal*g=&missions[game.mission].goals[k];
  if(o->done)return true;
  bool using=false,clear=true;float radius=g->radius>0?g->radius:12;
  if(g->kind==GOAL_ELIMINATE){
    clear=missions[game.mission].enemy_count>0;
    for(int i=PLAYERS;i<ACTORS;i++)if(game.actors[i].active && game.actors[i].hp>0)clear=false;
    o->done=clear;return o->done;
  }
  if(g->kind==GOAL_DESTROY){
    int targets=0,dead=0;
    for(int i=0;i<game.object_count;i++)if(g->target?i==g->target-1:vehicle_kind(missions[game.mission].objects[i].kind)){
      targets++;if(game.objects[i].hp<=0)dead++;
      if(game.objects[i].state&OBJECT_ESCAPED)game.failed=2;
    }
    o->progress=(float)dead;o->done=targets>0 && dead==targets;return o->done;
  }
  if(g->kind==GOAL_RESCUE){
    int targets=0,safe=0;
    for(int i=0;i<game.object_count;i++)if(missions[game.mission].objects[i].kind==OBJ_HOSTAGE && (!g->target || i==g->target-1)){
      targets++;ObjectState*s=&game.objects[i];if(s->hp<=0)game.failed=1;
      if(s->state==HOSTAGE_FOLLOW && hypotf(s->x-o->x,s->z-o->z)<radius)s->state=HOSTAGE_SAFE;
      if(s->state==HOSTAGE_SAFE)safe++;
    }
    o->progress=(float)safe;o->done=targets>0 && safe==targets;return o->done;
  }
  if(g->kind==GOAL_CLEAR || g->kind==GOAL_TOWER){
    for(int i=PLAYERS;i<ACTORS;i++){Actor*a=&game.actors[i];if(a->active && a->hp>0 && hypotf(a->x-o->x,a->z-o->z)<65)clear=false;}
    if(g->kind==GOAL_CLEAR && k && !game.objectives[k-1].done)clear=false;
  }
  int tower=-1;if(g->kind==GOAL_TOWER){
    if(g->target>0 && g->target<=game.object_count && missions[game.mission].objects[g->target-1].kind==OBJ_TOWER)tower=g->target-1;
    else for(int i=0;i<game.object_count;i++)if(missions[game.mission].objects[i].kind==OBJ_TOWER && hypotf(game.objects[i].x-o->x,game.objects[i].z-o->z)<12){tower=i;break;}
    if(tower<0)return false;
  }
  for(int player=0;player<PLAYERS;player++){
    Actor*a=&game.actors[player];if(!a->active || a->hp<=0)continue;
    float distance=hypotf(a->x-o->x,a->z-o->z);
    if(g->kind==GOAL_REACH && distance<(g->radius>0?radius:32))o->done=1;
    if(g->kind==GOAL_FERRY && (!k || game.objectives[k-1].done) && game.ferry_position>.98f && (game.ferry_passengers&(1u<<player)) && distance<14)o->done=1;
    bool in_tower=tower<0 || (a->y-1.75f>game.objects[tower].y+8.8f && hypotf(a->x-game.objects[tower].x,a->z-game.objects[tower].z)<4.2f);
    if((a->input.buttons&INTERACT) && distance<radius && clear && in_tower)using=true;
  }
  if(g->kind==GOAL_CAPTURE || g->kind==GOAL_CLEAR || g->kind==GOAL_TOWER){o->progress=using?o->progress+dt:fmaxf(0,o->progress-dt*.3f);if(o->progress>=5)o->done=1;}
  return o->done;
}

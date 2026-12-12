#ifndef FRANKENFORCE_GAME_H
#define FRANKENFORCE_GAME_H
#include "video.h"
#include "platform.h"
#include <stdbool.h>
#include <stddef.h>
#include "types.h"
#define PI 3.14159265358979323846f
#define PLAYERS 16
#define BOTS 15
#define ACTORS (PLAYERS + BOTS)
#define MAX_OBJECTIVES 16
#define OBJECTIVES game.goal_count
#define MISSION_OBJECTS 48
#define OBJECT_ROUTES 16
#define SCENE_PARTS 4096
#define SCENE_REFS 20000
#define PORT 26770
#define PROTOCOL 12
#define FACE_COUNT 16
#define IMPACTS 64
#define TRACERS 32
#define MAX_BUILDINGS 24000
#define MAX_MISSIONS 32
#define MISSION_COUNT mission_count
#define PRIMARY_COUNT 4
#define WEAPON_COUNT 8
#define PROJECTILES 256
#define SMOKES 8
#define KIT_COUNT 4
#define STEP (1.0f / 60.0f)
#define RGB(r, g, b)                                                           \
  (0xff000000u | ((uint32_t)(r) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(b))
typedef struct {
  float x, z, size;
  uint32_t variant;
} Tree;
typedef struct {
  float x, z;
} Point;
typedef struct {
  float x, y, z, u, v;
} Vertex;
typedef struct {
  Vertex v[3];
  uint32_t material;
  float nx, ny, nz, plane, shade;
} Face;
/* Semantic profiles stored in the upper 16 bits of the map variant. */
enum { HOUSE, BARN, GARAGE, CHURCH, WALL, ASPHALT, GRAVEL, PAVING, TIMBER, TOWER, PROP, VEHICLE, BRIDGE, FERRY, INTERIOR, RAIL, MISSION_MESH };
#define SURVEYED_GEOMETRY 0x8000u
#define BUILDING_STYLE(b) ((b)->variant >> 16)
static inline bool ground_surface(unsigned style) {
  return style == ASPHALT || style == GRAVEL || style == PAVING || style == RAIL;
}
typedef struct {
  float base, eaves, rise, ux, uz, middle, half;
  uint32_t color, variant, point_count, face_count;
  Point *points;
  Face *faces;
  float xmin, zmin, xmax, zmax, cx, cz, radius;
} Building;
typedef struct {
  uint32_t building;
  int32_t next;
} BuildingRef;
typedef struct {
  uint16_t *height, *color;
  int n, shift;
} TerrainMip;
typedef struct {
  uint32_t first, count;
  float low, high;
  bool garden,mature;
} ForestPatch;
typedef struct {
  char path[192];
  int n;
  float cell, extent, spawn_x, spawn_z;
  double west, north, lat, lon;
  uint16_t *ground, *color;
  uint8_t *kind;
  Tree *trees;
  float *tree_ground;
  ForestPatch *forest;
  uint32_t tree_count, hash;
  Building *buildings;
  uint32_t building_count;
  int32_t *building_heads;
  BuildingRef *building_refs;
  float *block_max;
  int block_n, mip_count;
  TerrainMip mips[8];
  float ferry_route[7];
  int ferry_building;
  uint32_t scene_base, base_refs, building_capacity, ref_capacity;
  int32_t *scene_heads;
  size_t memory_bytes;
} Map;
static inline uint32_t color32(uint16_t c) {
  uint32_t r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
  return 0xff000000u | ((r << 3 | r >> 2) << 16) | ((g << 2 | g >> 4) << 8) |
         (b << 3 | b >> 2);
}
enum { GOAL_CAPTURE,GOAL_REACH,GOAL_CLEAR,GOAL_FERRY,GOAL_RESCUE,GOAL_TOWER,GOAL_ELIMINATE,GOAL_DESTROY,GOAL_TYPES };
enum { OBJ_TOWER,OBJ_TRUCK,OBJ_PICKUP,OBJ_AMMO,OBJ_BARRIER,OBJ_SANDBAGS,OBJ_WIRE,OBJ_HOSTAGE,OBJ_CRATE,OBJ_TANKTRAP,OBJECT_TYPES };
enum { HOSTAGE_BOUND,HOSTAGE_FOLLOW,HOSTAGE_SAFE,OBJECT_ESCAPED=4 };
typedef struct { float x,z,yaw; int weapon,kit,face; float height; } MissionEnemy;
typedef struct { float x,z; int kind; char label[80]; int target; float radius; } MissionGoal;
typedef struct {
  float x,z,yaw,speed;int kind,route_count;
  Point route[OBJECT_ROUTES];
} MissionObject;
typedef struct { float x,y,z,yaw,hp,stride; int state,route,follow,uses; } ObjectState;
typedef struct {
  char name[64], description[256], route[96], map_path[192], path[192];
  float spawn_x,spawn_z;
  MissionGoal goals[MAX_OBJECTIVES];
  MissionEnemy enemies[BOTS];
  MissionObject objects[MISSION_OBJECTS];
  Point waypoints[32];
  int goal_count,enemy_count,waypoint_count,object_count,ferry_goal;
  uint32_t hash;
} Mission;
const char *mission_goal_type(int kind);
const char *mission_object_type(int kind);
void mission_scene_begin(void);
void mission_scene_prepare(const Mission *mission);
void mission_scene_clear(void);
void mission_scene_sync(void);
void mission_scene_step(float dt);
bool mission_goal_update(int goal,float dt);
int mission_object_at(float x,float z,float radius);
int mission_object_ray(float x,float y,float z,float dx,float dy,float dz,float *distance);
void mission_object_damage(int object,float damage);
void mission_object_blast(float x,float y,float z,float damage);
void world_face_normal(Face *face);
bool world_scene_reserve(unsigned count);
bool world_scene_reindex(void);
bool actor_can_place(float x,float z,float feet,float height);
bool building_blocks(const Building *b,float x,float z,float feet,float height);
extern int mission_count;
bool missions_load(const char *index_path);
bool mission_read(const char *path,Mission *out);
bool mission_save(const char *path,const Mission *m);
void mission_tick(float dt);
void mission_restart(int index);
uint32_t missions_hash(void);
typedef struct {
  const char *name, *description;
  int magazine;
  float interval, damage, range, reload, velocity, hearing;
  int magazines;
} Weapon;
typedef struct {
  const char *name, *description;
  float health, speed, regen;
} Kit;
extern Mission missions[MAX_MISSIONS];
extern const Weapon weapons[WEAPON_COUNT];
extern const Kit kits[KIT_COUNT];
void mission_points(int mission,float *x,float *z,Point goals[MAX_OBJECTIVES]);
const char *mission_action(int mission,int goal);
int mission_next(void);
typedef struct {
  float yaw, pitch, forward, strafe;
  uint32_t buttons;
} Input;
enum { W_RIFLE,W_SNIPER,W_SMG,W_HEAVY,W_PISTOL,W_FRAG,W_SMOKE,W_KNIFE };
enum { SLOT_PRIMARY,SLOT_SECONDARY,SLOT_UTILITY,SLOT_KNIFE };
enum { FIRE = 1, SPRINT = 2, JUMP = 4, INTERACT = 8, RELOAD = 16, CROUCH = 32, PRONE = 64, SELECT_SLOT=128, SLOT_SHIFT=8 };
typedef struct {
  float x, z, y, yaw, pitch, vy, hp, cooldown, reload, respawn, flash, hit;
  float speed, goal_x, goal_z, patrol_wait;
  float stride, aim, shot_anim;
  bool aiming;
  unsigned patrol_point;
  float awareness, memory, known_x, known_z, known_y, sense_wait, noise, noise_radius;
  float voice_wait, investigate_delay, alert_time, death_time;
  int wounds, face, water_state, stance;
  bool interact_held;
  int target, alert_state, voice;
  unsigned voice_serial;
  bool enemy_visible;
  int active, ammo, kills, weapon, kit;
  int primary, secondary, utility, slot, loaded[4], reserve[4];
  bool inventory_ready;
  float recover;
  Input input;
} Actor;
enum { POSE_IDLE, POSE_WALK, POSE_AIM_WALK=9, POSE_RAISE=17,
       POSE_AIM=20, POSE_FIRE=21, POSE_HIT=23, POSE_DIE=26, POSE_SWIM=34, POSE_CROUCH=42, POSE_PRONE=51, SOLDIER_FRAMES=60 };
enum { STAND, KNEEL, LIE };
float actor_eye(const Actor *a);
float actor_height(const Actor *a);
void ferry_place(float position);
enum { WATER_DRY, WATER_WADE, WATER_SWIM };
enum { GUARD, SUSPICIOUS, SEARCHING, ENGAGED };
unsigned actor_view_direction(const Actor *a,float x,float z);
unsigned actor_visual_frame(const Actor *a);
void game_animate(float dt);
typedef struct {
  float x, z, progress;
  int done;
} Objective;
enum { HIT_NONE, HIT_HEAD, HIT_TORSO, HIT_ARM, HIT_LEG };
typedef struct { float x,y,z,nx,ny,nz; uint32_t serial; float age; } Impact;
typedef struct { float x,y,z,tx,ty,tz,age; uint32_t serial; float speed,duration; int kind; } Tracer;
typedef struct { float x,y,z,vx,vy,vz,age,travel; uint32_t serial; int owner,kind,active; } Projectile;
typedef struct { float x,y,z,age; uint32_t serial; int smoke; } Blast;
typedef struct {
  Actor actors[ACTORS];
  Impact impacts[IMPACTS];
  uint32_t impact_serial, tracer_serial;
  Tracer tracers[TRACERS];
  Projectile projectiles[PROJECTILES];
  Blast blasts[SMOKES];
  uint32_t blast_serial;
  uint32_t ferry_passengers;
  Objective objectives[MAX_OBJECTIVES];
  ObjectState objects[MISSION_OBJECTS];
  int goal_count,object_count,failed;
  float ferry_position, ferry_target;
  float time;
  uint32_t tick, round, round_tick;
  int won, mission;
  float spawn_x, spawn_z;
} Game;
typedef struct Net Net;
typedef struct {
  int w, h, stride, ui_scale;
  uint32_t *pixels;
  float *sprite_cover;
  int cover_w, cover_h;
  float *depth; /* reciprocal forward depth; 0 is sky */
  SDL_Surface *surface;
  uint32_t *minimap;
  float draw_distance, focal, zoom;
  int sample_count;
  bool hide_hud;
  unsigned render_calls;
  double terrain_ms, building_ms, sprite_ms, ui_ms;
  struct {
    float distance, scale, inverse;
    uint8_t lod;
  } samples[2048];
} View;
extern Map map;
extern Game game;
static inline float clampf(float x, float lo, float hi) {
  return x < lo ? lo : x > hi ? hi : x;
}
uint64_t game_ticks(void);
float ground_at(float x, float z);
enum { FOOT_GRASS, FOOT_STONE, FOOT_GRAVEL, FOOT_LEAVES, FOOT_WATER, FOOT_SURFACES };
int footstep_surface(float x,float z);
float top_at(float x, float z);
float support_at(float x,float z,float feet);
int water_state_at(float x,float z,float feet);
bool solid_at(float x,float y,float z);
const Building *building_at(float x, float z, float *height);
int cell_at(float x, float z);
bool map_load(const char *path);
bool map_replace(const char *path);
void map_free(void);
void game_init(void);
void game_init_mission(int mission);
void game_restart(void);
void actor_spawn(int id);
void game_step(float dt);
void combat_shoot(int id);
void combat_advance(float dt);
void inventory_init(Actor *a);
void inventory_select(Actor *a,int slot);
int inventory_weapon(const Actor *a,int slot);
int inventory_reserve(const Actor *a);
bool weapon_scoped(int weapon);
float weapon_zoom(int weapon,int level);
float vegetation_visibility(float x,float y,float z,float tx,float ty,float tz);
int actor_hit_zone(const Actor *a,float x,float y,float z,float dx,float dy,float dz,float *distance);
void net_face(Net *net,int face);
void net_equipment(Net *net,int secondary,int utility);
bool visible(float x, float y, float z, float tx, float ty, float tz);
void free_spot(float *x, float *z);
Net *net_server(int port);
Net *net_client(const char *host, int port);
void net_close(Net *net);
void net_loadout(Net *net, int weapon, int kit, int face);
void net_poll(Net *net, Input input);
void net_tick(Net *net, float dt);
int net_id(Net *net);
int net_peers(Net *net);
const char *net_status(Net *net);
bool net_connected(Net *net);
bool net_finished(Net *net);
int net_self_test(void);
bool view_init(View *v, int w, int h);
void view_free(View *v);
void view_map_refresh(View *v);
void view_distance(View *v, float distance);
void view_zoom(View *v, float zoom);
void render(View *v, int player, float yaw, float pitch, bool tactical,
            bool help, const char *status, float fps);
void text_draw(View *v, int x, int y, const char *s, uint32_t color, int scale);
void save_ppm(View *v, const char *path);
#endif

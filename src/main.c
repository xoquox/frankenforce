#include "game.h"
#include "visuals.h"
#include "audio.h"
#include "menu.h"
#include <math.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static volatile sig_atomic_t running = 1;
static bool map_override;
static void stop(int sig) {
  (void)sig;
  running = 0;
}
static void usage(void) {
  puts("Frankenforce - CPU Software First-Person\n"
       "  ./frankenforce                     Hauptmenue\n"
       "  ./frankenforce --host               Spielen und LAN hosten\n"
       "  ./frankenforce --connect IP         LAN beitreten\n"
       "  ./frankenforce --server             Server ohne Fenster\n"
       "  --port 26770 --map data/sector-01.dcm.gz --no-audio\n"
       "  --headless --seconds N --autopilot --report DATEI\n"
       "  --frames N --screenshot DATEI.ppm --overview --self-test\n"
       "  --menu --quickstart --mission N --weapon 0|1|2|3 --kit 0|1|2|3\n"
       "  --zoom 2|4|8|12 (Waffe 1), 8|16|24|32|48 (Waffe 3) --north-view\n"
       "  --profile low|balanced|high (Standard: balanced)\n"
       "  --resolution 640x480|800x600|960x540|1280x720|1920x1080\n"
       "WASD, Maus/Pfeile, Shift, Leertaste, LMB, RMB/Z Zielfernrohr, "
       "1-4 Waffen, Mausrad Waffen/Zoom, R, E, M, F1, F5, F11, ESC\n"
       "SDL 1.2 Software-Surface / reine CPU-Pixel; kein OpenGL, kein "
       "GPU-Renderer.");
}
#define CHECK(x)                                                               \
  do {                                                                         \
    if (!(x)) {                                                                \
      fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #x);             \
      return 1;                                                                \
    }                                                                          \
  } while (0)
static int scope_self_test(void);
static int self_test(void) {
  CHECK(scope_self_test() == 0);
  CHECK(menu_self_test() == 0);
  game_init();
  actor_spawn(0);
  CHECK(net_self_test() == 0);
  CHECK(audio_self_test() == 0);
  Actor *a = &game.actors[0];
  CHECK(map.kind[cell_at(a->x, a->z)] != 5);
  CHECK(fabsf(a->y - ground_at(a->x, a->z) - 1.75f) < .01f);
  // Authoritative movement and speed bound, on actual loaded terrain.
  float x = a->x, z = a->z;
  a->input = (Input){.yaw = 0, .forward = 1};
  for (int i = 0; i < 60; i++)
    game_step(STEP);
  CHECK(hypotf(a->x - x, a->z - z) <= 4.3f);
  CHECK(a->hp > 0);
  // A held interaction captures a real objective and propagates completion.
  for (int k = 0; k < OBJECTIVES; k++) {
    Objective *o = &game.objectives[k];
    a->x = o->x;
    a->z = o->z;
    a->y = ground_at(a->x, a->z) + 1.75f;
    a->hp = 100;
    a->input = (Input){.buttons = INTERACT};
    for (int j = PLAYERS; j < ACTORS; j++)
      game.actors[j].active = 0;
    for (int i = 0; i < 310; i++)
      game_step(STEP);
    CHECK(o->done);
  }
  CHECK(game.won);
  // Hitscan, ammo accounting, terrain occlusion, death, reload and respawn.
  game_init();
  actor_spawn(0);
  a = &game.actors[0];
  for (int i = PLAYERS; i < ACTORS; i++)
    game.actors[i].active = 0;
  Actor *b = &game.actors[PLAYERS];
  *b = *a;
  b->active = 1;
  b->x = a->x;
  b->z = a->z + 3;
  b->hp = 100;
  b->y = a->y;
  b->cooldown = 10;
  CHECK(visible(a->x, a->y, a->z, b->x, b->y - .5f, b->z));
  a->input = (Input){.yaw = 0, .pitch = atan2f(-.75f, 3), .buttons = FIRE};
  game_step(STEP);
  CHECK(a->ammo == 29);
  CHECK(b->hp < 100);
  for (int i = 0; i < 40; i++) {
    game_step(STEP);
  }
  CHECK(b->hp == 0);
  CHECK(a->kills == 1);
  a->input.buttons = RELOAD;
  game_step(STEP);
  a->input.buttons = 0;
  for (int i = 0; i < 120; i++)
    game_step(STEP);
  CHECK(a->ammo == 30);
  a->hp = 0;
  a->respawn = .01f;
  game_step(STEP);
  CHECK(a->hp == 100);
  // Find a house wall and assert line-of-sight cannot pass through it.
  int building = -1;
  for (int i = 0; i < map.n * map.n; i++)
    if (map.kind[i] == 5) {
      building = i;
      break;
    }
  CHECK(building >= 0);
  float bx = (building % map.n + .5f) * map.cell,
        bz = (building / map.n + .5f) * map.cell,
        by = map.ground[building] * .01f + 1;
  CHECK(!visible(bx - 5, by, bz, bx + 5, by, bz));
  View view;
  CHECK(view_init(&view, 640, 360));
  render(&view, 0, PI, 0, false, false, "TEST", 60);
  size_t drawn = 0;
  for (int i = 0; i < view.w * view.h; i++)
    drawn += view.depth[i] > 0;
  CHECK(drawn > 20000);
  view_free(&view);
  Game previous = game;
  game_init_mission(2);
  game.actors[0].weapon = 1;
  game.actors[0].kit = 1;
  actor_spawn(0);
  CHECK(game.mission == 2 && game.actors[0].ammo == 10 &&
        game.actors[0].hp == 125);
  CHECK(hypotf(game.spawn_x-map.spawn_x,game.spawn_z-map.spawn_z)>200);
  game.actors[0].hp = 0;
  game.actors[0].respawn = .01f;
  game_step(STEP);
  CHECK(game.actors[0].weapon == 1 && game.actors[0].kit == 1 &&
        game.actors[0].ammo == 10 && game.actors[0].hp == 125);
  CHECK(net_self_test() == 0);
  CHECK(audio_self_test() == 0);
  game = previous;
  // Synthetic wall: exact outlines, projection, ground occlusion and near
  // clipping.
  Map real_map = map;
  Game real_game = game;
  memset(&map, 0, sizeof map);
  memset(&game, 0, sizeof game);
  map.n = 2048;
  map.cell = 2;
  map.extent = 4096;
  map.mip_count = 1;
  map.block_n = 128;
  size_t cells = (size_t)map.n * map.n;
  map.ground = calloc(cells, 2);
  map.color = calloc(cells, 2);
  map.kind = calloc(cells, 1);
  map.buildings = calloc(1, sizeof(Building));
  map.building_count = 1;
  map.building_heads = malloc(128 * 128 * sizeof(int32_t));
  map.building_refs = calloc(1, sizeof(BuildingRef));
  CHECK(map.ground && map.color && map.kind && map.buildings &&
        map.building_heads && map.building_refs);
  for (int i = 0; i < 128 * 128; i++)
    map.building_heads[i] = -1;
  map.building_heads[63 * 128 + 64] = 0;
  map.building_refs[0] = (BuildingRef){0, -1};
  map.mips[0] = (TerrainMip){map.ground, map.color, map.n, 1};
  Building *house = &map.buildings[0];
  *house = (Building){.base = 0,
                      .eaves = 10,
                      .ux = 1,
                      .half = 3,
                      .middle = 2019,
                      .color = 0x9b6348,
                      .point_count = 4,
                      .face_count = 2,
                      .xmin = 2056.125f,
                      .xmax = 2062.125f,
                      .zmin = 2016.125f,
                      .zmax = 2022.125f,
                      .cx = 2059.125f,
                      .cz = 2019.125f,
                      .radius = 5};
  house->points = malloc(4 * sizeof(Point));
  house->faces = calloc(2, sizeof(Face));
  CHECK(house->points && house->faces);
  house->points[0] = (Point){2056.125f, 2016.125f};
  house->points[1] = (Point){2062.125f, 2016.125f};
  house->points[2] = (Point){2062.125f, 2022.125f};
  house->points[3] = (Point){2056.125f, 2022.125f};
  Vertex va = {2056.125f, 0, 2022.125f, 0, 0},
         vb = {2062.125f, 0, 2022.125f, 6, 0};
  Vertex vc = {2062.125f, 10, 2022.125f, 6, 10},
         vd = {2056.125f, 10, 2022.125f, 0, 10};
  house->faces[0] =
      (Face){.v = {va, vb, vc}, .nz = 1, .plane = 2022.125f, .shade = .9f};
  house->faces[1] =
      (Face){.v = {va, vc, vd}, .nz = 1, .plane = 2022.125f, .shade = .9f};
  float height;
  CHECK(building_at(2056.10f, 2018, &height) == NULL);
  CHECK(building_at(2056.20f, 2018, &height) == house);
  CHECK(height == 10);
  house->variant = ASPHALT << 16;
  CHECK(building_at(2056.20f, 2018, &height) == NULL);
  CHECK(top_at(2056.20f, 2018) == ground_at(2056.20f, 2018));
  house->variant = WALL << 16;
  CHECK(building_at(2056.20f, 2018, &height) == house);
  house->variant = 0;
  game.actors[0] =
      (Actor){.x = 2048, .z = 2048, .y = 2, .active = 1, .hp = 100};
  CHECK(view_init(&view, 640, 360));
  render(&view, 0, PI, 0, false, false, "GEOMETRY", 60);
  CHECK(view.depth[100 * 640 + 486] > 1.f / 50);
  CHECK(view.depth[100 * 640 + 154] < 1.f / 100);
  int wall_pixels = 0;
  for (int i = 0; i < 640; i++)
    wall_pixels += view.depth[100 * 640 + i] > 1.f / 50;
  game.actors[0].x = house->cx;
  view_zoom(&view, 2);
  render(&view, 0, PI, 0, false, false, "SCOPE", 60);
  int zoom_pixels = 0;
  for (int i = 0; i < 640; i++)
    zoom_pixels += view.depth[100 * 640 + i] > 1.f / 50;
  CHECK(zoom_pixels > wall_pixels * 1.9f && zoom_pixels < wall_pixels * 2.1f);
  view_zoom(&view, 32);
  CHECK(view.sample_count < 2048);
  CHECK(view.samples[view.sample_count - 1].distance > view.draw_distance - 5);
  render(&view, 0, PI, 0, false, false, "EXTREME SCOPE", 60);
  CHECK(view.depth[180 * 640 + 320] > 1.f / 50);
  view_zoom(&view, 1);
  game.actors[0].x = 2048;
  // A hill closer than the building must cover its lower wall even after object
  // prepass.
  for (int z = 1013; z <= 1015; z++)
    for (int x = 1026; x <= 1032; x++)
      map.ground[z * 2048 + x] = 300;
  render(&view, 0, PI, 0, false, false, "OCCLUSION", 60);
  CHECK(view.depth[170 * 640 + 486] > 1.f / 24);
  house->faces[0].v[1].z = 2020;
  house->faces[0].v[2].z = 2020;
  game.actors[0].x = 2058;
  game.actors[0].z = 2022.18f;
  render(&view, 0, PI, 0, false, false, "NEAR CLIP", 60);
  for (int i = 0; i < 640 * 360; i++)
    CHECK(isfinite(view.depth[i]) && view.depth[i] >= 0);
  /* Surveyed roof collision follows the actual slope, not its bounding box. */
  house->variant = SURVEYED_GEOMETRY;
  house->faces[0] = (Face){
      .v = {{2056.125f,4,2016.125f,0,0},{2062.125f,8,2016.125f,0,0},{2062.125f,8,2022.125f,0,0}},
      .material = 1, .nx = -2.f/3, .ny = 1, .plane = 4 - 2056.125f*2.f/3};
  house->faces[1] = (Face){
      .v = {{2056.125f,4,2016.125f,0,0},{2062.125f,8,2022.125f,0,0},{2056.125f,4,2022.125f,0,0}},
      .material = 1, .nx = -2.f/3, .ny = 1, .plane = 4 - 2056.125f*2.f/3};
  CHECK(fabsf(top_at(2059.125f, 2019.125f) - 6) < .001f);
  /* Vehicle collision follows its footprint, independently of decoration. */
  house->variant = VEHICLE << 16;
  house->face_count = 0;
  house->eaves = 1.48f;
  CHECK(building_at(2059.125f,2019.125f,NULL) == house);
  CHECK(!visible(2053,1,2019,2065,1,2019));
  CHECK(visible(2053,2,2019,2065,2,2019));
  game.actors[0] = (Actor){.x=2055.9f,.z=2019,.y=1.75f,.hp=100,.active=1,
                          .input={.yaw=PI/2,.forward=1}};
  game_step(STEP);
  CHECK(game.actors[0].speed < .01f);
  CHECK(game.actors[0].x < 2056.125f);
  /* A patrolling actor must translate and stop animating when blocked. */
  game.actors[0].active = 0;
  game.objectives[0] = (Objective){.x=2040,.z=2040};
  game.actors[PLAYERS] = (Actor){.x=2035,.z=2040,.y=1.75f,.hp=100,.active=1,
                               .goal_x=2045,.goal_z=2040,.patrol_wait=10,.yaw=PI/2};
  for (int step=0;step<60;step++) game_step(STEP);
  CHECK(game.actors[PLAYERS].x > 2036);
  CHECK(game.actors[PLAYERS].speed > 1);
  Actor moving = game.actors[PLAYERS];
  CHECK(moving.stride > .01f);
  unsigned poses = 0;
  for (int step=0;step<120;step++) {
    game_step(STEP);
    unsigned frame=actor_visual_frame(&game.actors[PLAYERS]);
    CHECK(frame>=POSE_WALK && frame<POSE_AIM_WALK);
    poses |= 1u << (frame-POSE_WALK);
  }
  CHECK(poses == 255);
  Actor aiming = {.active=1,.hp=100,.aiming=true};
  game.actors[PLAYERS] = aiming;
  game_animate(.10f);
  CHECK(actor_visual_frame(&game.actors[PLAYERS]) >= POSE_RAISE);
  game_animate(.25f);
  CHECK(actor_visual_frame(&game.actors[PLAYERS]) == POSE_AIM);
  game.actors[PLAYERS].shot_anim=.2f;
  CHECK(actor_visual_frame(&game.actors[PLAYERS]) == POSE_FIRE);
  game_animate(.12f);
  CHECK(actor_visual_frame(&game.actors[PLAYERS]) == POSE_FIRE+1);
  game_animate(.12f);
  CHECK(actor_visual_frame(&game.actors[PLAYERS]) == POSE_AIM);
  /* Visible targets at street distance still allow combat movement. */
  game.time=0;
  game.actors[0]=(Actor){.x=2040,.z=2040,.y=1.75f,.hp=100,.active=1};
  game.actors[PLAYERS]=(Actor){.x=2040,.z=2020,.y=1.75f,.hp=100,
                             .active=1,.cooldown=10};
  for (int step=0;step<120;step++) game_step(STEP);
  CHECK(hypotf(game.actors[PLAYERS].x-2040,game.actors[PLAYERS].z-2020)>1.5f);
  CHECK(game.actors[PLAYERS].aim>.95f);
  /* A quiet player behind a guard is neither seen nor pursued. */
  Actor *guard=&game.actors[PLAYERS], *player=&game.actors[0];
  *player=(Actor){.x=2030,.z=2010,.y=1.75f,.hp=100,.active=1};
  *guard=(Actor){.x=2030,.z=2030,.y=1.75f,.hp=100,.active=1,
                 .goal_x=2030,.goal_z=2090,.patrol_wait=20,.cooldown=100};
  CHECK(actor_view_direction(guard,2030,2040)==0);
  CHECK(actor_view_direction(guard,2040,2030)==2);
  CHECK(actor_view_direction(guard,2030,2020)==4);
  CHECK(actor_view_direction(guard,2020,2030)==6);
  for(int n=0;n<60;n++)game_step(STEP);
  CHECK(guard->alert_state==GUARD && guard->memory==0 && player->hp==100);
  /* A gunshot behind the guard prompts investigation, then sight contact. */
  player->noise=.4f;
  game_step(STEP);
  CHECK(guard->alert_state==SUSPICIOUS && !guard->enemy_visible);
  CHECK(fabsf(guard->known_z-player->z)<.01f);
  for(int n=0;n<100;n++)game_step(STEP);
  CHECK(guard->alert_state==ENGAGED && guard->enemy_visible);
  CHECK(guard->voice_serial>0);
  /* With no further contact, only the last known position remains. */
  player->active=0;float remembered=guard->known_z;
  player->z=1900;
  for(int n=0;n<30;n++)game_step(STEP);
  CHECK(guard->alert_state==SEARCHING && !guard->enemy_visible);
  CHECK(guard->known_z==remembered);
  for(int n=0;n<780;n++)game_step(STEP);
  CHECK(guard->alert_state==GUARD && guard->target==-1);
  /* Nearby footsteps and sprinting can be heard outside the field of view. */
  for(int sprint=0;sprint<2;sprint++) {
    *guard=(Actor){.x=2030,.z=2030,.y=1.75f,.hp=100,.active=1,
                   .goal_x=2030,.goal_z=2090,.patrol_wait=20,.cooldown=100};
    *player=(Actor){.x=2030,.z=sprint?2015:2024,.y=1.75f,.hp=100,.active=1,
                   .input={.forward=-1,.buttons=sprint?SPRINT:0}};
    game_step(STEP);
    CHECK(guard->alert_state==SUSPICIOUS && !guard->enemy_visible);
    CHECK(guard->awareness==0);
  }
  /* Front vision has a reaction delay; buildings prevent detection. */
  *player=(Actor){.x=2068,.z=2019,.y=1.75f,.hp=100,.active=1};
  *guard=(Actor){.x=2050,.z=2019,.y=1.75f,.hp=100,.active=1,.yaw=PI/2,
                 .goal_x=2050,.goal_z=2019,.patrol_wait=20,.cooldown=100};
  house->eaves=4;
  for(int n=0;n<12;n++)game_step(STEP);
  CHECK(guard->alert_state==GUARD && guard->awareness==0);
  house->eaves=1.48f;
  *guard=(Actor){.x=2030,.z=2030,.y=1.75f,.hp=100,.active=1,
                 .goal_x=2030,.goal_z=2090,.patrol_wait=20,.cooldown=100};
  *player=(Actor){.x=2030,.z=2050,.y=1.75f,.hp=100,.active=1};
  game_step(STEP);CHECK(guard->alert_state==GUARD);
  for(int n=0;n<35;n++)game_step(STEP);
  CHECK(guard->alert_state==ENGAGED && guard->enemy_visible);
  /* Standard firearms: head 1, torso 2, limbs 3. */
  for(int weapon=0;weapon<3;weapon++)for(int zone=HIT_HEAD;zone<=HIT_LEG;zone++) {
    float ox=zone==HIT_ARM?.30f:zone==HIT_LEG?.13f:0;
    float height=zone==HIT_HEAD?1.66f:zone==HIT_TORSO?1.20f:zone==HIT_ARM?1.25f:.45f;
    *player=(Actor){.x=2000+ox,.z=2000,.y=height,.hp=100,.active=1,.weapon=weapon,.ammo=30};
    *guard=(Actor){.x=2000,.z=2010,.y=1.75f,.hp=100,.active=1};
    float distance=100;
    CHECK(actor_hit_zone(guard,player->x,player->y,player->z,0,0,1,&distance)==zone);
    int count=zone==HIT_HEAD?1:zone==HIT_TORSO?2:3;
    for(int shot=0;shot<count;shot++) {
      player->cooldown=0;guard->hit=0;combat_shoot(0);
      CHECK(guard->hp>0);combat_advance(STEP);combat_advance(STEP);
      CHECK((guard->hp<=0)==(shot==count-1));
      if(guard->hp>0)CHECK(actor_visual_frame(guard)>=POSE_HIT && actor_visual_frame(guard)<POSE_DIE);
    }
    CHECK(player->kills==1 && player->ammo==30-count);
    CHECK(actor_visual_frame(guard)==POSE_DIE);
  }
  /* A corpse reaches its last pose and persists past the old respawn interval. */
  game_animate(1.2f);CHECK(actor_visual_frame(guard)==POSE_SWIM-1);
  for(int n=0;n<2400;n++)game_step(STEP);
  CHECK(guard->active && guard->hp==0 && guard->respawn==0);
  CHECK(actor_visual_frame(guard)==POSE_SWIM-1);
  /* A distant missed shot strikes a wall near a guard, revealing only impact. */
  house->face_count=2;
  house->faces[0]=(Face){.v={{2058,0,2015,0,0},{2058,4,2015,0,0},{2058,4,2025,0,0}}};
  house->faces[1]=(Face){.v={{2058,0,2015,0,0},{2058,4,2025,0,0},{2058,0,2025,0,0}}};
  memset(game.impacts,0,sizeof game.impacts);game.impact_serial=0;
  *player=(Actor){.x=2300,.z=2019,.y=2.5f,.yaw=-PI/2,.hp=100,.active=1,.ammo=30};
  *guard=(Actor){.x=2064,.z=2022,.y=1.75f,.yaw=PI,.hp=100,.active=1};
  combat_shoot(0);
  CHECK(game.impact_serial==0);
  for(int n=0;n<19;n++)combat_advance(STEP);
  CHECK(game.impact_serial==1);
  Impact impact=game.impacts[1];
  CHECK(fabsf(impact.x-2058)<.01f && fabsf(impact.z-2019)<.01f && impact.nx>.99f);
  CHECK(guard->alert_state==SUSPICIOUS && guard->alert_time>0 && guard->target==-1);
  float yaw_before=guard->yaw;game_step(STEP);
  CHECK(guard->yaw!=yaw_before && guard->alert_state==SUSPICIOUS);
  CHECK(fabsf(guard->known_x-2058)<.01f && guard->known_x!=player->x);
  /* The same surface must block an actor behind it. */
  guard->x=2054;guard->z=2019;guard->wounds=0;guard->hp=100;
  player->cooldown=0;player->yaw=-PI/2;combat_shoot(0);for(int n=0;n<19;n++)combat_advance(STEP);CHECK(guard->hp==100 && game.impact_serial==2);
  /* Impact chips must visibly alter the wall, with normal depth testing. */
  for(int j=0;j<2;j++){house->faces[j].nx=1;house->faces[j].plane=2058;house->faces[j].shade=1;}
  guard->active=0;player->x=2066;player->z=2019;player->y=impact.y;
  Impact saved_marks[IMPACTS];memcpy(saved_marks,game.impacts,sizeof saved_marks);
  memset(game.impacts,0,sizeof game.impacts);view.hide_hud=true;
  render(&view,0,-PI/2,0,false,false,"",60);
  uint32_t patch[32*32];int at=0;
  for(int y=view.h/2-16;y<view.h/2+16;y++)for(int x=view.w/2-16;x<view.w/2+16;x++)patch[at++]=view.pixels[y*view.w+x];
  memcpy(game.impacts,saved_marks,sizeof saved_marks);render(&view,0,-PI/2,0,false,false,"",60);
  int changed=0;at=0;
  for(int y=view.h/2-16;y<view.h/2+16;y++)for(int x=view.w/2-16;x<view.w/2+16;x++)changed+=patch[at++]!=view.pixels[y*view.w+x];
  CHECK(changed>4);view.hide_hud=false;
  /* Alertness extends sight to 180m and shortens the recognition delay. */
  *guard=(Actor){.x=2030,.z=2030,.y=1.75f,.hp=100,.active=1,
                 .goal_x=2030,.goal_z=2300,.patrol_wait=20,.cooldown=100};
  *player=(Actor){.x=2030,.z=2190,.y=1.75f,.hp=100,.active=1};
  for(int n=0;n<20;n++)game_step(STEP);
  CHECK(guard->alert_state==GUARD && guard->awareness==0);
  guard->alert_time=10;guard->sense_wait=0;
  for(int n=0;n<25;n++)game_step(STEP);
  CHECK(guard->alert_state==ENGAGED && guard->enemy_visible);
  /* Surface selection uses real road footprints, with raster land-cover fallback. */
  int foot_cell=cell_at(2030,2030);map.kind[foot_cell]=0;
  CHECK(footstep_surface(2030,2030)==FOOT_GRASS);
  map.kind[foot_cell]=1;CHECK(footstep_surface(2030,2030)==FOOT_LEAVES);
  map.kind[foot_cell]=3;CHECK(footstep_surface(2030,2030)==FOOT_STONE);map.kind[foot_cell]=0;
  uint32_t old_style=house->variant;house->variant=GRAVEL<<16;
  CHECK(footstep_surface(2059,2019)==FOOT_GRAVEL);
  house->variant=ASPHALT<<16;CHECK(footstep_surface(2059,2019)==FOOT_STONE);house->variant=old_style;
  /* Turning the camera in place must preserve the body's map-space footprint. */
  *player=(Actor){.x=2030,.z=2024,.y=1.75f,.active=1};
  *guard=(Actor){.x=2030,.z=2030,.y=1.75f,.active=1,.yaw=PI/2,.death_time=1.1f};
  uint32_t *background=malloc((size_t)view.w*view.h*sizeof *background);CHECK(background);
  float reference[4]={0};view.hide_hud=true;
  for(int angle=0;angle<3;angle++) {
    float yaw=angle==0?0:angle==1?.2f:-.2f;
    guard->active=0;render(&view,0,yaw,0,false,false,"",60);
    memcpy(background,view.pixels,(size_t)view.w*view.h*sizeof *background);
    guard->active=1;render(&view,0,yaw,0,false,false,"",60);
    float bounds[4]={1e6f,-1e6f,1e6f,-1e6f};int pixels=0;
    for(int y=0;y<view.h;y++)for(int x=0;x<view.w;x++) {
      int i=y*view.w+x;if(background[i]==view.pixels[i] || view.depth[i]<=0)continue;
      float distance=1/view.depth[i],right=(x+.5f-view.w*.5f)/view.focal*distance;
      float wx=player->x+distance*sinf(yaw)-right*cosf(yaw);
      float wz=player->z+distance*cosf(yaw)+right*sinf(yaw);
      bounds[0]=fminf(bounds[0],wx);bounds[1]=fmaxf(bounds[1],wx);
      bounds[2]=fminf(bounds[2],wz);bounds[3]=fmaxf(bounds[3],wz);pixels++;
    }
    CHECK(pixels>100);
    if(angle==0)memcpy(reference,bounds,sizeof bounds);
    else for(int i=0;i<4;i++)CHECK(fabsf(bounds[i]-reference[i])<.12f);
  }
  free(background);view.hide_hud=false;
  /* A bridge has a walkable upper deck and a separate clear lower passage. */
  memset(game.actors,0,sizeof game.actors);player=&game.actors[0];guard=&game.actors[PLAYERS];
  house->variant=BRIDGE<<16;house->base=3.5f;house->eaves=4;house->rise=0;house->face_count=2;
  house->faces[0]=(Face){.v={{2056.125f,4,2016.125f,0,0},{2062.125f,4,2016.125f,0,0},{2062.125f,4,2022.125f,0,0}},.ny=1,.plane=4};
  house->faces[1]=(Face){.v={{2056.125f,4,2016.125f,0,0},{2062.125f,4,2022.125f,0,0},{2056.125f,4,2022.125f,0,0}},.ny=1,.plane=4};
  CHECK(!solid_at(2059,2,2019) && solid_at(2059,3.8f,2019));
  CHECK(visible(2053,1.75f,2019,2065,1.75f,2019));
  CHECK(!visible(2059,1,2019,2059,5,2019));
  CHECK(fabsf(support_at(2059,2019,0))<.01f);
  CHECK(fabsf(support_at(2059,2019,4)-4)<.01f);
  *player=(Actor){.x=2053,.z=2019,.y=1.75f,.hp=100,.active=1,.input={.yaw=PI/2,.forward=1}};
  for(int n=0;n<120;n++)game_step(STEP);
  CHECK(player->x>2060 && fabsf(player->y-1.75f)<.01f);
  *player=(Actor){.x=2057,.z=2019,.y=5.75f,.hp=100,.active=1,.input={.yaw=PI/2,.forward=1}};
  for(int n=0;n<30;n++)game_step(STEP);
  CHECK(player->x>2059 && fabsf(player->y-5.75f)<.01f);
  for(int n=0;n<150;n++)game_step(STEP);
  CHECK(player->x>2067 && player->y<2 && player->y>=1.75f);
  /* A jump below a low deck stops at its underside, without jumping upstairs. */
  house->base=2.3f;house->eaves=2.8f;
  for(int i=0;i<2;i++){house->faces[i].plane=2.8f;for(int j=0;j<3;j++)house->faces[i].v[j].y=2.8f;}
  *player=(Actor){.x=2059,.z=2019,.y=1.75f,.hp=100,.active=1,.input={.buttons=JUMP}};
  float jump_peak=0;
  for(int n=0;n<90;n++){game_step(STEP);jump_peak=fmaxf(jump_peak,player->y);}
  CHECK(jump_peak>2.2f && jump_peak<=2.301f);
  /* Distance is measured to dry cell boundaries, not to the cell centres. */
  for(int z=1000;z<1010;z++)for(int x=1000;x<1010;x++)map.kind[z*map.n+x]=4;
  for(int z=980;z<1000;z++)map.kind[z*map.n+1020]=4;
  CHECK(water_state_at(2000.5f,2010,0)==WATER_WADE);
  CHECK(water_state_at(2002,2010,0)==WATER_WADE);
  CHECK(water_state_at(2002.1f,2010,0)==WATER_SWIM);
  CHECK(water_state_at(2010,2010,0)==WATER_SWIM);
  CHECK(water_state_at(2041,1985,0)==WATER_WADE);
  *player=(Actor){.x=2001,.z=2010,.y=1.15f,.hp=100,.active=1,.ammo=30,.input={.buttons=FIRE}};
  game_step(STEP);CHECK(player->water_state==WATER_WADE && player->ammo==29);
  *player=(Actor){.x=2010,.z=2010,.y=.45f,.hp=100,.active=1,.ammo=20,.reload=1,.input={.buttons=FIRE|RELOAD}};
  for(int n=0;n<90;n++)game_step(STEP);
  CHECK(player->water_state==WATER_SWIM && player->ammo==20 && player->reload==0 && !player->aiming);
  CHECK(actor_visual_frame(player)>=POSE_SWIM && actor_visual_frame(player)<SOLDIER_FRAMES);
  player->input=(Input){.yaw=-PI/2,.forward=1};
  for(int n=0;n<420;n++)game_step(STEP);
  CHECK(player->x<2000 && player->water_state==WATER_DRY && fabsf(player->y-1.75f)<.02f);
  /* A narrow stream permits fire; swimming stows every first-person weapon. */
  *player=(Actor){.x=2041,.z=1985,.y=1.15f,.hp=100,.active=1,.ammo=30,.input={.buttons=FIRE}};
  game_step(STEP);CHECK(player->water_state==WATER_WADE && player->ammo==29);
  *player=(Actor){.x=2010,.z=2010,.y=.45f,.hp=100,.active=1,.water_state=WATER_SWIM};
  game.time=0;view.hide_hud=true;render(&view,0,0,-.2f,false,false,"",60);
  uint32_t *swim_picture=malloc((size_t)view.w*view.h*4);CHECK(swim_picture);
  memcpy(swim_picture,view.pixels,(size_t)view.w*view.h*4);
  player->weapon=1;render(&view,0,0,-.2f,false,false,"",60);
  CHECK(!memcmp(swim_picture,view.pixels,(size_t)view.w*view.h*4));
  player->stride=.5f;render(&view,0,0,-.2f,false,false,"",60);
  CHECK(!memcmp(swim_picture,view.pixels,(size_t)view.w*view.h*4));
  memcpy(swim_picture,view.pixels,(size_t)view.w*view.h*4);game.time=1;
  render(&view,0,0,-.2f,false,false,"",60);
  int water_pixels=0;for(int i=0;i<view.w*view.h*2/3;i++)water_pixels+=swim_picture[i]!=view.pixels[i];
  CHECK(water_pixels>100);
  /* Other players receive an unmistakable horizontal stroke animation. */
  *player=(Actor){.x=2010,.z=1996,.y=1.75f,.active=1};
  game.actors[1]=(Actor){.x=2010,.z=2004,.y=.45f,.hp=100,.active=1,.water_state=WATER_SWIM};
  game.time=0;render(&view,0,0,-.05f,false,false,"",60);
  memcpy(swim_picture,view.pixels,(size_t)view.w*view.h*4);
  game.actors[1].stride=.25f;render(&view,0,0,-.05f,false,false,"",60);
  int swimmer_pixels=0;for(int i=0;i<view.w*view.h;i++)swimmer_pixels+=swim_picture[i]!=view.pixels[i];
  CHECK(swimmer_pixels>10);free(swim_picture);view.hide_hud=false;
  /* Stance changes affect movement, eye position, sprites and head hit zones. */
  float distances[3];
  for(int stance=0;stance<3;stance++) {
    memset(game.actors,0,sizeof game.actors);
    *player=(Actor){.x=1900,.z=1900,.y=1.75f,.hp=100,.active=1,.input={.forward=1,.buttons=stance==LIE?PRONE:stance==KNEEL?CROUCH:0}};
    for(int k=0;k<60;k++)game_step(STEP);
    distances[stance]=player->z-1900;
    CHECK(player->stance==stance);CHECK(fabsf(actor_eye(player)-(stance==KNEEL?1.08f:actor_height(player)))<.02f);
    if(stance)CHECK(actor_visual_frame(player)>=(stance==LIE?POSE_PRONE:POSE_CROUCH));
    float ray=10,y=stance==LIE?.40f:stance==KNEEL?1.26f:1.66f;
    CHECK(actor_hit_zone(player,player->x,y,player->z+3,0,0,-1,&ray)==HIT_HEAD);
  }
  CHECK(distances[0]>distances[1]*1.8f && distances[1]>distances[2]*1.8f);
  memset(game.actors,0,sizeof game.actors);game.time=5;
  *player=(Actor){.x=1900,.z=1935,.y=1.75f,.hp=100,.active=1};
  game.actors[PLAYERS]=(Actor){.x=1900,.z=1900,.y=1.75f,.hp=100,.active=1,.alert_state=ENGAGED,.target=0,.awareness=1,.memory=12,.known_x=1900,.known_z=1935,.known_y=1.6f};
  game_step(STEP);CHECK(game.actors[PLAYERS].stance!=STAND);
  player->z=1905;game.actors[PLAYERS].known_z=1905;game_step(STEP);CHECK(game.actors[PLAYERS].stance==STAND);

  memset(game.actors,0,sizeof game.actors);memset(game.tracers,0,sizeof game.tracers);
  *player=(Actor){.x=1900,.z=1900,.y=1.75f,.hp=100,.active=1,.ammo=30};view.hide_hud=true;
  render(&view,0,0,0,false,false,"",60);
  uint32_t *trace_background=malloc((size_t)view.w*view.h*4);CHECK(trace_background);memcpy(trace_background,view.pixels,(size_t)view.w*view.h*4);
  game.tracers[0]=(Tracer){1897,2,1908,1903,2,2758,.02f,1,850,1,W_RIFLE};render(&view,0,0,0,false,false,"",60);
  int tracer_pixels=0;for(int i=0;i<view.w*view.h;i++)tracer_pixels+=trace_background[i]!=view.pixels[i];CHECK(tracer_pixels>3);
  game.tracers[0].y=game.tracers[0].ty=-5;render(&view,0,0,0,false,false,"",60);
  CHECK(!memcmp(trace_background,view.pixels,(size_t)view.w*view.h*4));
  game.blasts[1]=(Blast){1900,0,1910,2,1,1};render(&view,0,0,0,false,false,"",60);
  int smoke_pixels=0;for(int i=0;i<view.w*view.h;i++)smoke_pixels+=trace_background[i]!=view.pixels[i];CHECK(smoke_pixels>1000);
  game.blasts[1].y=-40;render(&view,0,0,0,false,false,"",60);
  CHECK(!memcmp(trace_background,view.pixels,(size_t)view.w*view.h*4));free(trace_background);
  view_free(&view);
  map_free();
  map = real_map;
  /* A rider stays on the moving deck; a fresh dock press recalls it. */
  if(map.ferry_building>=0) {
    game_init_mission(0);memset(game.actors,0,sizeof game.actors);
    Actor *rider=&game.actors[0];
    *rider=(Actor){.x=map.ferry_route[0],.z=map.ferry_route[1],.y=map.ferry_route[4]+1.75f,.hp=100,.active=1,.input={.buttons=INTERACT}};
    for(int k=0;k<3000;k++)game_step(.05f);
    CHECK(game.ferry_position>.9999f && game.ferry_target==1);
    CHECK(hypotf(rider->x-map.ferry_route[2],rider->z-map.ferry_route[3])<.15f);
    CHECK(rider->water_state==WATER_DRY);
    rider->x=map.ferry_route[0];rider->z=map.ferry_route[1];rider->input.buttons=0;game_step(STEP);
    rider->input.buttons=INTERACT;game_step(STEP);CHECK(game.ferry_target==0);
    rider->active=0;for(int k=0;k<3000;k++)game_step(.05f);
    CHECK(game.ferry_position<.0001f);ferry_place(0);
  }
  if(map.ferry_building>=0) {
    game_init_mission(3);actor_spawn(0);int guards=0;
    for(int i=PLAYERS;i<ACTORS;i++)guards+=game.actors[i].active;
    CHECK(guards==15 && game.spawn_z>3600 && game.spawn_x<1600);
    Actor *soldier=&game.actors[0];soldier->x=game.objectives[0].x;soldier->z=game.objectives[0].z;soldier->y=ground_at(soldier->x,soldier->z)+1.75f;
    game_step(STEP);CHECK(game.objectives[0].done && mission_next()==1);
    soldier->x=map.ferry_route[0];soldier->z=map.ferry_route[1];soldier->y=map.ferry_route[4]+1.75f;soldier->input.buttons=INTERACT;
    game_step(STEP);CHECK(game.objectives[1].progress==0 && game.ferry_target==0);
    for(int i=PLAYERS;i<ACTORS;i++)game.actors[i].active=0;
    for(int k=0;k<110;k++)game_step(.05f);
    CHECK(game.objectives[1].done && !game.won);
    soldier->input.buttons=0;game_step(STEP);soldier->input.buttons=INTERACT;game_step(STEP);
    CHECK(game.ferry_target==1);
    for(int k=0;k<3000;k++)game_step(.05f);
    CHECK(game.won && game.objectives[2].done && mission_next()<0);
  }
  game = real_game;ferry_place(game.ferry_position);
  puts("SELF TEST PASS: Karte, Bewegung, Mission, Treffer, Nachladen, Respawn, "
       "Sichtdeckung, CPU-Renderer, Netzwerkformat");
  return 0;
}
static const char *value(int *i, int argc, char **argv) {
  if (*i + 1 >= argc) {
    fprintf(stderr, "Wert fehlt: %s\n", argv[*i]);
    exit(2);
  }
  return argv[++*i];
}
typedef struct {
  FFWindow *window;
  View view;
  Menu menu;
  Settings settings;
  Net *net;
  SessionMode mode;
  bool active, captured, release_mouse, help, tactical;
  float yaw, pitch, camera_x, camera_y, camera_z;
  int scope, stance,slot;
  bool scoped, victory_seen;
  uint32_t round;
} App;
static void scope_toggle(App *a) {
  int id = net_id(a->net);
  Actor *actor = &game.actors[id >= 0 ? id : 0];
  if (a->active && weapon_scoped(actor->weapon) && actor->water_state!=WATER_SWIM && actor->hp > 0) {
    a->scoped = !a->scoped;
    view_zoom(&a->view, a->scoped ? weapon_zoom(actor->weapon,a->scope) : 1);
  }
}
static void capture(App *a, bool capture_mouse) {
  a->captured = capture_mouse;
  a->release_mouse = true;
  if (a->window) {
    ff_relative_mouse(capture_mouse ? SDL_TRUE : SDL_FALSE);
    ff_flush_event(FF_MOUSEMOTION);
  }
}
static void end_session(App *a) {
  net_close(a->net);
  a->net = NULL;
  a->active = false;
  a->scoped = false;
  view_zoom(&a->view, 1);
  a->menu.active = false;a->stance=STAND;a->slot=0;
  memset(&game, 0, sizeof game);
  menu_open(&a->menu, UI_MAIN);
  capture(a, false);
}
static bool start_session(App *a) {
  Menu *u = &a->menu;
  int port = menu_port(u);
  if (a->active || !port)
    return false;
  if(!map_override && u->mode!=MODE_JOIN && strcmp(map.path,missions[u->mission].map_path)) {
    if(!map_replace(missions[u->mission].map_path) || !missions_load("missions/index.txt")) {
      snprintf(u->message,sizeof u->message,"Karte oder Mission konnte nicht geladen werden.");return false;
    }
    view_map_refresh(&a->view);
  }
  game_init_mission(u->mode == MODE_JOIN ? 0 : u->mission);
  game.actors[0].weapon = u->weapon;
  game.actors[0].secondary=u->secondary;game.actors[0].utility=u->utility;
  game.actors[0].kit = u->kit;game.actors[0].face=u->settings.face;
  actor_spawn(0);
  a->net = u->mode == MODE_HOST   ? net_server(port)
           : u->mode == MODE_JOIN ? net_client(u->address, port)
                                  : NULL;
  if (u->mode != MODE_SINGLE && !a->net) {
    snprintf(u->message, sizeof u->message,
             "Netzwerkstart fehlgeschlagen. Adresse und Port pruefen.");
    memset(&game, 0, sizeof game);
    return false;
  }
  net_loadout(a->net, u->weapon, u->kit,u->settings.face);net_equipment(a->net,u->secondary,u->utility);
  a->mode = u->mode;
  a->active = true;a->stance=STAND;a->slot=0;
  a->round=game.round;a->victory_seen=false;
  u->active = true;
  a->yaw = game.actors[0].yaw;
  a->pitch = 0;
  a->scoped = false;
  a->scope = 1;
  view_zoom(&a->view, 1);
  a->camera_x = game.actors[0].x;
  a->camera_z = game.actors[0].z;
  a->camera_y = game.actors[0].y;
  menu_open(u, u->mode == MODE_JOIN && a->window ? UI_CONNECTING : UI_CLOSED);
  capture(a, u->page == UI_CLOSED);
  return true;
}
static void round_camera(App*a){
  int id=net_id(a->net);Actor*p=&game.actors[id>=0?id:0];
  a->yaw=p->yaw;a->pitch=p->pitch;a->stance=STAND;a->slot=0;a->scoped=false;a->scope=1;
  a->camera_x=p->x;a->camera_y=p->y;a->camera_z=p->z;view_zoom(&a->view,1);
}
static void mission_result(App*a){
  if(!a->active)return;
  if(a->round!=game.round){
    a->round=game.round;a->victory_seen=false;round_camera(a);
    if(a->menu.page==UI_SUCCESS){menu_open(&a->menu,UI_CLOSED);capture(a,true);}
  }
  if(a->window && (game.won || game.failed) && !a->victory_seen && !net_finished(a->net) && a->menu.page==UI_CLOSED){
    a->victory_seen=true;menu_open(&a->menu,UI_SUCCESS);capture(a,false);
    int id=net_id(a->net);game.actors[id>=0?id:0].input=(Input){0};
  }
}
static bool apply_settings(App *a, const Settings *requested, bool persist) {
  if (a->window &&
      (a->view.w != requested->width || a->view.h != requested->height)) {
    View replacement;
    if (!view_init(&replacement, requested->width, requested->height)) {
      snprintf(a->menu.message, sizeof a->menu.message,
               "Aufloesung konnte nicht angelegt werden.");
      return false;
    }
    view_free(&a->view);
    a->view = replacement;
    view_zoom(&a->view, a->scoped ? weapon_zoom(game.actors[net_id(a->net)>=0?net_id(a->net):0].weapon,a->scope) : 1);
  }
  if (a->window && a->settings.fullscreen != requested->fullscreen) {
    if (ff_fullscreen(a->window, requested->fullscreen != 0) < 0) {
      snprintf(a->menu.message, sizeof a->menu.message,
               "Vollbildwechsel fehlgeschlagen: %.90s", SDL_GetError());
      // Resolution may have changed successfully; retain a consistent live
      // value.
      a->settings.width = a->view.w;
      a->settings.height = a->view.h;
      view_distance(&a->view, a->settings.profile == 0 ? 1200 : 1700);
      return false;
    }
  }
  a->settings = *requested;
  int local=net_id(a->net);if(local>=0 && local<PLAYERS)game.actors[local].face=requested->face;
  net_face(a->net,requested->face);
  if (a->view.surface)
    view_distance(&a->view, requested->profile == 0 ? 1200 : 1700);
  a->menu.settings = a->settings;
  bool saved = !persist || settings_save(&a->settings);
  snprintf(
      a->menu.message, sizeof a->menu.message,
      saved ? "Einstellungen angewendet und gespeichert."
            : "Angewendet. Einstellungsdatei konnte nicht gespeichert werden.");
  return true;
}
static void action(App *a, UiAction command) {
  switch (command) {
  case UI_START:
    start_session(a);
    break;
  case UI_RESTART:
    if(a->active && a->mode!=MODE_JOIN && (game.won || game.failed)){
      game_restart();round_camera(a);a->round=game.round;a->victory_seen=false;
      menu_open(&a->menu,UI_CLOSED);capture(a,true);
    }
    break;
  case UI_APPLY:
    apply_settings(a, &a->menu.settings, true);
    break;
  case UI_RESUME:
    if (net_finished(a->net)) {
      menu_open(&a->menu, UI_INGAME);
      snprintf(a->menu.message, sizeof a->menu.message,
               "Verbindung beendet. Bitte den Einsatz verlassen.");
    } else
      capture(a, true);
    break;
  case UI_END_SESSION:
    end_session(a);
    break;
  case UI_EXIT:
    running = 0;
    break;
  default:
    break;
  }
}
static SDL_Rect destination(const App *a) {
  int w, h;
  ff_window_size(a->window, &w, &h);
  SDL_Rect result = {0, 0, w, h};
  if (w * a->view.h > h * a->view.w) {
    result.w = h * a->view.w / a->view.h;
    result.x = (w - result.w) / 2;
  } else {
    result.h = w * a->view.h / a->view.w;
    result.y = (h - result.h) / 2;
  }
  return result;
}
static void event(App *a, const FFEvent *e, bool *block_input) {
  if (e->type == FF_QUIT) {
    running = 0;
    return;
  }
  if (e->type == FF_WINDOWEVENT && e->data.window.event == FF_FOCUS_LOST) {
    if (a->active && a->menu.page == UI_CLOSED)
      menu_open(&a->menu, UI_INGAME);
    capture(a, false);
    *block_input = true;
  }
  if (a->menu.page != UI_CLOSED) {
    int mx = -100, my = -100;
    if (e->type == FF_MOUSEBUTTONDOWN || e->type == FF_MOUSEMOTION) {
      SDL_Rect r = destination(a);
      int x = e->type == FF_MOUSEMOTION ? e->data.motion.x : e->data.button.x,
          y = e->type == FF_MOUSEMOTION ? e->data.motion.y : e->data.button.y;
      if (r.w > 0 && r.h > 0 && x >= r.x && y >= r.y && x < r.x + r.w &&
          y < r.y + r.h) {
        mx = (x - r.x) * a->view.w / r.w;
        my = (y - r.y) * a->view.h / r.h;
      }
    }
    UiPage previous = a->menu.page;
    UiAction command = menu_event(&a->menu, e, &a->view, mx, my);
    if ((a->menu.page==UI_SETTINGS || a->menu.page==UI_AUDIO) !=
        (previous==UI_SETTINGS || previous==UI_AUDIO))
      a->menu.settings = a->settings;
    action(a, command);
    *block_input = true;
    return;
  }
  if (e->type == FF_MOUSEMOTION && a->captured) {
    float sensitivity = .0025f * a->settings.sensitivity /
                        a->view.zoom;
    a->yaw -= e->data.motion.xrel * sensitivity;
    a->pitch +=
        e->data.motion.yrel * sensitivity * (a->settings.invert ? 1 : -1);
  }
  if (e->type == FF_MOUSEBUTTONDOWN && a->captured &&
      e->data.button.button == SDL_BUTTON_RIGHT)
    scope_toggle(a);
  if(e->type==FF_MOUSEWHEEL) {
    int id=net_id(a->net);Actor *actor=&game.actors[id>=0?id:0];
    if(a->scoped){a->scope=(int)clampf(a->scope+(e->data.wheel.y>0?1:-1),0,actor->weapon==W_HEAVY?4:3);view_zoom(&a->view,weapon_zoom(actor->weapon,a->scope));}
    else {int direction=e->data.wheel.y>0?-1:1;for(int tries=0;tries<4;tries++){a->slot=(a->slot+direction+4)%4;if(inventory_weapon(actor,a->slot)>=0)break;}}
  }
  if (e->type == FF_MOUSEBUTTONDOWN && !a->captured) {
    capture(a, true);
    *block_input = true;
  }
  if (e->type != FF_KEYDOWN || e->data.key.repeat)
    return;
  switch (e->data.key.keysym.sym) {
  case SDLK_ESCAPE:
    menu_open(&a->menu, UI_INGAME);
    capture(a, false);
    *block_input = true;
    break;
  case SDLK_1:case SDLK_2:case SDLK_3:case SDLK_4:
    a->slot=(int)(e->data.key.keysym.sym-SDLK_1);a->scoped=false;view_zoom(&a->view,1);break;
  case SDLK_c:
    a->stance=a->stance==KNEEL?STAND:KNEEL;
    break;
  case SDLK_x:
    a->stance=a->stance==LIE?STAND:LIE;
    break;
  case SDLK_z:
    scope_toggle(a);
    break;
  case SDLK_PLUS:
  case SDLK_EQUALS:
  case SDLK_MINUS:
    if (a->scoped) {
      a->scope = (int)clampf(
          (float)(a->scope + (e->data.key.keysym.sym == SDLK_MINUS ? -1 : 1)),
          0, 4);
      view_zoom(&a->view,weapon_zoom(game.actors[net_id(a->net)>=0?net_id(a->net):0].weapon,a->scope));
    }
    break;
  case SDLK_F11: {
    Settings s = a->settings;
    s.fullscreen = !s.fullscreen;
    apply_settings(a, &s, true);
    break;
  }
  case SDLK_F5: {
    Settings s = a->settings;
    s.width = a->view.w == 640    ? 800
              : a->view.w == 800  ? 960
              : a->view.w == 960  ? 1280
              : a->view.w == 1280 ? 1920
                                  : 640;
    s.height = s.width == 640 ? 480 : s.width == 800 ? 600 : s.width * 9 / 16;
    apply_settings(a, &s, true);
    break;
  }
  default:
    break;
  }
}
static int scope_self_test(void) {
  Game saved = game;
  memset(&game, 0, sizeof game);
  game.actors[0] = (Actor){.active = 1, .hp = 100, .weapon = 1};
  App a;
  memset(&a, 0, sizeof a);
  a.active = a.captured = true;
  a.scope = 1;
  a.settings.sensitivity = 1;
  a.menu.page = UI_CLOSED;
  CHECK(view_init(&a.view, 640, 360));
  bool blocked = false;
  FFEvent e;
  memset(&e, 0, sizeof e);
  e.type=FF_KEYDOWN;e.data.key.keysym.sym=SDLK_c;event(&a,&e,&blocked);CHECK(a.stance==KNEEL);
  e.data.key.repeat=1;event(&a,&e,&blocked);CHECK(a.stance==KNEEL);
  e.data.key.repeat=0;event(&a,&e,&blocked);CHECK(a.stance==STAND);
  e.data.key.keysym.sym=SDLK_x;event(&a,&e,&blocked);CHECK(a.stance==LIE);
  event(&a,&e,&blocked);CHECK(a.stance==STAND);
  e.type = FF_MOUSEBUTTONDOWN;
  e.data.button.button = SDL_BUTTON_RIGHT;
  event(&a, &e, &blocked);
  CHECK(a.scoped && a.view.zoom == 4);
  e.type = FF_MOUSEWHEEL;
  e.data.wheel.y = 1;
  for (int i = 0; i < 10; i++)
    event(&a, &e, &blocked);
  CHECK(a.view.zoom == 12);
  e.type = FF_MOUSEMOTION;
  e.data.motion.xrel = 32;
  e.data.motion.yrel = 0;
  event(&a, &e, &blocked);
  CHECK(fabsf(a.yaw + .08f/12) < .00001f);
  e.type = FF_KEYDOWN;
  e.data.key.repeat = 0;
  e.data.key.keysym.sym = SDLK_z;
  event(&a, &e, &blocked);
  CHECK(!a.scoped && a.view.zoom == 1);
  game.actors[0].weapon = 0;
  event(&a, &e, &blocked);
  CHECK(!a.scoped);
  game.actors[0].weapon = 1;
  game.actors[0].hp = 0;
  event(&a, &e, &blocked);
  CHECK(!a.scoped);
  view_free(&a.view);
  game = saved;
  return 0;
}
static bool post_key(FFKeycode key) {
  FFEvent e;
  memset(&e, 0, sizeof e);
  e.type = FF_KEYDOWN;
  e.data.key.keysym.sym = key;
  return ff_push_event(&e) == 1;
}
typedef struct {
  int stage, wait, expected_width;
  uint32_t tick;
  float x, z;
  bool join;
} UiTest;
static bool ui_script(App *a, UiTest *t) {
  Menu *u = &a->menu;
  switch (t->stage) {
  case 0:
    if (u->page != UI_MAIN)
      return false;
    if (t->join)
      post_key(SDLK_DOWN);
    post_key(SDLK_RETURN);
    break;
  case 1:
    if (t->join) {
      if (u->page != UI_MULTI)
        return false;
      post_key(SDLK_DOWN);
      post_key(SDLK_DOWN);
      post_key(SDLK_DOWN);
      post_key(SDLK_RETURN);
    } else {
      if (u->page != UI_MISSIONS)
        return false;
      post_key(SDLK_DOWN);
      post_key(SDLK_DOWN);
      post_key(SDLK_RETURN);
    }
    break;
  case 2:
    if (!t->join) {
      if (u->mission != 2)
        return false;
      u->selected=MISSION_COUNT;
      post_key(SDLK_RETURN);
    }
    break;
  case 3:
    if (u->page != UI_LOADOUT)
      return false;
    post_key(SDLK_RIGHT);
    if (t->join)
      post_key(SDLK_RIGHT);
    post_key(SDLK_DOWN);
    post_key(SDLK_RIGHT);
    post_key(SDLK_DOWN);
    post_key(SDLK_DOWN);
    post_key(SDLK_DOWN);
    post_key(SDLK_RETURN);
    break;
  case 4: {
    if (t->join && u->page == UI_CONNECTING) {
      if (++t->wait > 300)
        return false;
      return true;
    }
    int id = net_id(a->net);
    if (id < 0)
      id = 0;
    if (!a->active || u->page != UI_CLOSED ||
        game.actors[id].weapon != (t->join ? 2 : 1) || game.actors[id].kit != 1)
      return false;
    if (!t->join && (game.mission != 2 || game.actors[0].ammo != 10 ||
                     game.actors[0].hp != 125))
      return false;
    if (t->join && game.mission != 1)
      return false;
    t->wait = 0;
    if (!t->join)
      post_key(SDLK_z);
    post_key(SDLK_ESCAPE);
    break;
  }
  case 5:
    if (u->page != UI_INGAME || (!t->join && a->view.zoom != 4))
      return false;
    post_key(SDLK_DOWN);
    post_key(SDLK_RETURN);
    break;
  case 6:
    if (u->page != UI_SETTINGS)
      return false;
    t->expected_width = a->view.w == 640    ? 800
                        : a->view.w == 800  ? 960
                        : a->view.w == 960  ? 1280
                        : a->view.w == 1280 ? 1920
                                            : 640;
    post_key(SDLK_DOWN);
    post_key(SDLK_RIGHT);
    for (int i = 0; i < 5; i++)
      post_key(SDLK_DOWN);
    post_key(SDLK_RETURN);
    post_key(SDLK_ESCAPE);
    break;
  case 7: {
    if (u->page != UI_INGAME || a->view.w != t->expected_width ||
        (!t->join && a->view.zoom != 4))
      return false;
    int id = net_id(a->net);
    if (id < 0)
      id = 0;
    if (t->wait == 0) {
      t->tick = game.tick;
      t->x = game.actors[id].x;
      t->z = game.actors[id].z;
    }
    t->wait++;
    if (game.tick <= t->tick + 30) {
      if (t->wait > 1000)
        return false;
      return true;
    }
    Settings saved;
    if (!settings_load(&saved) || saved.width != t->expected_width)
      return false;
    if (game.tick <= t->tick + 10 || fabsf(game.actors[id].x - t->x) > .1f ||
        fabsf(game.actors[id].z - t->z) > .1f)
      return false;
    post_key(SDLK_ESCAPE);
    break;
  }
  case 8:
    if (u->page != UI_CLOSED)
      return false;
    post_key(SDLK_ESCAPE);
    post_key(SDLK_DOWN);
    post_key(SDLK_DOWN);
    post_key(SDLK_RETURN);
    break;
  case 9:
    if (u->page != UI_LEAVE)
      return false;
    post_key(SDLK_RETURN);
    break;
  case 10:
    if (a->active || u->page != UI_MAIN)
      return false;
    post_key(SDLK_DOWN);
    post_key(SDLK_DOWN);
    post_key(SDLK_RETURN);
    break;
  case 11:
    if (u->page != UI_SETTINGS || u->parent != UI_MAIN)
      return false;
    post_key(SDLK_ESCAPE);
    break;
  case 12:
    if (u->page != UI_MAIN)
      return false;
    post_key(SDLK_DOWN);
    post_key(SDLK_DOWN);
    post_key(SDLK_DOWN);
    post_key(SDLK_RETURN);
    break;
  case 13:
    if(u->page!=UI_LICENSE)return false;
    post_key(SDLK_PAGEDOWN);
    post_key(SDLK_RIGHT);
    break;
  case 14:
    if(u->page!=UI_LICENSE || u->license_document!=1)return false;
    post_key(SDLK_ESCAPE);
    break;
  case 15:
    if(u->page!=UI_MAIN)return false;
    for(int i=0;i<4;i++)post_key(SDLK_DOWN);
    post_key(SDLK_RETURN);
    break;
  default:
    return true;
  }
  t->stage++;
  return true;
}
int main(int argc, char **argv) {
  Settings loaded;
  settings_load(&loaded);
  bool no_audio=false;
  bool server = false, host = false, headless = false, autopilot = false,
       self = false, overview = false;
  bool force_menu = false, quick = false, ui_test = false, ui_join = false,
       profile_set = false;
  int port = PORT, frames_limit = 0, render_width = 0, render_height = 0,
      profile = loaded.profile, mission = 0, weapon = 0, kit = 0;
  double seconds = 0;
  int zoom = 1;
  bool north_view = false;
  const char *connect = NULL, *report = NULL, *shot = NULL,
             *map_path = "data/sector-01.dcm.gz";
  for (int i = 1; i < argc; i++) {
    const char *arg = argv[i];
    if (!strcmp(arg, "--server")) {
      server = true;
      headless = true;
    } else if (!strcmp(arg, "--host"))
      host = true;
    else if (!strcmp(arg, "--connect"))
      connect = value(&i, argc, argv);
    else if (!strcmp(arg, "--headless"))
      headless = true;
    else if (!strcmp(arg, "--autopilot"))
      autopilot = true;
    else if (!strcmp(arg, "--overview"))
      overview = true;
    else if (!strcmp(arg, "--self-test"))
      self = true;
    else if (!strcmp(arg, "--menu"))
      force_menu = true;
    else if (!strcmp(arg, "--quickstart"))
      quick = true;
    else if (!strcmp(arg, "--ui-test") || !strcmp(arg, "--ui-test-join")) {
      ui_test = true;
      force_menu = true;
      ui_join = !strcmp(arg, "--ui-test-join");
      seconds = 20;
    } else if (!strcmp(arg, "--port"))
      port = atoi(value(&i, argc, argv));
    else if (!strcmp(arg, "--mission"))
      mission = atoi(value(&i, argc, argv));
    else if (!strcmp(arg, "--zoom"))
      zoom = atoi(value(&i, argc, argv));
    else if (!strcmp(arg, "--north-view"))
      north_view = true;
    else if (!strcmp(arg, "--weapon"))
      weapon = atoi(value(&i, argc, argv));
    else if (!strcmp(arg, "--kit"))
      kit = atoi(value(&i, argc, argv));
    else if (!strcmp(arg, "--frames"))
      frames_limit = atoi(value(&i, argc, argv));
    else if (!strcmp(arg, "--seconds"))
      seconds = atof(value(&i, argc, argv));
    else if (!strcmp(arg, "--map")) {
      map_path = value(&i, argc, argv);map_override=true;
    }
    else if (!strcmp(arg, "--report"))
      report = value(&i, argc, argv);
    else if (!strcmp(arg, "--screenshot"))
      shot = value(&i, argc, argv);
    else if (!strcmp(arg, "--profile")) {
      const char *name = value(&i, argc, argv);
      profile_set = true;
      if (!strcmp(name, "low"))
        profile = 0;
      else if (!strcmp(name, "balanced"))
        profile = 1;
      else if (!strcmp(name, "high"))
        profile = 2;
      else {
        fprintf(stderr, "Profil: low, balanced oder high\n");
        return 2;
      }
    } else if (!strcmp(arg, "--resolution")) {
      const char *name = value(&i, argc, argv);
      render_width = render_height = 0;
      static const int widths[] = {640, 800, 960, 1280, 1920},
                       heights[] = {480, 600, 540, 720, 1080};
      for (int j = 0; j < 5; j++) {
        char label[32];
        snprintf(label, sizeof label, "%dx%d", widths[j], heights[j]);
        if (!strcmp(name, label)) {
          render_width = widths[j];
          render_height = heights[j];
        }
      }
      if (!render_width) {
        fprintf(
            stderr,
            "Aufloesung: 640x480, 800x600, 960x540, 1280x720 oder 1920x1080\n");
        return 2;
      }
    } else if (!strcmp(arg,"--no-audio")) {
      no_audio=true;
    } else if (!strcmp(arg, "--help") || !strcmp(arg, "-h")) {
      usage();
      return 0;
    } else {
      fprintf(stderr, "Unbekannte Option: %s\n", arg);
      return 2;
    }
  }
  bool direct = !force_menu && (server || host || connect || headless ||
                                autopilot || overview || north_view ||
                                zoom > 1 || frames_limit > 0 || quick);
  bool valid_zoom=zoom==1 || (weapon==W_SNIPER && (zoom==2 || zoom==4 || zoom==8 || zoom==12)) ||
      (weapon==W_HEAVY && (zoom==8 || zoom==16 || zoom==24 || zoom==32 || zoom==48));
  if (!valid_zoom || port < 1 || port > 65535 || mission < 0 ||
      mission >= MAX_MISSIONS || weapon < 0 || weapon >= PRIMARY_COUNT ||
      kit < 0 || kit >= KIT_COUNT || ((server || host) && connect) ||
      (server && host) || (!isfinite(seconds) || seconds < 0) ||
      frames_limit < 0 ||
      (force_menu && (headless || server || host || connect)) ||
      (overview && (server || host || connect)) ||
      (connect && strlen(connect) >= 128) ||
      (ui_test && !getenv("FRANKENFORCE_CONFIG"))) {
    fprintf(stderr,
            "Ungueltige Optionen; UI-Tests benoetigen FRANKENFORCE_CONFIG.\n");
    return 2;
  }
  if (direct && !profile_set)
    profile = 1;
  Settings settings = loaded;
  if (profile_set || direct)
    settings_profile(&settings, profile);
  if (render_width) {
    settings.width = render_width;
    settings.height = render_height;
  }
  if (direct || ui_test)
    settings.fullscreen = 0;
  if (SDL_Init(SDL_INIT_TIMER | ((headless || self) ? 0 : SDL_INIT_VIDEO)) <
      0) {
    fprintf(stderr, "SDL: %s\n", SDL_GetError());
    return 1;
  }
  if (!map_load(map_path)) {
    SDL_Quit();
    return 1;
  }
  if (!missions_load("missions/index.txt")) { map_free(); SDL_Quit(); return 1; }
  if(mission>=MISSION_COUNT){fprintf(stderr,"Mission ungueltig.\n");map_free();SDL_Quit();return 2;}
  if (self) {
    int result = self_test();
    map_free();
    SDL_Quit();
    return result;
  }
  if (!headless && !visuals_load()) {
    map_free();
    SDL_Quit();
    return 1;
  }
  if (!headless && !no_audio) {
    audio_init();audio_configure(settings.sound_volume,settings.music_volume,settings.voice_volume,settings.midi_output);
  }
  App app;
  memset(&app, 0, sizeof app);
  app.settings = settings;
  menu_init(&app.menu, &settings);
  app.menu.mission = mission;
  app.menu.weapon = weapon;
  app.menu.kit = kit;
  app.menu.mode = connect ? MODE_JOIN : host ? MODE_HOST : MODE_SINGLE;
  if (connect)
    snprintf(app.menu.address, sizeof app.menu.address, "%s", connect);
  snprintf(app.menu.port, sizeof app.menu.port, "%d", port);
  if (!headless) {
    app.window =
        ff_create_window("Frankenforce", settings.width, settings.height);
    if (!app.window || !view_init(&app.view, settings.width, settings.height)) {
      fprintf(stderr, "Fenster: %s\n", SDL_GetError());
      if (app.window)
        ff_destroy_window(app.window);
      map_free();
      SDL_Quit();
      return 1;
    }
    view_distance(&app.view, settings.profile == 0 ? 1200 : 1700);
    if (settings.fullscreen && ff_fullscreen(app.window, true) < 0)
      app.settings.fullscreen = app.menu.settings.fullscreen = 0;
    ff_stop_text();
  }
  if (server) {
    game_init_mission(mission);
    app.net = net_server(port);
    if (!app.net) {
      map_free();
      SDL_Quit();
      return 1;
    }
    app.active = true;
    app.mode = MODE_HOST;
    menu_open(&app.menu, UI_CLOSED);
  } else if (direct && !start_session(&app)) {
    fprintf(stderr, "%s\n", app.menu.message);
    view_free(&app.view);
    if (app.window)
      ff_destroy_window(app.window);
    map_free();
    SDL_Quit();
    return 1;
  }
  if (north_view) {
    app.yaw = PI;
    app.pitch = .01f;
  }
  if (zoom > 1 && app.view.surface) {
    app.scoped = true;
    for (app.scope = 0; app.scope<4 && weapon_zoom(weapon,app.scope) < zoom; app.scope++) {
    }
    view_zoom(&app.view, (float)zoom);
  }
  signal(SIGINT, stop);
  signal(SIGTERM, stop);
  double start = game_ticks() / 1000., last = start, accumulator = 0;
  float frame_period = 1.f / 60;
  int frames = 0, exit_code = 0, peak_players = 0;
  bool text_active = false;
  unsigned captured_pages = 0;
  UiTest test = {0};
  test.join = ui_join;
  while (running) {
    double now = game_ticks() / 1000., dt = now - last;
    last = now;
    if (seconds > 0 && now - start >= seconds)
      break;
    if (dt > .25)
      dt = .25;
    bool block_input = app.menu.page != UI_CLOSED;
    if (ui_test && !ui_script(&app, &test)) {
      fprintf(stderr, "UI TEST FAIL stage=%d page=%d\n", test.stage,
              app.menu.page);
      exit_code = 1;
      break;
    }
    FFEvent e;
    while (!headless && ff_poll_event(&e)) {
      if (app.menu.page == UI_CLOSED && e.type == FF_KEYDOWN &&
          !e.data.key.repeat) {
        if (e.data.key.keysym.sym == SDLK_F1)
          app.help = !app.help;
        if (e.data.key.keysym.sym == SDLK_m)
          app.tactical = !app.tactical;
      }
      event(&app, &e, &block_input);
    }
    if (!running)
      break;
    if (app.window && text_active != app.menu.editing) {
      text_active = app.menu.editing;
      if (text_active)
        ff_start_text();
      else
        ff_stop_text();
    }
    Input input = {.yaw = app.yaw, .pitch = app.pitch};
    if(app.active)input.buttons|=SELECT_SLOT|((unsigned)app.slot<<SLOT_SHIFT);
    if(app.active)input.buttons|=app.stance==LIE?PRONE:app.stance==KNEEL?CROUCH:0;
    if (app.active && app.menu.page == UI_CLOSED && app.captured &&
        !block_input) {
      const uint8_t *keys = ff_keyboard();
      if (!headless) {
        app.yaw += (keys[FF_KEY_LEFT] - keys[FF_KEY_RIGHT]) * (float)dt * 1.6f /
                   app.view.zoom;
        app.pitch +=
            (keys[FF_KEY_UP] - keys[FF_KEY_DOWN]) * (float)dt / app.view.zoom;
        input.forward = (float)(keys[FF_KEY_W] - keys[FF_KEY_S]);
        input.strafe = (float)(keys[FF_KEY_D] - keys[FF_KEY_A]);
        if (keys[FF_KEY_LSHIFT])
          input.buttons |= SPRINT;
        if (keys[FF_KEY_SPACE])
          input.buttons |= JUMP;
        if (keys[FF_KEY_R])
          input.buttons |= RELOAD;
        if (keys[FF_KEY_E])
          input.buttons |= INTERACT;
        if (!(SDL_GetMouseState(NULL, NULL) & SDL_BUTTON(SDL_BUTTON_LEFT)))
          app.release_mouse = false;
        if (!app.release_mouse &&
            (SDL_GetMouseState(NULL, NULL) & SDL_BUTTON(SDL_BUTTON_LEFT)))
          input.buttons |= FIRE;
      }
      if (autopilot) {
        app.yaw = 0;
        app.pitch = 0;
        input.forward = 1;
        input.buttons = SPRINT;
      }
    }
    app.yaw = remainderf(app.yaw, 2 * PI);
    app.pitch = clampf(app.pitch, -.9f, .9f);
    input.yaw = app.yaw;
    input.pitch = app.pitch;
    if (app.active) {
      net_poll(app.net, input);
      int id = net_id(app.net), local = id >= 0 ? id : 0;
      if (!server)
        game.actors[local].input = input;
      if (net_finished(app.net) && app.menu.page == UI_CLOSED) {
        menu_open(&app.menu, UI_INGAME);
        capture(&app, false);
      }
      if (app.menu.page == UI_CONNECTING && net_connected(app.net)) {
        menu_open(&app.menu, UI_CLOSED);
        capture(&app, true);
      }
      accumulator += dt;
      while (accumulator >= STEP) {
        if (app.mode != MODE_JOIN) {
          game_step(STEP);
          net_tick(app.net, STEP);
        } else {
          game.time += STEP;
          game_animate(STEP);
        }
        accumulator -= STEP;
      }
    } else
      accumulator = 0;
    mission_result(&app);
    if (!headless && !no_audio) {
      const Settings *sound=(app.menu.page==UI_SETTINGS || app.menu.page==UI_AUDIO)?&app.menu.settings:&app.settings;
      audio_configure(sound->sound_volume,sound->music_volume,sound->voice_volume,sound->midi_output);
      int listener=net_id(app.net);if (listener<0) listener=0;
      audio_tick(listener,app.active,app.menu.page,app.menu.selected,(float)dt);
    }
    int active_players = 0;
    for (int i = 0; i < PLAYERS; i++)
      active_players += game.actors[i].active;
    if (active_players > peak_players)
      peak_players = active_players;
    if (app.window && app.view.surface) {
      if (app.active) {
        int id = net_id(app.net), local = id >= 0 ? id : 0;
        Actor saved = game.actors[local];
        if(saved.hp<=0)app.stance=STAND;
        float alpha = 1 - expf(-(float)dt * 25);
        if (hypotf(saved.x - app.camera_x, saved.z - app.camera_z) > 10)
          alpha = 1;
        app.camera_x += (saved.x - app.camera_x) * alpha;
        app.camera_z += (saved.z - app.camera_z) * alpha;
        app.camera_y += (saved.y - app.camera_y) * alpha;
        game.actors[local].x = app.camera_x;
        game.actors[local].z = app.camera_z;
        game.actors[local].y = app.camera_y + (overview ? 90 : 0);
        if (dt > 0)
          frame_period = frame_period * .95f + (float)dt * .05f;
        app.view.hide_hud = app.menu.page != UI_CLOSED;
        if (saved.hp <= 0 || !weapon_scoped(saved.weapon) || saved.water_state==WATER_SWIM) {
          app.scoped = false;
          view_zoom(&app.view, 1);
        }
        render(&app.view, local, app.yaw, overview ? -.25f : app.pitch,
               app.tactical, app.help, net_status(app.net), 1 / frame_period);
        game.actors[local] = saved;
      }
      menu_draw(&app.view, &app.menu, net_status(app.net));
      if (ui_test && getenv("FRANKENFORCE_UI_SCREENSHOTS") &&
          app.menu.page != UI_CLOSED &&
          !(captured_pages & (1u << app.menu.page))) {
        char path[1024];
        snprintf(path, sizeof path, "%s/menu-%d.ppm",
                 getenv("FRANKENFORCE_UI_SCREENSHOTS"), app.menu.page);
        save_ppm(&app.view, path);
        captured_pages |= 1u << app.menu.page;
      }
      SDL_Surface *screen = ff_window_surface(app.window);
      if (screen) {
        SDL_Rect r = destination(&app);
        if (r.w != screen->w || r.h != screen->h)
          SDL_FillRect(screen, NULL, 0);
        ff_blit_scaled(app.view.surface, screen, &r);
        ff_update_window(app.window);
      }
    }
    frames++;
    if (frames_limit && frames >= frames_limit)
      break;
    SDL_Delay(!app.active ? 33 : headless ? 2 : 1);
  }
  if (ui_test) {
    if (test.stage < 16) {
      fprintf(stderr, "UI TEST INCOMPLETE stage=%d\n", test.stage);
      exit_code = 1;
    } else
      puts(ui_join ? "UI JOIN TEST PASS: multiplayer, host mission, loadout, "
                     "settings, live menu, disconnect"
                   : "UI TEST PASS: missions, loadout, settings, live menu, "
                     "resume, leave, quit");
  }
  if (shot && app.window)
    save_ppm(&app.view, shot);
  int id = net_id(app.net), local = id >= 0 ? id : 0;
  Actor *a = &game.actors[local];
  View *v = &app.view;
  if (report) {
    char native[1024];
    ff_native_path(native, sizeof native, report);
    FILE *f = fopen(native, "w");
    if (f) {
      int active = 0;
      for (int i = 0; i < PLAYERS; i++)
        active += game.actors[i].active;
      double calls = v->render_calls ? v->render_calls : 1;
      fprintf(
          f,
          "{\"id\":%d,\"connected\":%s,\"tick\":%u,\"players\":%d,\"peers\":%d",
          id, net_connected(app.net) ? "true" : "false", game.tick, active,
          net_peers(app.net));
      fprintf(f,",\"round\":%u,\"round_tick\":%u,\"won\":%s",game.round,game.round_tick,game.won?"true":"false");
      fprintf(
          f, ",\"map_bytes\":%lu,\"view_bytes\":%lu,\"width\":%d,\"height\":%d",
          (unsigned long)map.memory_bytes,
          (unsigned long)(v->pixels ? ((size_t)v->w * v->h * 8 + 256 * 256 * 4 +
                                       (size_t)v->cover_w * v->cover_h *
                                           sizeof(float))
                                    : 0),
          v->w, v->h);
      fprintf(f, ",\"audio_bytes\":%lu,\"audio_backend\":\"%s\"",(unsigned long)audio_bytes(),audio_backend());
      fprintf(f, ",\"visual_bytes\":%lu,\"face\":%d,\"water_state\":%d", (unsigned long)visuals_bytes(),app.active?a->face:app.settings.face,app.active?a->water_state:WATER_DRY);
      fprintf(f, ",\"zoom\":%.0f,\"peak_players\":%d,\"mouse_captured\":%s",
              v->zoom, peak_players, app.captured ? "true" : "false");
      fprintf(f,
              ",\"terrain_ms\":%.3f,\"building_ms\":%.3f,\"sprite_ms\":%.3f,"
              "\"ui_ms\":%.3f",
              v->terrain_ms / calls, v->building_ms / calls,
              v->sprite_ms / calls, v->ui_ms / calls);
      fprintf(f,
              ",\"x\":%.3f,\"z\":%.3f,\"distance\":%.3f,\"frames\":%d,"
              "\"seconds\":%.3f",
              a->x, a->z,
              app.active ? hypotf(a->x - game.spawn_x, a->z - game.spawn_z) : 0,
              frames, game_ticks() / 1000. - start);
      fprintf(
          f,
          ",\"session_active\":%s,\"menu_page\":%d,\"mission\":%d,\"weapon\":%"
          "d,\"kit\":%d,\"ammo\":%d,\"hp\":%.2f,\"ui_test_stage\":%d",
          app.active ? "true" : "false", app.menu.page, game.mission, a->weapon,
          a->kit, a->ammo, a->hp, test.stage);
      fprintf(f,",\"goal_count\":%d,\"object_count\":%d,\"failed\":%d,\"goals\":[",game.goal_count,game.object_count,game.failed);
      for(int k=0;k<game.goal_count;k++)fprintf(f,"%s%d",k?",":"",game.objectives[k].done);
      fputs("],\"objects\":[",f);
      for(int k=0;k<game.object_count;k++){ObjectState*o=&game.objects[k];fprintf(f,"%s{\"x\":%.3f,\"z\":%.3f,\"hp\":%.2f,\"state\":%d,\"uses\":%d}",k?",":"",o->x,o->z,o->hp,o->state,o->uses);}
      fputs("]}\n",f);
      fclose(f);
    } else
      perror(report);
  }
  printf("EXIT tick=%u player=%d position=%.2f,%.2f frames=%d\n", game.tick, id,
         a->x, a->z, frames);
  audio_close();
  net_close(app.net);
  view_free(&app.view);
  if (app.window)
    ff_destroy_window(app.window);
  map_free();
  SDL_Quit();
  return exit_code;
}

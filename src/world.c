#include "game.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
const Weapon weapons[WEAPON_COUNT] = {
 {"STURMGEWEHR","30 Schuss / 5 Reservemagazine",30,.16f,40,650,1.8f,850,140,5},
 {"PRAEZISIONSGEWEHR","Zielfernrohr 2-12X / 3 Reservemagazine",10,.60f,85,1100,2.4f,780,190,3},
 {"MASCHINENPISTOLE","40 Schuss / 4 Reservemagazine",40,.085f,22,300,1.5f,380,95,4},
 {"SCHWERES PRAEZISIONSGEWEHR","Halbautomatisch / 8-48X / 2 Reservemagazine",10,.95f,120,1600,3.8f,850,500,2},
 {"PISTOLE","15 Schuss / 3 Reservemagazine",15,.24f,24,120,1.5f,340,65,3},
 {"SPLITTERGRANATE","Wurf / 3 Sekunden Zuender",1,.9f,100,45,0,15,160,0},
 {"RAUCHGRANATE","Wurf / 20 Sekunden Sichtschutz",1,.9f,0,40,0,14,30,0},
 {"MESSER","Nahkampf / keine Munition",1,.65f,100,1.8f,0,0,4,0}};
const Kit kits[KIT_COUNT] = {
 {"FELDAUSRUESTUNG","Beweglich / normale Regeneration",100,1,1.1f},
 {"SCHUTZWESTE","125 Lebenspunkte / langsamer",125,.85f,.6f},
 {"SANITAETSPAKET","Schnellere Regeneration nach Treffern",100,.95f,3.0f},
 {"MUNITIONSPAKET","Doppelte Reserven / keine Heilung / langsamer",100,.90f,0}};
bool weapon_scoped(int weapon){return weapon==W_SNIPER || weapon==W_HEAVY;}
float weapon_zoom(int weapon,int level){static const float regular[]={2,4,8,12,12},heavy[]={8,16,24,32,48};return (weapon==W_HEAVY?heavy:regular)[(int)clampf(level,0,4)];}
int inventory_weapon(const Actor *a,int slot){return slot==SLOT_PRIMARY?a->primary:slot==SLOT_SECONDARY?(a->secondary==0?W_PISTOL:a->secondary==1?W_SMG:-1):slot==SLOT_UTILITY?(a->utility==0?W_FRAG:a->utility==1?W_SMOKE:-1):W_KNIFE;}
int inventory_reserve(const Actor *a){return a->inventory_ready?a->reserve[a->slot]:0;}
void inventory_init(Actor *a) {
  a->primary=a->weapon<PRIMARY_COUNT?a->weapon:0;a->slot=0;a->inventory_ready=true;
  for(int slot=0;slot<4;slot++) {
    int weapon=inventory_weapon(a,slot);a->loaded[slot]=a->reserve[slot]=0;if(weapon<0)continue;
    int count=(a->kit==3?2:1)*weapons[weapon].magazines;
    if(slot==SLOT_PRIMARY)count+=(a->secondary==2)+(a->utility==2);
    a->loaded[slot]=weapon==W_KNIFE?1:slot==SLOT_UTILITY?(a->kit==3?5:3):weapons[weapon].magazine;
    if(weapon==W_SMOKE)a->loaded[slot]=a->kit==3?4:2;
    a->reserve[slot]=slot<2?count*weapons[weapon].magazine:0;
  }
  a->weapon=a->primary;a->ammo=a->loaded[0];
}
void inventory_select(Actor *a,int slot) {
  if(!a->inventory_ready || slot<0 || slot>3 || slot==a->slot || inventory_weapon(a,slot)<0)return;
  a->loaded[a->slot]=a->ammo;a->slot=slot;a->weapon=inventory_weapon(a,slot);a->ammo=a->loaded[slot];a->reload=0;a->shot_anim=a->flash=0;
}
Map map;
Game game;
uint64_t game_ticks(void) {
  static uint32_t previous;
  static uint64_t epoch;
  uint32_t ticks = SDL_GetTicks();
  if (ticks < previous)
    epoch += (UINT64_C(1) << 32);
  previous = ticks;
  return epoch + ticks;
}
static uint32_t le32(const unsigned char *p) {
  return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 |
         (uint32_t)p[3] << 24;
}
static float le_float(const unsigned char *p) {
  uint32_t u = le32(p);
  float v;
  memcpy(&v, &u, 4);
  return v;
}
static double le_double(const unsigned char *p) {
  uint64_t u = 0;
  double v;
  int i;
  for (i = 0; i < 8; i++)
    u |= (uint64_t)p[i] << (8 * i);
  memcpy(&v, &u, 8);
  return v;
}
static void *allocate(size_t bytes) {
  void *p = calloc(1, bytes ? bytes : 1);
  if (p)
    map.memory_bytes += bytes;
  return p;
}
static bool read_crc(gzFile f, void *p, unsigned n) {
  if (gzread(f, p, n) != (int)n)
    return false;
  map.hash = (uint32_t)crc32(map.hash, p, n);
  return true;
}
void world_face_normal(Face *f) {
  float ax = f->v[1].x - f->v[0].x, ay = f->v[1].y - f->v[0].y,
        az = f->v[1].z - f->v[0].z;
  float bx = f->v[2].x - f->v[0].x, by = f->v[2].y - f->v[0].y,
        bz = f->v[2].z - f->v[0].z;
  float nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx,
        len = sqrtf(nx * nx + ny * ny + nz * nz);
  if (len < .00001f) {
    f->nx = f->ny = f->nz = f->shade = 0;
    return;
  }
  f->nx = nx / len;
  f->ny = ny / len;
  f->nz = nz / len;
  f->plane = f->nx * f->v[0].x + f->ny * f->v[0].y + f->nz * f->v[0].z;
  f->shade =
      .70f + .30f * fmaxf(0, -.45f * f->nx + .78f * f->ny - .43f * f->nz);
}
static bool build_indices(void) {
  size_t cells = (size_t)map.n * map.n;
  map.block_n = (int)(map.extent / 32);
  size_t blocks = (size_t)map.block_n * map.block_n, refs = 0;
  map.block_max = allocate(blocks * sizeof(float));
  map.building_heads = allocate(blocks * sizeof(int32_t));
  if (!map.block_max || !map.building_heads)
    return false;
  for (size_t i = 0; i < blocks; i++)
    map.building_heads[i] = -1;
  for (uint32_t i = 0; i < map.building_count; i++) {
    Building *b = &map.buildings[i];
    int x0 = (int)clampf(b->xmin / 32, 0, map.block_n - 1),
        z0 = (int)clampf(b->zmin / 32, 0, map.block_n - 1);
    int x1 = (int)clampf(b->xmax / 32, 0, map.block_n - 1),
        z1 = (int)clampf(b->zmax / 32, 0, map.block_n - 1);
    refs += (size_t)(x1 - x0 + 1) * (z1 - z0 + 1);
  }
  if (refs > 1000000)
    return false;
  map.base_refs=map.ref_capacity=(uint32_t)refs;
  map.building_refs = allocate(refs * sizeof(BuildingRef));
  if (!map.building_refs)
    return false;
  size_t ref = 0;
  for (uint32_t i = 0; i < map.building_count; i++) {
    Building *b = &map.buildings[i];
    int x0 = (int)clampf(b->xmin / 32, 0, map.block_n - 1),
        z0 = (int)clampf(b->zmin / 32, 0, map.block_n - 1);
    int x1 = (int)clampf(b->xmax / 32, 0, map.block_n - 1),
        z1 = (int)clampf(b->zmax / 32, 0, map.block_n - 1);
    for (int z = z0; z <= z1; z++)
      for (int x = x0; x <= x1; x++) {
        int cell = z * map.block_n + x;
        map.building_refs[ref] = (BuildingRef){i, map.building_heads[cell]};
        map.building_heads[cell] = (int32_t)ref++;
      }
  }
  for (int bz = 0; bz < map.block_n; bz++)
    for (int bx = 0; bx < map.block_n; bx++) {
      uint16_t maximum = 0;
      int x0 = bx * 16 - 1, z0 = bz * 16 - 1, x1 = (bx + 1) * 16 + 1,
          z1 = (bz + 1) * 16 + 1;
      if (x0 < 0)
        x0 = 0;
      if (z0 < 0)
        z0 = 0;
      if (x1 > map.n)
        x1 = map.n;
      if (z1 > map.n)
        z1 = map.n;
      for (int z = z0; z < z1; z++)
        for (int x = x0; x < x1; x++)
          if (map.ground[z * map.n + x] > maximum)
            maximum = map.ground[z * map.n + x];
      map.block_max[bz * map.block_n + bx] = maximum * .01f;
    }
  /* Reorder once into 32 m cells: no per-frame tree sorting or height queries.
   */
  size_t patches = (size_t)map.block_n * map.block_n;
  map.forest = allocate(patches * sizeof(ForestPatch));
  map.tree_ground = allocate((size_t)map.tree_count * sizeof(float));
  Tree *ordered = malloc((size_t)(map.tree_count + 1) * sizeof(Tree));
  if (!map.forest || !map.tree_ground || !ordered) {
    free(ordered);
    return false;
  }
  memset(map.forest, 0, patches * sizeof(ForestPatch));
  for (uint32_t i = 0; i < map.tree_count; i++) {
    int x = (int)clampf(map.trees[i].x / 32, 0, map.block_n - 1),
        z = (int)clampf(map.trees[i].z / 32, 0, map.block_n - 1);
    map.forest[z * map.block_n + x].count++;
  }
  uint32_t first = 0;
  for (size_t i = 0; i < patches; i++) {
    ForestPatch *p = &map.forest[i];
    p->first = first;
    first += p->count;
    p->count = 0;
    p->low = 10000;
  }
  for (uint32_t i = 0; i < map.tree_count; i++) {
    Tree t = map.trees[i];
    int x = (int)clampf(t.x / 32, 0, map.block_n - 1),
        z = (int)clampf(t.z / 32, 0, map.block_n - 1);
    ForestPatch *p = &map.forest[z * map.block_n + x];
    uint32_t index = p->first + p->count++;
    ordered[index] = t;
    float y = ground_at(t.x, t.z);
    map.tree_ground[index] = y;
    p->low = fminf(p->low, y);
    p->high = fmaxf(p->high, y + t.size);
    if (t.variant >= 3 && t.variant < 16) p->garden = true;
    if(t.variant>=16)p->mature=true;
  }
  memcpy(map.trees, ordered, (size_t)map.tree_count * sizeof(Tree));
  free(ordered);
  map.mip_count = 1;
  map.mips[0] = (TerrainMip){map.ground, map.color, map.n, 1};
  (void)cells;
  for (int level = 1; level < 8; level++) {
    TerrainMip *prev = &map.mips[level - 1], *m = &map.mips[level];
    m->n = prev->n / 2;
    m->shift = level + 1;
    size_t n = (size_t)m->n * m->n;
    m->height = allocate(n * 2);
    m->color = allocate(n * 2);
    map.mip_count = level + 1;
    if (!m->height || !m->color)
      return false;
    for (int y = 0; y < m->n; y++)
      for (int x = 0; x < m->n; x++) {
        int a = y * 2 * prev->n + x * 2, b = a + prev->n;
        m->height[y * m->n + x] =
            (uint16_t)(((uint32_t)prev->height[a] + prev->height[a + 1] +
                        prev->height[b] + prev->height[b + 1] + 2) /
                       4);
        uint32_t c0 = prev->color[a], c1 = prev->color[a + 1],
                 c2 = prev->color[b], c3 = prev->color[b + 1];
        unsigned r =
            ((c0 >> 11) + (c1 >> 11) + (c2 >> 11) + (c3 >> 11) + 2) / 4;
        unsigned g = (((c0 >> 5) & 63) + ((c1 >> 5) & 63) + ((c2 >> 5) & 63) +
                      ((c3 >> 5) & 63) + 2) /
                     4;
        unsigned blue = ((c0 & 31) + (c1 & 31) + (c2 & 31) + (c3 & 31) + 2) / 4;
        m->color[y * m->n + x] = (uint16_t)(r << 11 | g << 5 | blue);
      }
  }
  return true;
}
bool map_load(const char *path) {
  if(strlen(path)>=sizeof map.path)return false;
  char native[1024];
  ff_native_path(native, sizeof native, path);
  gzFile f = gzopen(native, "rb");
  unsigned char h[72];
  bool ok = true;
  if (!f) {
    fprintf(stderr, "Karte fehlt: %s\n", path);
    return false;
  }
  map.hash = 0;map.ferry_building=-1;
  if (!read_crc(f, h, 72) || (memcmp(h, "DCMAP005", 8) && memcmp(h, "DCMAP006", 8) && memcmp(h, "DCMAP007", 8) && memcmp(h, "DCMAP008", 8) && memcmp(h, "DCMAP009", 8) && memcmp(h, "DCMAP010", 8) && memcmp(h, "DCMAP011", 8) && memcmp(h,"DCMAP012",8) && memcmp(h,"DCMAP013",8) && memcmp(h,"DCMAP014",8) && memcmp(h,"DCMAP015",8))) {
    fprintf(stderr, "Ungueltige Karte. Ein passendes vorgefertigtes Kartenpaket wird benoetigt.\n");
    gzclose(f);
    return false;
  }
  bool surveyed_format = !memcmp(h, "DCMAP007", 8) || !memcmp(h, "DCMAP008", 8) || !memcmp(h, "DCMAP009", 8) || !memcmp(h, "DCMAP010", 8) || !memcmp(h, "DCMAP011", 8) || !memcmp(h,"DCMAP012",8) || !memcmp(h,"DCMAP013",8) || !memcmp(h,"DCMAP014",8) || !memcmp(h,"DCMAP015",8);
  map.n = (int)le32(h + 8);
  map.cell = (float)le_double(h + 12);
  map.west = le_double(h + 20);
  map.north = le_double(h + 28);
  map.lat = le_double(h + 36);
  map.lon = le_double(h + 44);
  map.spawn_x = (float)le_double(h + 52);
  map.spawn_z = (float)le_double(h + 60);
  map.tree_count = le32(h + 68);
  if (map.n != 2048 || map.cell != 2 || map.tree_count > 200000) {
    gzclose(f);
    return false;
  }
  map.extent = map.n * map.cell;
  size_t n = (size_t)map.n * map.n;
  map.ground = allocate(n * 2);
  map.color = allocate(n * 2);
  map.kind = allocate(n);
  map.trees = allocate((size_t)map.tree_count * sizeof(Tree));
  ok = map.ground && map.color && map.kind && map.trees;
  if (ok)
    ok = read_crc(f, map.ground, (unsigned)n * 2) &&
         read_crc(f, map.color, (unsigned)n * 2) &&
         read_crc(f, map.kind, (unsigned)n);
  uint16_t endian = 1;
  if (ok && *(uint8_t *)&endian != 1)
    for (size_t i = 0; i < n; i++) {
      map.ground[i] = SDL_SwapLE16(map.ground[i]);
      map.color[i] = SDL_SwapLE16(map.color[i]);
    }
  for (uint32_t i = 0; i < map.tree_count && ok; i++) {
    unsigned char t[16];
    ok = read_crc(f, t, 16);
    if (!ok)
      break;
    Tree *tree = &map.trees[i];
    *tree = (Tree){le_float(t), le_float(t + 4), le_float(t + 8), le32(t + 12)};
    if (!isfinite(tree->x) || !isfinite(tree->z) || !isfinite(tree->size) ||
        tree->x < 0 || tree->z < 0 || tree->x > map.extent ||
        tree->z > map.extent || tree->size < 1 || tree->size > 50)
      ok = false;
  }
  unsigned char count[4];
  if (ok)
    ok = read_crc(f, count, 4);
  if (ok) {
    map.building_count = le32(count);
    if (map.building_count > MAX_BUILDINGS)
      ok = false;
  }
  if (ok) {
    map.buildings = allocate((size_t)map.building_count * sizeof(Building));
    if (!map.buildings)
      ok = false;
  }
  size_t total_faces = 0, total_points = 0;
  for (uint32_t i = 0; i < map.building_count && ok; i++) {
    unsigned char header[44];
    if (!read_crc(f, header, 44)) {
      ok = false;
      break;
    }
    Building *b = &map.buildings[i];
    b->base = le_float(header);
    b->eaves = le_float(header + 4);
    b->rise = le_float(header + 8);
    b->ux = le_float(header + 12);
    b->uz = le_float(header + 16);
    b->middle = le_float(header + 20);
    b->half = le_float(header + 24);
    b->color = le32(header + 28);
    b->variant = le32(header + 32);
    if (!surveyed_format) b->variant &= ~SURVEYED_GEOMETRY;
    if (BUILDING_STYLE(b) > RAIL) { ok = false; break; }
    b->point_count = le32(header + 36);
    b->face_count = le32(header + 40);
    if (!isfinite(b->base) || !isfinite(b->eaves) || !isfinite(b->rise) ||
        !isfinite(b->ux) || !isfinite(b->uz) || !isfinite(b->middle) ||
        !isfinite(b->half) || b->base < 0 || b->eaves < b->base ||
        b->eaves + b->rise > 655 || b->rise < 0 || b->half <= 0 ||
        fabsf(b->ux * b->ux + b->uz * b->uz - 1) > .01f || b->point_count < 3 ||
        b->point_count > 2048 || b->face_count > 16384) {
      ok = false;
      break;
    }
    total_points += b->point_count;
    total_faces += b->face_count;
    if (total_faces > 500000 || total_points > 150000) {
      ok = false;
      break;
    }
    b->points = allocate((size_t)b->point_count * sizeof(Point));
    b->faces = allocate((size_t)b->face_count * sizeof(Face));
    if (!b->points || !b->faces) {
      ok = false;
      break;
    }
    b->xmin = b->zmin = 1e9f;
    b->xmax = b->zmax = -1e9f;
    for (uint32_t j = 0; j < b->point_count && ok; j++) {
      unsigned char data[8];
      if (!read_crc(f, data, 8)) {
        ok = false;
        break;
      }
      Point p = {le_float(data), le_float(data + 4)};
      b->points[j] = p;
      if (!isfinite(p.x) || !isfinite(p.z) || fabsf(p.x) > 8192 ||
          fabsf(p.z) > 8192) {
        ok = false;
        break;
      }
      b->xmin = fminf(b->xmin, p.x);
      b->xmax = fmaxf(b->xmax, p.x);
      b->zmin = fminf(b->zmin, p.z);
      b->zmax = fmaxf(b->zmax, p.z);
    }
    b->cx = (b->xmin + b->xmax) * .5f;
    b->cz = (b->zmin + b->zmax) * .5f;
    b->radius = hypotf(b->xmax - b->xmin, b->zmax - b->zmin) * .5f;
    for (uint32_t j = 0; j < b->face_count && ok; j++) {
      unsigned char data[64];
      if (!read_crc(f, data, 64)) {
        ok = false;
        break;
      }
      Face *face = &b->faces[j];
      face->material = le32(data);
      if (face->material > 5 &&
          !((BUILDING_STYLE(b) == VEHICLE || BUILDING_STYLE(b)==BRIDGE || BUILDING_STYLE(b)==FERRY || BUILDING_STYLE(b)==RAIL || BUILDING_STYLE(b)==INTERIOR) && (face->material & 0xff000000u) == 0x01000000u)) {
        ok = false;
        break;
      }
      for (int k = 0; k < 3; k++) {
        Vertex *v = &face->v[k];
        const unsigned char *p = data + 4 + k * 20;
        *v = (Vertex){le_float(p), le_float(p + 4), le_float(p + 8),
                      le_float(p + 12), le_float(p + 16)};
        if (!isfinite(v->x) || !isfinite(v->y) || !isfinite(v->z) ||
            !isfinite(v->u) || !isfinite(v->v) || fabsf(v->x) > 8192 ||
            fabsf(v->z) > 8192 || v->y < 0 || v->y > 655 ||
            fabsf(v->u) > 20000 || fabsf(v->v) > 20000)
          ok = false;
      }
      world_face_normal(face);
    }
  }
  if(ok && (!memcmp(h,"DCMAP013",8) || !memcmp(h,"DCMAP014",8) || !memcmp(h,"DCMAP015",8))) {
    unsigned char route[32];
    if(!read_crc(f,route,sizeof route))ok=false;
    else {
      map.ferry_building=(int)le32(route);
      for(int k=0;k<7;k++){map.ferry_route[k]=le_float(route+4+k*4);if(!isfinite(map.ferry_route[k]) || map.ferry_route[k]<0 || map.ferry_route[k]>8192)ok=false;}
      if(map.ferry_building<0 || (unsigned)map.ferry_building>=map.building_count || BUILDING_STYLE(&map.buildings[map.ferry_building])!=FERRY || hypotf(map.ferry_route[2]-map.ferry_route[0],map.ferry_route[3]-map.ferry_route[1])<10 || map.ferry_route[5]<1 || map.ferry_route[6]<1)ok=false;
      for(int k=0;k<4;k++)if(map.ferry_route[k]<6 || map.ferry_route[k]>map.extent-6)ok=false;
      if(map.ferry_route[4]>655 || map.ferry_route[5]>20 || map.ferry_route[6]>20)ok=false;
      if(ok){Building *b=&map.buildings[map.ferry_building];
        b->xmin=fminf(map.ferry_route[0],map.ferry_route[2])-6;b->xmax=fmaxf(map.ferry_route[0],map.ferry_route[2])+6;
        b->zmin=fminf(map.ferry_route[1],map.ferry_route[3])-6;b->zmax=fmaxf(map.ferry_route[1],map.ferry_route[3])+6;
        b->cx=(b->xmin+b->xmax)*.5f;b->cz=(b->zmin+b->zmax)*.5f;b->radius=hypotf(b->xmax-b->xmin,b->zmax-b->zmin)*.5f;
      }
    }
  }
  unsigned char extra;
  if (ok && gzread(f, &extra, 1) != 0)
    ok = false;
  if (gzclose(f) != Z_OK)
    ok = false;
  if (!isfinite(map.spawn_x) || !isfinite(map.spawn_z) || map.spawn_x < 0 ||
      map.spawn_x >= map.extent || map.spawn_z < 0 || map.spawn_z >= map.extent)
    ok = false;
  if (ok)
    ok = build_indices();
  if (!ok) {
    fprintf(stderr, "Karte ungueltig, unvollstaendig oder Speicher fehlt.\n");
    map_free();
    return false;
  }
  map.scene_base=map.building_capacity=map.building_count;
  snprintf(map.path,sizeof map.path,"%s",path);
  printf("Karte: %dx%d, %u Objekte, %u Baeume, Karte %08x, Speicher %.2f "
         "MiB\n",
         map.n, map.n, map.building_count, map.tree_count, map.hash,
         map.memory_bytes / 1048576.0);
  return true;
}
bool map_replace(const char *path){
  Map previous=map;memset(&map,0,sizeof map);
  if(!map_load(path)){map_free();map=previous;return false;}
  Map replacement=map;map=previous;map_free();map=replacement;return true;
}
void map_free(void) {
  free(map.ground);
  free(map.color);
  free(map.kind);
  free(map.trees);
  free(map.tree_ground);
  free(map.forest);
  if (map.buildings)
    for (uint32_t i = 0; i < map.building_count; i++) {
      free(map.buildings[i].points);
      free(map.buildings[i].faces);
    }
  free(map.buildings);
  free(map.scene_heads);
  free(map.building_heads);
  free(map.building_refs);
  free(map.block_max);
  for (int i = 1; i < map.mip_count; i++) {
    free(map.mips[i].height);
    free(map.mips[i].color);
  }
  memset(&map, 0, sizeof map);
}
int cell_at(float x, float z) {
  int ix = (int)clampf(x * .5f, 0, map.n - 1),
      iz = (int)clampf(z * .5f, 0, map.n - 1);
  return iz * map.n + ix;
}
float ground_at(float x, float z) {
  float fx = x * .5f - .5f, fz = z * .5f - .5f;
  int ix = (int)floorf(fx), iz = (int)floorf(fz);
  if (ix < 0 || iz < 0 || ix + 1 >= map.n || iz + 1 >= map.n)
    return map.ground[cell_at(x, z)] * .01f;
  float u = fx - ix, v = fz - iz;
  const uint16_t *p = map.ground + iz * map.n + ix;
  return ((p[0] * (1 - u) + p[1] * u) * (1 - v) +
          (p[map.n] * (1 - u) + p[map.n + 1] * u) * v) *
         .01f;
}
int footstep_surface(float x,float z) {
  int kind=map.kind[cell_at(x,z)];
  int material=kind==4?FOOT_WATER:kind==1?FOOT_LEAVES:kind==3?FOOT_STONE:FOOT_GRASS;
  if(!map.building_heads || x<0 || z<0 || x>=map.extent || z>=map.extent)return material;
  int block=((int)z/32)*map.block_n+(int)x/32;
  for(int32_t ref=map.building_heads[block];ref>=0;ref=map.building_refs[ref].next) {
    const Building *b=&map.buildings[map.building_refs[ref].building];
    unsigned style=BUILDING_STYLE(b);
    if((!ground_surface(style) && style!=INTERIOR) || b->point_count<3 || x<b->xmin || x>b->xmax || z<b->zmin || z>b->zmax)continue;
    bool inside=false;
    for(uint32_t i=0,j=b->point_count-1;i<b->point_count;j=i++) {
      Point a=b->points[i],c=b->points[j];
      if((a.z>z)!=(c.z>z) && x<(c.x-a.x)*(z-a.z)/(c.z-a.z)+a.x)inside=!inside;
    }
    if(inside)return style==GRAVEL?FOOT_GRAVEL:FOOT_STONE;
  }
  return material;
}
static bool in_footprint(const Building *b,float x,float z) {
  if(x<b->xmin || x>b->xmax || z<b->zmin || z>b->zmax)return false;
  bool inside=false;
  for(uint32_t i=0,j=b->point_count-1;i<b->point_count;j=i++) {
    Point a=b->points[i],c=b->points[j];
    float cross=(x-a.x)*(c.z-a.z)-(z-a.z)*(c.x-a.x);
    if(fabsf(cross)<.0001f && x>=fminf(a.x,c.x) && x<=fmaxf(a.x,c.x) && z>=fminf(a.z,c.z) && z<=fmaxf(a.z,c.z))return true;
    if((a.z>z)!=(c.z>z) && x<(c.x-a.x)*(z-a.z)/(c.z-a.z)+a.x)inside=!inside;
  }
  return inside;
}
static bool face_above(const Face *f,float x,float z) {
  bool positive=false,negative=false;
  for(int k=0;k<3;k++) {
    Vertex a=f->v[k],b=f->v[(k+1)%3];float cross=(b.x-a.x)*(z-a.z)-(b.z-a.z)*(x-a.x);
    positive|=cross>.0001f;negative|=cross<-.0001f;
  }
  return !(positive && negative);
}
static float building_top(const Building *b,float x,float z) {
  if(BUILDING_STYLE(b)==FERRY)return map.ferry_route[4];
  float height=b->eaves+b->rise*fmaxf(0,1-fabsf(-x*b->uz+z*b->ux-b->middle)/b->half);
  if((b->variant&SURVEYED_GEOMETRY) || (BUILDING_STYLE(b)==BRIDGE || BUILDING_STYLE(b)==MISSION_MESH)) {
    height=b->base;
    for(uint32_t j=0;j<b->face_count;j++) {
      const Face *f=&b->faces[j];
      if(f->ny<=.00001f || (BUILDING_STYLE(b)!=BRIDGE && BUILDING_STYLE(b)!=MISSION_MESH && f->material!=1) || !face_above(f,x,z))continue;
      height=fmaxf(height,(f->plane-f->nx*x-f->nz*z)/f->ny);
    }
  }
  return height;
}
static float building_bottom(const Building *b,float x,float z) {
  if(BUILDING_STYLE(b)!=BRIDGE && BUILDING_STYLE(b)!=MISSION_MESH)return b->base;
  for(uint32_t j=0;j<b->face_count;j++) {
    const Face *f=&b->faces[j];
    if(f->ny<-.1f && face_above(f,x,z))return (f->plane-f->nx*x-f->nz*z)/f->ny;
  }
  return b->base;
}
const Building *building_at(float x,float z,float *height) {
  if(!map.building_heads || x<0 || z<0 || x>=map.extent || z>=map.extent)return NULL;
  const Building *hit=NULL;float highest=0;
  int block=((int)z/32)*map.block_n+(int)x/32;
  for(int32_t ref=map.building_heads[block];ref>=0;ref=map.building_refs[ref].next) {
    const Building *b=&map.buildings[map.building_refs[ref].building];
    if(ground_surface(BUILDING_STYLE(b)) || !in_footprint(b,x,z))continue;
    float top=building_top(b,x,z);if(top>=highest){highest=top;hit=b;}
  }
  if(hit && height)*height=highest;
  return hit;
}
float support_at(float x,float z,float feet) {
  float highest=ground_at(x,z);
  if(!map.building_heads || x<0 || z<0 || x>=map.extent || z>=map.extent)return highest;
  int block=((int)z/32)*map.block_n+(int)x/32;
  for(int32_t ref=map.building_heads[block];ref>=0;ref=map.building_refs[ref].next) {
    const Building *b=&map.buildings[map.building_refs[ref].building];
    if(ground_surface(BUILDING_STYLE(b)) || !in_footprint(b,x,z))continue;
    if(BUILDING_STYLE(b)==INTERIOR) {
      for(unsigned j=0;j<b->face_count;j++) {const Face *f=&b->faces[j];if(f->ny<.1f || !face_above(f,x,z))continue;
        float top=(f->plane-f->nx*x-f->nz*z)/f->ny;if(top<=feet+.45f && top>highest)highest=top;}
      continue;
    }
    float top=building_top(b,x,z);if(top<=feet+.45f && top>highest)highest=top;
  }
  return highest;
}
static bool interior_wall(const Building *b,float x,float z,float feet,float height,float radius) {
  for(unsigned j=0;j<b->face_count;j++) {
    const Face *f=&b->faces[j];if(fabsf(f->ny)>.3f)continue;
    float bottom=fminf(f->v[0].y,fminf(f->v[1].y,f->v[2].y)),top=fmaxf(f->v[0].y,fmaxf(f->v[1].y,f->v[2].y));
    if(feet>=top-.02f || feet+height<=bottom+.02f)continue;
    float xmin=fminf(f->v[0].x,fminf(f->v[1].x,f->v[2].x)),xmax=fmaxf(f->v[0].x,fmaxf(f->v[1].x,f->v[2].x));
    float zmin=fminf(f->v[0].z,fminf(f->v[1].z,f->v[2].z)),zmax=fmaxf(f->v[0].z,fmaxf(f->v[1].z,f->v[2].z));
    if(x<xmin-radius || x>xmax+radius || z<zmin-radius || z>zmax+radius)continue;
    if(fabsf(f->nx*x+f->nz*z-f->plane+f->ny*(feet+height*.5f))<radius)return true;
  }
  return false;
}
bool solid_at(float x,float y,float z) {
  if(y<ground_at(x,z)-.01f)return true;
  if(!map.building_heads || x<0 || z<0 || x>=map.extent || z>=map.extent)return false;
  int block=((int)z/32)*map.block_n+(int)x/32;
  for(int32_t ref=map.building_heads[block];ref>=0;ref=map.building_refs[ref].next) {
    const Building *b=&map.buildings[map.building_refs[ref].building];
    if(BUILDING_STYLE(b)==INTERIOR){if(interior_wall(b,x,z,y,.01f,.025f))return true;continue;}
    if(!ground_surface(BUILDING_STYLE(b)) && in_footprint(b,x,z) &&
       y>=building_bottom(b,x,z)-.005f && y<building_top(b,x,z)-.005f)return true;
  }
  return false;
}
float top_at(float x,float z) {
  float height;return building_at(x,z,&height)?height:ground_at(x,z);
}
static bool trunk_overlap(float x,float z,float feet,float height) {
  if(!map.forest || !map.tree_ground)return false;
  int bx=(int)x/32,bz=(int)z/32;
  for(int j=bz-1;j<=bz+1;j++)for(int i=bx-1;i<=bx+1;i++) {
    if(i<0 || j<0 || i>=map.block_n || j>=map.block_n)continue;
    const ForestPatch *patch=&map.forest[j*map.block_n+i];
    for(unsigned k=patch->first;k<patch->first+patch->count;k++) {
      const Tree *tree=&map.trees[k];if(tree->variant>=3 && tree->variant<=5)continue;
      float radius=clampf(tree->size*.015f,.16f,.48f)+.30f,dx=x-tree->x,dz=z-tree->z;
      if(dx*dx+dz*dz<radius*radius && feet+height>map.tree_ground[k] && feet<map.tree_ground[k]+tree->size*.6f)return true;
    }
  }
  return false;
}
static float vegetation_ray(float x,float y,float z,float tx,float ty,float tz,bool foliage) {
  if(!map.forest || !map.tree_ground)return 1;
  float vx=tx-x,vz=tz-z,den=vx*vx+vz*vz;if(den<.0001f)return 1;
  int bx=(int)x/32,bz=(int)z/32,endx=(int)tx/32,endz=(int)tz/32,sx=vx>=0?1:-1,sz=vz>=0?1:-1;
  float nextx=fabsf(vx)>1e-8f?((bx+(sx>0))*32-x)/vx:1e30f,nextz=fabsf(vz)>1e-8f?((bz+(sz>0))*32-z)/vz:1e30f;
  float stepx=fabsf(vx)>1e-8f?fabsf(32/vx):1e30f,stepz=fabsf(vz)>1e-8f?fabsf(32/vz):1e30f,result=1;
  static uint32_t visited[128*128],stamp;
  if(++stamp==0){memset(visited,0,sizeof visited);stamp=1;}
  for(int cells=0;cells<260;cells++) {
    if(bx<0 || bz<0 || bx>=map.block_n || bz>=map.block_n)break;
    for(int pz=bz-1;pz<=bz+1;pz++)for(int px=bx-1;px<=bx+1;px++) {
    if(px<0 || pz<0 || px>=map.block_n || pz>=map.block_n)continue;
    unsigned cell=(unsigned)(pz*map.block_n+px);if(cell>=128*128 || visited[cell]==stamp)continue;visited[cell]=stamp;
    const ForestPatch *patch=&map.forest[cell];
    for(unsigned i=patch->first;i<patch->first+patch->count;i++) {
      const Tree *tree=&map.trees[i];bool shrub=tree->variant>=3 && tree->variant<=5;
      float t=clampf(((tree->x-x)*vx+(tree->z-z)*vz)/den,0,1),height=y+(ty-y)*t-map.tree_ground[i],dx=x+vx*t-tree->x,dz=z+vz*t-tree->z,d2=dx*dx+dz*dz;
      float trunk=clampf(tree->size*.015f,.16f,.48f);
      if(!shrub && d2<trunk*trunk && height>0 && height<tree->size*.64f)return 0;
      float low=shrub?0:tree->size*(tree->variant>=16?.44f:.10f),radius=tree->size*(shrub?.65f:.34f);
      if(foliage && height>=low && height<tree->size && d2<radius*radius)result*=shrub?.32f:.62f;
      if(result<.06f)return result;
    }
    }
    if(bx==endx && bz==endz)break;
    if(nextx<nextz){if(nextx>1)break;nextx+=stepx;bx+=sx;}else{if(nextz>1)break;nextz+=stepz;bz+=sz;}
  }
  return result;
}
float vegetation_visibility(float x,float y,float z,float tx,float ty,float tz) {
  float value=vegetation_ray(x,y,z,tx,ty,tz,true);
  for(int i=0;i<SMOKES;i++) {const Blast *b=&game.blasts[i];if(!b->serial || !b->smoke || b->age>20)continue;
    float dx=tx-x,dy=ty-y,dz=tz-z,den=dx*dx+dy*dy+dz*dz;
    float t=den>.001f?clampf(((b->x-x)*dx+(b->y+1.5f-y)*dy+(b->z-z)*dz)/den,0,1):0;
    if(hypotf(hypotf(x+dx*t-b->x,z+dz*t-b->z),(y+dy*t-b->y-1.5f)*2)<fminf(7,b->age*3+1))value*=.05f;
  }
  return value;
}
bool building_blocks(const Building *b,float x,float z,float feet,float height) {
  if(BUILDING_STYLE(b)==INTERIOR)return interior_wall(b,x,z,feet,height,.24f);
  return !ground_surface(BUILDING_STYLE(b)) && in_footprint(b,x,z) &&
    feet+height>building_bottom(b,x,z)+.02f && feet<building_top(b,x,z)-.05f && building_top(b,x,z)>feet+.45f;
}
bool actor_can_place(float x,float z,float feet,float height) {
  if(trunk_overlap(x,z,feet,height))return false;
  if(!(x>5 && z>5 && x<map.extent-5 && z<map.extent-5 && hypotf(x-2048,z-2048)<1995))return false;
  if(!map.building_heads)return !map.building_count?map.kind[cell_at(x,z)]!=5:true;
  int block=((int)z/32)*map.block_n+(int)x/32;
  for(int32_t ref=map.building_heads[block];ref>=0;ref=map.building_refs[ref].next) {
    const Building *b=&map.buildings[map.building_refs[ref].building];
    if(building_blocks(b,x,z,feet,height))return false;
  }
  return true;
}
static bool walkable(float x,float z) {
  return map.kind[cell_at(x,z)]!=4 && actor_can_place(x,z,ground_at(x,z),1.75f);
}
int water_state_at(float x,float z,float feet) {
  if(map.kind[cell_at(x,z)]!=4 || feet>ground_at(x,z)+.6f || support_at(x,z,feet)>ground_at(x,z)+.005f)return WATER_DRY;
  int cx=(int)(x/map.cell),cz=(int)(z/map.cell);
  float nearest=1e9f;
  for(int j=cz-2;j<=cz+2;j++)for(int i=cx-2;i<=cx+2;i++) {
    if(i<0 || j<0 || i>=map.n || j>=map.n || map.kind[j*map.n+i]==4)continue;
    float dx=fmaxf(fmaxf(i*map.cell-x,x-(i+1)*map.cell),0);
    float dz=fmaxf(fmaxf(j*map.cell-z,z-(j+1)*map.cell),0);
    nearest=fminf(nearest,dx*dx+dz*dz);
  }
  return nearest>4.00001f?WATER_SWIM:WATER_WADE;
}
static float ceiling_at(float x,float z,float feet) {
  float lowest=1e9f;if(!map.building_heads)return lowest;
  int block=((int)z/32)*map.block_n+(int)x/32;
  for(int32_t ref=map.building_heads[block];ref>=0;ref=map.building_refs[ref].next) {
    const Building *b=&map.buildings[map.building_refs[ref].building];
    if(BUILDING_STYLE(b)==INTERIOR && in_footprint(b,x,z)) {
      for(unsigned j=0;j<b->face_count;j++){const Face *f=&b->faces[j];if(f->ny>=-.1f || !face_above(f,x,z))continue;
        float bottom=(f->plane-f->nx*x-f->nz*z)/f->ny;if(bottom>feet+.1f)lowest=fminf(lowest,bottom);}
      continue;
    }
    if((BUILDING_STYLE(b)!=BRIDGE && BUILDING_STYLE(b)!=MISSION_MESH) || !in_footprint(b,x,z))continue;
    float bottom=building_bottom(b,x,z);if(bottom>feet+.1f)lowest=fminf(lowest,bottom);
  }
  return lowest;
}
void free_spot(float *x, float *z) {
  float ox = clampf(*x, 50, map.extent - 50),
        oz = clampf(*z, 50, map.extent - 50);
  for (int r = 0; r < 160; r += 2)
    for (int a = 0; a < 32; a++) {
      float nx = ox + cosf(a * PI / 16) * r, nz = oz + sinf(a * PI / 16) * r;
      if (walkable(nx, nz)) {
        *x = nx;
        *z = nz;
        return;
      }
    }
  *x = map.spawn_x;
  *z = map.spawn_z;
}
void actor_spawn(int id) {
  Actor *a = &game.actors[id];
  int score = a->kills, weapon = a->inventory_ready?a->primary:a->weapon, kit = a->kit, face=a->face, secondary=a->secondary,utility=a->utility;
  if (weapon < 0 || weapon >= PRIMARY_COUNT)
    weapon = 0;
  if (kit < 0 || kit >= KIT_COUNT)
    kit = 0;
  memset(a, 0, sizeof *a);
  a->active = 1;
  a->target=-1;a->sense_wait=(id%5)*.02f;a->voice_wait=4+id%7;
  a->weapon = weapon;
  a->kit = kit;
  a->face = (face>=0 && face<FACE_COUNT)?face:0;
  a->hp = kits[kit].health;
  a->secondary=secondary>=0&&secondary<3?secondary:0;a->utility=utility>=0&&utility<3?utility:0;inventory_init(a);
  a->kills = score;
  if (id < PLAYERS) {
    a->x = game.spawn_x + (id % 4) * 3;
    a->z = game.spawn_z + (id / 4) * 3;
  } else {
    const MissionEnemy *e=&missions[game.mission].enemies[id-PLAYERS];
    a->x=e->x;a->z=e->z;a->weapon=e->weapon;a->kit=e->kit;a->face=e->face;
    a->hp=kits[a->kit].health;inventory_init(a);
    a->goal_x=a->x;a->goal_z=a->z;

  }
  float elevation=id>=PLAYERS?missions[game.mission].enemies[id-PLAYERS].height:0;
  if(elevation<=0)free_spot(&a->x, &a->z);
  a->y = support_at(a->x,a->z,ground_at(a->x,a->z)+elevation)+1.75f;
  a->yaw = id<PLAYERS?PI:missions[game.mission].enemies[id-PLAYERS].yaw;
  if (id < PLAYERS) {
    // Start along the road rather than facing the nearest facade.
    int best = -1000;
    for (int direction = 0; direction < 32; direction++) {
      float yaw = PI * .5f + direction * PI / 32;
      int score = 0;
      for (int d = 2; d <= 42; d += 2) {
        int kind =
            map.kind[cell_at(a->x + sinf(yaw) * d, a->z + cosf(yaw) * d)];
        score += kind == 3 ? 2 : kind == 5 ? -3 : 0;
      }
      if (score > best) {
        best = score;
        a->yaw = yaw;
      }
    }
  }
}
void mission_points(int mission,float *x,float *z,Point goals[MAX_OBJECTIVES]) {
  const Mission *m=&missions[mission];*x=m->spawn_x;*z=m->spawn_z;free_spot(x,z);
  for(int k=0;k<m->goal_count;k++){goals[k]=(Point){m->goals[k].x,m->goals[k].z};if(m->goals[k].kind<=GOAL_CLEAR || m->goals[k].kind==GOAL_RESCUE)free_spot(&goals[k].x,&goals[k].z);}
}
const char *mission_action(int mission,int goal) {
  return goal<0?"AUFTRAG ERFUELLT":missions[mission].goals[goal].label;
}

int mission_next(void){for(int k=0;k<OBJECTIVES;k++)if(!game.objectives[k].done)return k;return -1;}
void game_init(void) { game_init_mission(0); }
void game_init_mission(int mission) {
  if(!mission_count && !missions_load("missions/index.txt"))return;
  mission_scene_clear();
  ferry_place(0);
  if (mission < 0 || mission >= MISSION_COUNT || (missions[mission].ferry_goal>=0 && (map.ferry_building<0 || (unsigned)map.ferry_building>=map.building_count || BUILDING_STYLE(&map.buildings[map.ferry_building])!=FERRY)))
    mission = 0;
  mission_restart(mission);
  memset(&game, 0, sizeof game);
  game.mission = mission;game.round=1;
  game.goal_count=missions[mission].goal_count;game.object_count=missions[mission].object_count;
  mission_scene_begin();
  Point goals[MAX_OBJECTIVES];mission_points(mission,&game.spawn_x,&game.spawn_z,goals);
  for(int k=0;k<OBJECTIVES;k++)game.objectives[k]=(Objective){goals[k].x,goals[k].z,0,0};
  for (int i = PLAYERS; i < PLAYERS+missions[mission].enemy_count; i++)actor_spawn(i);

}
void game_restart(void){
  Actor players[PLAYERS];memcpy(players,game.actors,sizeof players);
  uint32_t tick=game.tick,round=game.round,impacts=game.impact_serial,tracers=game.tracer_serial,blasts=game.blast_serial;
  game_init_mission(game.mission);
  game.tick=tick+1;game.round_tick=game.tick;game.round=round+1;if(!game.round)game.round=1;
  game.impact_serial=impacts;game.tracer_serial=tracers;game.blast_serial=blasts;
  for(int i=0;i<PLAYERS;i++)if(players[i].active){
    Actor*p=&players[i];Actor*a=&game.actors[i];
    a->weapon=p->inventory_ready?p->primary:p->weapon;a->kit=p->kit;
    a->face=p->face;a->secondary=p->secondary;a->utility=p->utility;actor_spawn(i);
  }
}
static bool ray_world(const Actor *a,float dx,float dy,float dz,float *best,float *nx,float *ny,float *nz);
bool visible(float x, float y, float z, float tx, float ty, float tz) {
  float d = hypotf(hypotf(tx-x,tz-z),ty-y);
  if(d<.03f)return true;
  Actor ray={.x=x,.y=y,.z=z};float closest=d-.02f,nx=0,ny=0,nz=0;
  if(ray_world(&ray,(tx-x)/d,(ty-y)/d,(tz-z)/d,&closest,&nx,&ny,&nz))return false;
  int steps = (int)(d / 1.2f) + 1;
  for (int s = 1; s < steps; s++) {
    float t = (float)s / steps;
    if (solid_at(x+(tx-x)*t,y+(ty-y)*t,z+(tz-z)*t))
      return false;
  }
  return true;
}
/* Anatomical ellipsoids in the actor's local space; nearest intersection wins. */
static float ellipsoid(float x,float y,float z,float dx,float dy,float dz,
                       float cx,float cy,float cz,float rx,float ry,float rz) {
  x=(x-cx)/rx;y=(y-cy)/ry;z=(z-cz)/rz;dx/=rx;dy/=ry;dz/=rz;
  float a=dx*dx+dy*dy+dz*dz,b=x*dx+y*dy+z*dz,c=x*x+y*y+z*z-1;
  float d=b*b-a*c;if(d<0 || a<1e-10f)return -1;
  float t=(-b-sqrtf(d))/a;if(t<.001f)t=(-b+sqrtf(d))/a;
  return t>.001f?t:-1;
}
float actor_height(const Actor *a){return a->water_state==WATER_SWIM?1.75f:a->stance==LIE?.42f:a->stance==KNEEL?1.35f:1.75f;}
float actor_eye(const Actor *a){return a->y-(a->water_state==WATER_SWIM?0:a->stance==KNEEL?.67f:1.75f-actor_height(a));}
int actor_hit_zone(const Actor *a,float x,float y,float z,float dx,float dy,float dz,float *distance) {
  float sy=sinf(a->yaw),cy=cosf(a->yaw),vx=x-a->x,vz=z-a->z;
  float lx=vx*cy-vz*sy,lz=vx*sy+vz*cy,ldx=dx*cy-dz*sy,ldz=dx*sy+dz*cy;
  float ly=y-(a->y-1.75f),best=*distance;int zone=HIT_NONE;

  if(a->water_state!=WATER_SWIM && a->stance==LIE) {
    static const float prone[][7]={
      {0,.40f,.64f,.135f,.16f,.14f,HIT_HEAD},{0,.28f,-.05f,.235f,.17f,.44f,HIT_TORSO},
      {-.30f,.19f,.40f,.12f,.14f,.30f,HIT_ARM},{.30f,.19f,.40f,.12f,.14f,.30f,HIT_ARM},
      {-.16f,.16f,-.75f,.12f,.12f,.40f,HIT_LEG},{.16f,.16f,-.75f,.12f,.12f,.40f,HIT_LEG}};
    for(unsigned i=0;i<sizeof prone/sizeof *prone;i++) {
      const float *v=prone[i];float t=ellipsoid(lx,ly,lz,ldx,dy,ldz,v[0],v[1],v[2],v[3],v[4],v[5]);
      if(t>0 && t<best){best=t;zone=(int)v[6];}
    }
    if(zone)*distance=best;
    return zone;
  }
  static const float zones[][7]={
    {0,1.66f,.02f,.135f,.16f,.14f,HIT_HEAD},
    {0,1.18f,0,.235f,.32f,.17f,HIT_TORSO},
    {-.29f,1.23f,.04f,.09f,.23f,.12f,HIT_ARM},
    {.29f,1.23f,.04f,.09f,.23f,.12f,HIT_ARM},
    {-.15f,1.08f,.23f,.13f,.08f,.17f,HIT_ARM},
    {.15f,1.08f,.16f,.10f,.08f,.12f,HIT_ARM},
    {-.13f,.49f,0,.105f,.47f,.12f,HIT_LEG},
    {.13f,.49f,0,.105f,.47f,.12f,HIT_LEG}};
  if(a->water_state==WATER_SWIM) {
    static const float swimming[][7]={
      {0,1.66f,.65f,.14f,.16f,.14f,HIT_HEAD},
      {0,1.35f,0,.24f,.16f,.44f,HIT_TORSO},
      {-.4f,1.4f,.25f,.24f,.14f,.46f,HIT_ARM},{.4f,1.4f,.25f,.24f,.14f,.46f,HIT_ARM},
      {-.13f,1.22f,-.65f,.11f,.10f,.38f,HIT_LEG},{.13f,1.22f,-.65f,.11f,.10f,.38f,HIT_LEG}};
    for(unsigned i=0;i<sizeof swimming/sizeof *swimming;i++) {
      const float *v=swimming[i];float t=ellipsoid(lx,ly,lz,ldx,dy,ldz,v[0],v[1],v[2],v[3],v[4],v[5]);
      if(t>0 && t<best){best=t;zone=(int)v[6];}
    }
    if(zone)*distance=best;
    return zone;
  }
  for(unsigned i=0;i<sizeof zones/sizeof *zones;i++) {
    const float *v=zones[i];float cx=v[0],cy=v[1],cz=v[2],rz=v[5];
    float bob=a->speed>.15f?.014f*cosf(a->stride*4*PI):0;
    if((int)v[6]!=HIT_LEG)cy+=bob;
    if((int)v[6]==HIT_ARM) {cy+=a->aim*.16f;cz+=a->aim*.08f;}
    if((int)v[6]==HIT_LEG && a->speed>.15f){cz+=.10f*cosf(a->stride*2*PI+(cx<0?PI:0));rz=.19f;}
    if(a->hit>0)cx+=sinf(.12f)*(cy-.8f);
    float ry=v[4];
    if(a->stance==KNEEL){cy=cy<.96f?cy*.58f:cy-.40f;ry*=cy<.56f?.58f:1;}
    float t=ellipsoid(lx,ly,lz,ldx,dy,ldz,cx,cy,cz,v[3],ry,rz);
    if(t>0 && t<best){best=t;zone=(int)v[6];}
  }
  if(zone)*distance=best;
  return zone;
}
static bool ray_face(float x,float y,float z,float dx,float dy,float dz,
                     const Face *f,float *best,float *nx,float *ny,float *nz) {
  Vertex a=f->v[0],b=f->v[1],c=f->v[2];
  float ex=b.x-a.x,ey=b.y-a.y,ez=b.z-a.z,fx=c.x-a.x,fy=c.y-a.y,fz=c.z-a.z;
  float px=dy*fz-dz*fy,py=dz*fx-dx*fz,pz=dx*fy-dy*fx;
  float determinant=ex*px+ey*py+ez*pz;if(fabsf(determinant)<1e-7f)return false;
  float inverse=1/determinant,tx=x-a.x,ty=y-a.y,tz=z-a.z;
  float u=(tx*px+ty*py+tz*pz)*inverse;if(u<0 || u>1)return false;
  float qx=ty*ez-tz*ey,qy=tz*ex-tx*ez,qz=tx*ey-ty*ex;
  float v=(dx*qx+dy*qy+dz*qz)*inverse;if(v<0 || u+v>1)return false;
  float t=(fx*qx+fy*qy+fz*qz)*inverse;if(t<.02f || t>=*best)return false;
  float ax=ey*fz-ez*fy,ay=ez*fx-ex*fz,az=ex*fy-ey*fx;
  float length=sqrtf(ax*ax+ay*ay+az*az);if(length<1e-8f)return false;
  float side=ax*dx+ay*dy+az*dz>0?-1:1;
  *best=t;*nx=ax/length*side;*ny=ay/length*side;*nz=az/length*side;return true;
}
/* Traverse the existing 32 m building index before testing terrain along the ray. */
static bool ray_world(const Actor *a,float dx,float dy,float dz,float *best,float *nx,float *ny,float *nz) {
  bool hit=false;
  int bx=(int)floorf(a->x/32),bz=(int)floorf(a->z/32),sx=dx>=0?1:-1,sz=dz>=0?1:-1;
  float tx=fabsf(dx)>1e-7f?((bx+(sx>0))*32-a->x)/dx:1e30f;
  float tz=fabsf(dz)>1e-7f?((bz+(sz>0))*32-a->z)/dz:1e30f;
  float stepx=fabsf(dx)>1e-7f?fabsf(32/dx):1e30f,stepz=fabsf(dz)>1e-7f?fabsf(32/dz):1e30f;
  static uint32_t visits[MAX_BUILDINGS],query;
  if(++query==0){memset(visits,0,sizeof visits);query=1;}
  float travel=0;
  while(map.building_heads && bx>=0 && bz>=0 && bx<map.block_n && bz<map.block_n && travel<*best) {
    for(int32_t ref=map.building_heads[bz*map.block_n+bx];ref>=0;ref=map.building_refs[ref].next) {
      unsigned index=map.building_refs[ref].building;if(visits[index]==query)continue;visits[index]=query;
      const Building *b=&map.buildings[index];
      for(uint32_t f=0;f<b->face_count;f++)
        if(ray_face(a->x,a->y,a->z,dx,dy,dz,&b->faces[f],best,nx,ny,nz))hit=true;
    }
    if(tx<tz){travel=tx;tx+=stepx;bx+=sx;}else{travel=tz;tz+=stepz;bz+=sz;}
  }
  if(map.forest && map.tree_ground) {
    int x0=(int)a->x/32,z0=(int)a->z/32;float t=0;
    for(int cell=0;cell<260 && t<*best;cell++) {
      if(x0<0 || z0<0 || x0>=map.block_n || z0>=map.block_n)break;
      for(int pz=z0-1;pz<=z0+1;pz++)for(int px=x0-1;px<=x0+1;px++) {
      if(px<0 || pz<0 || px>=map.block_n || pz>=map.block_n)continue;
      const ForestPatch *patch=&map.forest[pz*map.block_n+px];
      for(unsigned i=patch->first;i<patch->first+patch->count;i++) {
        const Tree *tree=&map.trees[i];if(tree->variant>=3 && tree->variant<=5)continue;
        float vx=a->x-tree->x,vz=a->z-tree->z,r=clampf(tree->size*.015f,.16f,.48f),aa=dx*dx+dz*dz,bb=vx*dx+vz*dz,cc=vx*vx+vz*vz-r*r,disc=bb*bb-aa*cc;
        if(aa<1e-8f || disc<0)continue;
        float distance=(-bb-sqrtf(disc))/aa;
        if(distance>.001f && distance<*best && a->y+dy*distance>=map.tree_ground[i] && a->y+dy*distance<map.tree_ground[i]+tree->size*.64f){*best=distance;*nx=(a->x+dx*distance-tree->x)/r;*ny=0;*nz=(a->z+dz*distance-tree->z)/r;hit=true;}
      }
      }
      float tx=fabsf(dx)>1e-8f?((x0+(dx>0))*32-a->x)/dx:1e30f,tz=fabsf(dz)>1e-8f?((z0+(dz>0))*32-a->z)/dz:1e30f;
      if(tx<tz){t=tx+.0001f;x0+=dx>0?1:-1;}else{t=tz+.0001f;z0+=dz>0?1:-1;}
    }
  }
  for(float t=fminf(.25f,*best);t<=*best;t=fminf(t+.5f,*best)) {
    float x=a->x+dx*t,z=a->z+dz*t,y=a->y+dy*t;
    if(x<0 || z<0 || x>=map.extent || z>=map.extent)break;
    if(y<=ground_at(x,z)) {
      float lo=fmaxf(0,t-.5f),hi=t;
      for(int k=0;k<8;k++){float m=(lo+hi)*.5f;if(a->y+dy*m<=ground_at(a->x+dx*m,a->z+dz*m))hi=m;else lo=m;}
      *best=hi;*nx=0;*ny=1;*nz=0;hit=true;break;
    }
    if(t>=*best)break;
  }
  return hit;
}
static void bullet_impact(float x,float y,float z,float nx,float ny,float nz) {
  if(++game.impact_serial==0)++game.impact_serial;
  game.impacts[game.impact_serial%IMPACTS]=(Impact){x,y,z,nx,ny,nz,game.impact_serial,0};
  for(int i=PLAYERS;i<ACTORS;i++) {
    Actor *a=&game.actors[i];if(!a->active || a->hp<=0)continue;
    float distance=hypotf(a->x-x,a->z-z),radius=a->alert_time>0?20.7f:18;
    if(distance>=radius)continue;
    if(!visible(a->x,a->y,a->z,x+nx*.08f,y+ny*.08f,z+nz*.08f) && distance>radius*.35f)continue;
    a->alert_time=20;a->memory=fmaxf(a->memory,10);
    if(a->alert_state!=ENGAGED) {
      a->known_x=x;a->known_y=y;a->known_z=z;a->target=-1;
      a->alert_state=SUSPICIOUS;a->investigate_delay=.6f;a->voice_wait=0;
      a->sense_wait=0;
    }
  }
}
static void damage(int victim,int source,int zone) {
  Actor *a=&game.actors[victim];
  if(victim>=PLAYERS) {
    a->wounds+=zone==HIT_HEAD?6:zone==HIT_TORSO?3:2;
    a->hp=fmaxf(0,100-a->wounds*(100.f/6));
    if(a->wounds>=6)a->hp=0;
  } else a->hp=fmaxf(0,a->hp-8);
  a->hit=.36f;a->recover=3;a->alert_time=20;
  if(victim>=PLAYERS && source<PLAYERS) {
    a->known_x=game.actors[source].x;a->known_z=game.actors[source].z;
    a->known_y=actor_eye(&game.actors[source])-.12f;a->memory=12;
    a->alert_state=SEARCHING;a->target=source;a->voice_wait=0;
  }
  if(a->hp<=0) {
    a->death_time=0;a->respawn=victim<PLAYERS?5:0;
    a->speed=0;a->aiming=false;a->shot_anim=0;
    game.actors[source].kills++;
  }
}
void combat_shoot(int id) {
  Actor *a=&game.actors[id];
  if(a->water_state==WATER_SWIM || water_state_at(a->x,a->z,a->y-1.75f)==WATER_SWIM)return;
  if(a->hp<=0 || a->cooldown>0 || a->reload>0 || a->ammo<=0)return;
  int slot=-1;if(a->weapon!=W_KNIFE){for(int i=0;i<PROJECTILES;i++)if(!game.projectiles[i].active){slot=i;break;}if(slot<0)return;}
  if(a->weapon!=W_KNIFE)a->ammo--;
  if(a->inventory_ready)a->loaded[a->slot]=a->ammo;
  a->cooldown=weapons[a->weapon].interval;a->flash=.075f;a->shot_anim=.22f;a->noise=.4f;a->noise_radius=a->weapon>=W_FRAG?6:weapons[a->weapon].hearing;
  float dx=sinf(a->yaw)*cosf(a->pitch),dz=cosf(a->yaw)*cosf(a->pitch),dy=sinf(a->pitch);
  Actor muzzle=*a;muzzle.y=actor_eye(a);
  if(a->weapon==W_KNIFE) {
    float best=1.8f;int target=-1,zone=0;
    for(int i=0;i<ACTORS;i++){Actor *victim=&game.actors[i];if(i==id || !victim->active || victim->hp<=0 || (i<PLAYERS)==(id<PLAYERS))continue;
      int hit=actor_hit_zone(victim,a->x,muzzle.y,a->z,dx,dy,dz,&best);
      if(hit && visible(a->x,muzzle.y,a->z,victim->x,actor_eye(victim),victim->z)){target=i;zone=hit;}}
    if(target>=0)damage(target,id,zone==HIT_HEAD?HIT_HEAD:HIT_TORSO);
    return;
  }
  uint32_t serial=++game.tracer_serial;if(!serial)serial=++game.tracer_serial;
  float velocity=weapons[a->weapon].velocity;
  Projectile *bullet=&game.projectiles[slot];
  *bullet=(Projectile){a->x,muzzle.y,a->z,dx*velocity,dy*velocity,dz*velocity,0,0,serial,id,a->weapon,1};
  if(a->weapon==W_FRAG || a->weapon==W_SMOKE)bullet->vy+=5;
  Tracer *trace=&game.tracers[serial%TRACERS];
  *trace=(Tracer){bullet->x,bullet->y,bullet->z,bullet->x+bullet->vx,bullet->y+bullet->vy,bullet->z+bullet->vz,0,serial,
      sqrtf(bullet->vx*bullet->vx+bullet->vy*bullet->vy+bullet->vz*bullet->vz),a->weapon>=W_FRAG?3:weapons[a->weapon].range/velocity,a->weapon};
}
static void explosion(Projectile *p) {
  uint32_t serial=++game.blast_serial;game.blasts[serial%SMOKES]=(Blast){p->x,p->y,p->z,0,serial,p->kind==W_SMOKE};
  if(p->kind==W_FRAG)mission_object_blast(p->x,p->y,p->z,260);
  if(p->kind==W_FRAG)for(int i=0;i<ACTORS;i++) {
    Actor *a=&game.actors[i];if(!a->active || a->hp<=0 || (i<PLAYERS)==(p->owner<PLAYERS))continue;
    float d=hypotf(hypotf(a->x-p->x,a->z-p->z),actor_eye(a)-p->y);
    if(d<9 && visible(p->x,p->y+.2f,p->z,a->x,actor_eye(a),a->z)) {
      damage(i,p->owner,d<4?HIT_HEAD:HIT_TORSO);if(d>=4 && a->hp>0)damage(i,p->owner,HIT_TORSO);
    }
  }
  bullet_impact(p->x,p->y,p->z,0,1,0);
  for(int i=PLAYERS;i<ACTORS;i++) {
    Actor *a=&game.actors[i];float d=hypotf(a->x-p->x,a->z-p->z),radius=p->kind==W_FRAG?160:20;
    if(!a->active || a->hp<=0 || d>radius || a->alert_state==ENGAGED)continue;
    a->known_x=p->x;a->known_y=p->y;a->known_z=p->z;a->target=-1;
    a->alert_time=20;a->memory=10;a->alert_state=SUSPICIOUS;a->investigate_delay=.6f;a->sense_wait=0;
  }
  p->active=0;
}
void combat_advance(float dt) {
  for(int i=0;i<PROJECTILES;i++) {
    Projectile *p=&game.projectiles[i];if(!p->active)continue;
    bool grenade=p->kind==W_FRAG || p->kind==W_SMOKE;
    float dx=p->vx*dt,dy=p->vy*dt-4.905f*dt*dt,dz=p->vz*dt,length=sqrtf(dx*dx+dy*dy+dz*dz);
    if(length<.00001f)length=.00001f;
    float best=length,nx=0,ny=1,nz=0;Actor ray={.x=p->x,.y=p->y,.z=p->z};
    bool hit=ray_world(&ray,dx/length,dy/length,dz/length,&best,&nx,&ny,&nz);
    float object_distance=best+.025f;
    int object=mission_object_ray(p->x,p->y,p->z,dx/length,dy/length,dz/length,&object_distance);
    if(object>=0 && object_distance<=best+.025f){best=fminf(best,object_distance);hit=true;}else object=-1;
    int target=-1,zone=0;
    if(!grenade)for(int j=0;j<ACTORS;j++) {
      Actor *a=&game.actors[j];if(j==p->owner || !a->active || a->hp<=0 || (j<PLAYERS)==(p->owner<PLAYERS))continue;
      int candidate=actor_hit_zone(a,p->x,p->y,p->z,dx/length,dy/length,dz/length,&best);if(candidate){target=j;zone=candidate;}
    }
    float ratio=best/length;p->x+=dx*ratio;p->y+=dy*ratio;p->z+=dz*ratio;p->travel+=best;p->age+=dt;p->vy-=9.81f*dt;
    Tracer *trace=&game.tracers[p->serial%TRACERS];
    if(grenade) {
      if(hit){float dot=p->vx*nx+p->vy*ny+p->vz*nz;p->vx=(p->vx-1.4f*dot*nx)*.62f;p->vy=(p->vy-1.4f*dot*ny)*.62f;p->vz=(p->vz-1.4f*dot*nz)*.62f;p->x+=nx*.08f;p->y+=ny*.08f;p->z+=nz*.08f;}
      if(trace->serial==p->serial){*trace=(Tracer){p->x,p->y,p->z,p->x+p->vx,p->y+p->vy,p->z+p->vz,0,p->serial,sqrtf(p->vx*p->vx+p->vy*p->vy+p->vz*p->vz),fmaxf(0,3-p->age),p->kind};}
      if(p->age>=3){explosion(p);if(trace->serial==p->serial)trace->duration=0;}
    } else {
      if(target>=0 || hit) {
        if(target>=0){if(p->kind==W_HEAVY && zone!=HIT_HEAD){damage(target,p->owner,zone);if(game.actors[target].hp>0)damage(target,p->owner,zone);}else damage(target,p->owner,zone);}
        else {if(object>=0)mission_object_damage(object,weapons[p->kind].damage*(p->kind==W_HEAVY?2:1));bullet_impact(p->x,p->y,p->z,nx,ny,nz);}
        p->active=0;if(trace->serial==p->serial)trace->duration=fmaxf(.001f,p->age-dt+dt*ratio);
      }
      if(p->travel>=weapons[p->kind].range || p->age>5)p->active=0;
    }
  }
}

static void movement(Actor *a, float dt) {
  float start_x = a->x, start_z = a->z;
  float f = a->input.forward, s = a->input.strafe, len = hypotf(f, s);
  if (len > 1) {
    f /= len;
    s /= len;
  }
  float speed=((a->input.buttons&SPRINT)?8:4.2f)*kits[a->kit].speed;
  if(a->water_state==WATER_WADE)speed=2.4f*kits[a->kit].speed;
  if(a->water_state==WATER_SWIM)speed=1.6f*kits[a->kit].speed;
  if(a->water_state==WATER_DRY && a->stance) speed=(a->stance==LIE?.8f:1.9f)*kits[a->kit].speed;
  float feet=a->y-1.75f,body_height=actor_height(a);
  float dx=(sinf(a->yaw)*f-cosf(a->yaw)*s)*speed*dt,dz=(cosf(a->yaw)*f+sinf(a->yaw)*s)*speed*dt;
  float old=support_at(a->x,a->z,feet),nx=a->x+dx,nz=a->z+dz;
  bool npc=a>=game.actors+PLAYERS;
  if(actor_can_place(nx,a->z,feet,body_height) && actor_can_place(nx+copysignf(.4f,dx),a->z,feet,body_height) &&
     support_at(nx,a->z,feet)-old<.9f && (!npc || map.kind[cell_at(nx,a->z)]!=4))a->x=nx;
  if(actor_can_place(a->x,nz,feet,body_height) && actor_can_place(a->x,nz+copysignf(.4f,dz),feet,body_height) &&
     support_at(a->x,nz,feet)-old<.9f && (!npc || map.kind[cell_at(a->x,nz)]!=4))a->z=nz;
  a->speed=hypotf(a->x-start_x,a->z-start_z)/dt;
  a->water_state=npc?WATER_DRY:water_state_at(a->x,a->z,feet);
  if(a->water_state!=WATER_DRY) {
    float target=ground_at(a->x,a->z)+(a->water_state==WATER_SWIM?.45f:1.15f);
    a->y+=clampf(target-a->y,-2*dt,2*dt);a->vy=0;
  } else {
    float floor=support_at(a->x,a->z,feet)+1.75f;
    if((a->input.buttons&JUMP) && a->stance==STAND && a->y<=floor+.03f)a->vy=4.2f;
    a->vy-=9.81f*dt;a->y+=a->vy*dt;
    float ceiling=ceiling_at(a->x,a->z,feet)-.04f+1.75f-body_height;
    if(a->vy>0 && a->y>ceiling){a->y=ceiling;a->vy=0;}
    if(a->y<floor){a->y=floor;a->vy=0;}
  }
  if(a->water_state==WATER_SWIM){a->aiming=false;a->shot_anim=a->flash=a->reload=0;}

}
unsigned actor_view_direction(const Actor *a,float x,float z) {
  float facing=atan2f(x-a->x,z-a->z)-a->yaw;
  int dir=(int)floorf(facing/(PI/4)+.5f);
  return (unsigned)((dir%8+8)%8);
}
static void turn_towards(Actor *a,float x,float z,float dt,float rate) {
  float target=atan2f(x-a->x,z-a->z);
  a->yaw+=clampf(remainderf(target-a->yaw,2*PI),-rate*dt,rate*dt);
  a->yaw=remainderf(a->yaw,2*PI);
}
static void perceive(Actor *a,float dt) {
  a->sense_wait-=dt;
  a->memory=fmaxf(0,a->memory-dt);
  if (a->sense_wait>0) return;
  a->sense_wait+=.1f;
  int seen=-1,heard=-1;float near=a->alert_time>0?180:140,heard_distance=100000;
  for (int j=0;j<PLAYERS;j++) {
    const Actor *p=&game.actors[j];
    if (!p->active || p->hp<=0) continue;
    float dx=p->x-a->x,dz=p->z-a->z,d=hypotf(dx,dz);
    bool in_view=d<near && (d<1.5f || dx*sinf(a->yaw)+dz*cosf(a->yaw)>d*.574f);
    float radius=p->noise>0 ? (p->noise_radius>0?p->noise_radius:weapons[p->weapon].hearing) :
      p->speed>.8f && fabsf(p->vy)<.2f ? ((p->input.buttons&SPRINT)?18:7) : 0;
    if(a->alert_time>0)radius*=1.15f;
    bool clear=false;
    if (in_view || d<radius) clear=visible(a->x,actor_eye(a),a->z,p->x,actor_eye(p)-(p->water_state==WATER_SWIM?.05f:.12f),p->z);
    float cover=clear?vegetation_visibility(a->x,actor_eye(a),a->z,p->x,actor_eye(p),p->z):0;
    if (in_view && clear && d<near*fmaxf(.08f,cover)) { seen=j;near=d; }
    if (d<radius*(clear?1:.25f) && d<heard_distance) { heard=j;heard_distance=d; }
  }
  a->enemy_visible=false;
  if (seen>=0) {
    const Actor *p=&game.actors[seen];
    a->awareness=fminf(1,a->awareness+.1f*fmaxf(.08f,vegetation_visibility(a->x,actor_eye(a),a->z,p->x,actor_eye(p),p->z))/(a->alert_time>0?.18f:near<35?.25f:.6f));
    if (a->awareness>=1 || (a->alert_state==ENGAGED && a->target==seen)) {
      a->target=seen;a->alert_state=ENGAGED;a->memory=12;a->enemy_visible=true;
      a->known_x=p->x;a->known_z=p->z;a->known_y=actor_eye(p)-(p->water_state==WATER_SWIM?.05f:.12f);
    }
  } else a->awareness=fmaxf(0,a->awareness-.12f);
  if (!a->enemy_visible && heard>=0) {
    const Actor *p=&game.actors[heard];
    a->known_x=p->x;a->known_z=p->z;a->known_y=actor_eye(p)-(p->water_state==WATER_SWIM?.05f:.12f);
    a->memory=fmaxf(a->memory,8);a->target=heard;
    if (a->alert_state==GUARD) { a->alert_state=SUSPICIOUS;a->investigate_delay=.6f; }
  }
  if (!a->enemy_visible && a->alert_state==ENGAGED) a->alert_state=SEARCHING;
  if (a->memory<=0) { a->alert_state=GUARD;a->target=-1; }
}
static void enemy_step(Actor *a,int i,float dt) {
  int state=a->alert_state;
  perceive(a,dt);
  a->input=(Input){0};a->aiming=false;
  a->investigate_delay=fmaxf(0,a->investigate_delay-dt);
  if (state!=a->alert_state) a->voice_wait=0;
  a->voice_wait-=dt;
  if (a->voice_wait<=0) {
    a->voice_serial=(a->voice_serial+1)&65535u;
    a->voice=(int)((i*7+a->voice_serial*3+a->alert_state)%8);
    a->voice_wait=8+(i*3+a->voice_serial*7)%11;
  }
  a->stance=STAND;
  if (a->alert_state!=GUARD) {
    float dist=hypotf(a->known_x-a->x,a->known_z-a->z);
    turn_towards(a,a->known_x,a->known_z,dt,3.2f);
    float error=fabsf(remainderf(atan2f(a->known_x-a->x,a->known_z-a->z)-a->yaw,2*PI));
    a->pitch=atan2f(a->known_y-actor_eye(a),fmaxf(1,dist));
    if (a->alert_state==ENGAGED && a->enemy_visible) {
      a->aiming=dist<140;
      if(dist>16){float pose=fmodf(game.time+i*2.7f,11);a->stance=pose<4?KNEEL:pose<8?LIE:STAND;}
      a->pitch=atan2f(a->known_y-actor_eye(a),fmaxf(1,dist));
      float maneuver=fmodf(game.time+i*.47f,3.8f);
      if (dist>12 && maneuver<2.2f && error<.5f) {
        a->input.forward=dist>18?.32f:0;a->input.strafe=(i%2?1:-1)*.22f;
      }
      if (a->cooldown<=0 && a->aim>.95f && error<.12f && (maneuver>=1.8f || dist<12)) {
        combat_shoot(i);a->cooldown=1.5f+(i%3)*.35f;
      }
    } else {
      if (a->alert_state==SUSPICIOUS && a->investigate_delay<=0 && error<.2f) a->alert_state=SEARCHING;
      if (a->alert_state==SEARCHING && dist>2 && error<.65f) a->input.forward=.42f;
      if (dist<=2) a->yaw+=sinf(game.time*1.3f+i)*dt*.55f;
    }
  } else {
    a->patrol_wait-=dt;
    float dist=hypotf(a->goal_x-a->x,a->goal_z-a->z);
    if (a->patrol_wait<=0 || dist<1.2f) {
      const MissionEnemy *post=&missions[game.mission].enemies[i-PLAYERS];
      float angle=a->patrol_point++*2.4f+i*1.7f;
      float radius=post->height>0?1:10;
      a->goal_x=post->x+sinf(angle)*radius;a->goal_z=post->z+cosf(angle)*radius;
      if(post->height<=0)free_spot(&a->goal_x,&a->goal_z);
      a->patrol_wait=10;
    }
    turn_towards(a,a->goal_x,a->goal_z,dt,1.3f);a->pitch=0;
    if (fabsf(remainderf(atan2f(a->goal_x-a->x,a->goal_z-a->z)-a->yaw,2*PI))<.7f)
      a->input.forward=.38f;
  }
  if (a->input.forward>0 && !walkable(a->x+sinf(a->yaw)*1.2f,a->z+cosf(a->yaw)*1.2f)) {
    a->input.forward=0;a->input.strafe=(i%2?1:-1)*.32f;a->patrol_wait=fminf(a->patrol_wait,1);
  }
}
unsigned actor_visual_frame(const Actor *a) {
  if(a->hp>0 && a->water_state==WATER_SWIM)return POSE_SWIM+(unsigned)(clampf(a->stride,0,.9999f)*8);
  if(a->hp<=0)return POSE_DIE+(unsigned)clampf(a->death_time/1.1f*7,0,7);
  if(a->stance && a->water_state!=WATER_SWIM)return (a->stance==LIE?POSE_PRONE:POSE_CROUCH)+(a->speed>.15f?1+(unsigned)(clampf(a->stride,0,.9999f)*8):0);
  if(a->hit>0)return POSE_HIT+(unsigned)clampf((.36f-a->hit)/.36f*3,0,2);
  if (a->shot_anim > 0) return POSE_FIRE + (a->shot_anim < .11f);
  if (a->speed > .15f)
    return (a->aim > .5f ? POSE_AIM_WALK : POSE_WALK) +
           (unsigned)(clampf(a->stride,0,.9999f)*8);
  if (a->aim > .99f) return POSE_AIM;
  if (a->aim > .02f) return POSE_RAISE + (unsigned)(a->aim*2.99f);
  return POSE_IDLE;
}
void game_animate(float dt) {
  for(int i=0;i<SMOKES;i++)if(game.blasts[i].serial)game.blasts[i].age=fminf(21,game.blasts[i].age+dt);
  for(int i=0;i<TRACERS;i++)if(game.tracers[i].serial)game.tracers[i].age=fminf(3,game.tracers[i].age+dt);
  for(int i=0;i<IMPACTS;i++)if(game.impacts[i].serial)game.impacts[i].age=fminf(25.5f,game.impacts[i].age+dt);
  for (int i=0;i<ACTORS;i++) {
    Actor *a=&game.actors[i];
    if (!a->active) continue;
    a->hit=fmaxf(0,a->hit-dt);
    if(a->hp<=0){a->death_time=fminf(1.1f,a->death_time+dt);a->speed=0;continue;}
    a->stride = fmodf(a->stride + dt*(a->water_state==WATER_SWIM?(a->speed>.1f?1.2f:.55f):a->speed*.65f),1);
    a->aim = clampf(a->aim + (a->aiming ? 3.5f : -2.5f)*dt,0,1);
    a->shot_anim = fmaxf(0,a->shot_anim-dt);
  }
}
void ferry_place(float position) {
  if(map.ferry_building<0 || (unsigned)map.ferry_building>=map.building_count || BUILDING_STYLE(&map.buildings[map.ferry_building])!=FERRY)return;
  Building *b=&map.buildings[map.ferry_building];
  float oldx=0,oldz=0;for(unsigned i=0;i<b->point_count;i++){oldx+=b->points[i].x;oldz+=b->points[i].z;}oldx/=b->point_count;oldz/=b->point_count;
  float x=map.ferry_route[0]+(map.ferry_route[2]-map.ferry_route[0])*position,z=map.ferry_route[1]+(map.ferry_route[3]-map.ferry_route[1])*position;
  float dx=x-oldx,dz=z-oldz;
  if(fabsf(dx)+fabsf(dz)<.0005f)return;
  for(unsigned i=0;i<b->point_count;i++){b->points[i].x+=dx;b->points[i].z+=dz;}
  for(unsigned i=0;i<b->face_count;i++){Face *f=&b->faces[i];for(int k=0;k<3;k++){f->v[k].x+=dx;f->v[k].z+=dz;}f->plane+=f->nx*dx+f->nz*dz;}
}
static void ferry_step(float dt) {
  if(map.ferry_building<0 || (unsigned)map.ferry_building>=map.building_count || BUILDING_STYLE(&map.buildings[map.ferry_building])!=FERRY)return;
  Building *boat=&map.buildings[map.ferry_building];bool riders[PLAYERS]={false};
  bool idle=fabsf(game.ferry_position-game.ferry_target)<.00001f;
  for(int i=0;i<PLAYERS;i++) {
    Actor *a=&game.actors[i];if(!a->active || a->hp<=0)continue;
    riders[i]=in_footprint(boat,a->x,a->z) && fabsf(a->y-1.75f-map.ferry_route[4])<.15f;
    bool pressed=(a->input.buttons&INTERACT)!=0;
    if(riders[i] && (missions[game.mission].ferry_goal<0 || game.objectives[missions[game.mission].ferry_goal].done))game.ferry_passengers|=1u<<i;
    if(pressed && !a->interact_held && idle && (missions[game.mission].ferry_goal<0 || game.objectives[missions[game.mission].ferry_goal].done)) {
      if(riders[i])game.ferry_target=game.ferry_position<.5f?1:0;
      else for(int side=0;side<2;side++)if(hypotf(a->x-map.ferry_route[side*2],a->z-map.ferry_route[side*2+1])<10 && fabsf(a->y-1.75f-map.ferry_route[4])<3)game.ferry_target=(float)side;
    }
    a->interact_held=pressed;
  }
  float old=game.ferry_position,length=hypotf(map.ferry_route[2]-map.ferry_route[0],map.ferry_route[3]-map.ferry_route[1]);
  game.ferry_position+=clampf(game.ferry_target-game.ferry_position,-dt*2/length,dt*2/length);
  float dx=(game.ferry_position-old)*(map.ferry_route[2]-map.ferry_route[0]),dz=(game.ferry_position-old)*(map.ferry_route[3]-map.ferry_route[1]);
  for(int i=0;i<PLAYERS;i++)if(riders[i]){game.actors[i].x+=dx;game.actors[i].z+=dz;}
  ferry_place(game.ferry_position);
}
void game_step(float dt) {
  game.time += dt;
  game.tick++;ferry_step(dt);
  for (int i = 0; i < ACTORS; i++) {
    Actor *a = &game.actors[i];
    if (!a->active)
      continue;
    a->flash = fmaxf(0, a->flash - dt);
    a->noise=fmaxf(0,a->noise-dt);
    a->alert_time=fmaxf(0,a->alert_time-dt);
    a->cooldown = fmaxf(0, a->cooldown - dt);
    a->recover = fmaxf(0, a->recover - dt);
    if (a->hp <= 0) {
      a->speed=0;a->aiming=false;a->input=(Input){0};
      if(i<PLAYERS) { a->respawn-=dt;if(a->respawn<=0)actor_spawn(i); }
      continue;
    }
    if(i<PLAYERS)a->water_state=water_state_at(a->x,a->z,a->y-1.75f);
    if(a->water_state==WATER_SWIM){a->input.buttons&=~(FIRE|RELOAD);a->reload=0;}
    if (i >= PLAYERS) {
      enemy_step(a,i,dt);
    } else {
      int desired=(a->input.buttons&PRONE)?LIE:(a->input.buttons&CROUCH)?KNEEL:STAND;
      int previous=a->stance;a->stance=desired;
      if(!actor_can_place(a->x,a->z,a->y-1.75f,actor_height(a)))a->stance=previous;
      a->yaw = a->input.yaw;
      a->pitch = a->input.pitch;
      a->aiming = (a->input.buttons & FIRE) || a->cooldown > 0;
    }
    if(i<PLAYERS && (a->input.buttons&SELECT_SLOT))inventory_select(a,(a->input.buttons>>SLOT_SHIFT)&3);
    if(i>=PLAYERS && a->ammo<=0 && inventory_reserve(a)>0)a->input.buttons|=RELOAD;
    if (a->reload > 0) {
      a->reload -= dt;
      if (a->reload <= 0) {
        int amount=weapons[a->weapon].magazine-a->ammo;
        if(a->inventory_ready){if(amount>a->reserve[a->slot])amount=a->reserve[a->slot];a->reserve[a->slot]-=amount;}
        else amount=0;
        a->ammo+=amount;if(a->inventory_ready)a->loaded[a->slot]=a->ammo;
      }
    }
    if ((a->input.buttons & RELOAD) && a->ammo < weapons[a->weapon].magazine &&
        a->reload <= 0 && a->weapon<W_FRAG && inventory_reserve(a)>0)
      a->reload = weapons[a->weapon].reload;
    if (a->input.buttons & FIRE)
      combat_shoot(i);
    movement(a, dt);
    if (i < PLAYERS && a->recover == 0)
      a->hp = fminf(kits[a->kit].health, a->hp + dt * kits[a->kit].regen);
  }
  combat_advance(dt);
  game_animate(dt);
  mission_scene_step(dt);
  mission_tick(dt);
}

bool world_scene_reserve(unsigned count){
  if(count>SCENE_PARTS || map.scene_base+count>MAX_BUILDINGS || !map.building_heads)return false;
  if(!map.scene_heads){
    map.scene_base=map.building_count;
    size_t bytes=(size_t)map.block_n*map.block_n*sizeof(int32_t);
    map.scene_heads=malloc(bytes);if(!map.scene_heads)return false;
    memcpy(map.scene_heads,map.building_heads,bytes);map.memory_bytes+=bytes;
  }
  if(map.building_capacity<map.scene_base+count){
    unsigned capacity=map.scene_base+count;
    Building*p=realloc(map.buildings,(size_t)capacity*sizeof *p);if(!p)return false;
    map.memory_bytes+=(capacity-map.building_capacity)*sizeof *p;
    map.buildings=p;map.building_capacity=capacity;
  }
  if(map.ref_capacity<map.base_refs+SCENE_REFS){
    unsigned capacity=map.base_refs+SCENE_REFS;
    BuildingRef*p=realloc(map.building_refs,(size_t)capacity*sizeof *p);if(!p)return false;
    map.memory_bytes+=(capacity-map.ref_capacity)*sizeof *p;
    map.building_refs=p;map.ref_capacity=capacity;
  }
  return true;
}
bool world_scene_reindex(void){
  if(!map.scene_heads)return true;
  memcpy(map.building_heads,map.scene_heads,(size_t)map.block_n*map.block_n*sizeof(int32_t));
  unsigned ref=map.base_refs;
  for(unsigned i=map.scene_base;i<map.building_count;i++){
    const Building*b=&map.buildings[i];if(b->point_count<3)continue;
    int x0=(int)clampf(b->xmin/32,0,map.block_n-1),x1=(int)clampf(b->xmax/32,0,map.block_n-1);
    int z0=(int)clampf(b->zmin/32,0,map.block_n-1),z1=(int)clampf(b->zmax/32,0,map.block_n-1);
    for(int z=z0;z<=z1;z++)for(int x=x0;x<=x1;x++){
      if(ref>=map.ref_capacity)return false;
      int cell=z*map.block_n+x;map.building_refs[ref]=(BuildingRef){i,map.building_heads[cell]};map.building_heads[cell]=(int32_t)ref++;
    }
  }
  return true;
}

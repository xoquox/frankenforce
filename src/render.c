#include "game.h"
#include "visuals.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char glyph_chars[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .:-/+%[]()?=!_<>,;'\"&*|#\\`{}@$^~";
static const uint8_t glyphs[][7] = {
    {14, 17, 17, 31, 17, 17, 17}, {30, 17, 17, 30, 17, 17, 30},
    {14, 17, 16, 16, 16, 17, 14}, {30, 17, 17, 17, 17, 17, 30},
    {31, 16, 16, 30, 16, 16, 31}, {31, 16, 16, 30, 16, 16, 16},
    {14, 17, 16, 23, 17, 17, 15}, {17, 17, 17, 31, 17, 17, 17},
    {14, 4, 4, 4, 4, 4, 14},      {7, 2, 2, 2, 18, 18, 12},
    {17, 18, 20, 24, 20, 18, 17}, {16, 16, 16, 16, 16, 16, 31},
    {17, 27, 21, 21, 17, 17, 17}, {17, 25, 21, 19, 17, 17, 17},
    {14, 17, 17, 17, 17, 17, 14}, {30, 17, 17, 30, 16, 16, 16},
    {14, 17, 17, 17, 21, 18, 13}, {30, 17, 17, 30, 20, 18, 17},
    {15, 16, 16, 14, 1, 1, 30},   {31, 4, 4, 4, 4, 4, 4},
    {17, 17, 17, 17, 17, 17, 14}, {17, 17, 17, 17, 17, 10, 4},
    {17, 17, 17, 21, 21, 21, 10}, {17, 17, 10, 4, 10, 17, 17},
    {17, 17, 10, 4, 4, 4, 4},     {31, 1, 2, 4, 8, 16, 31},
    {14, 17, 19, 21, 25, 17, 14}, {4, 12, 4, 4, 4, 4, 14},
    {14, 17, 1, 2, 4, 8, 31},     {30, 1, 1, 14, 1, 1, 30},
    {2, 6, 10, 18, 31, 2, 2},     {31, 16, 16, 30, 1, 1, 30},
    {14, 16, 16, 30, 17, 17, 14}, {31, 1, 2, 4, 8, 8, 8},
    {14, 17, 17, 14, 17, 17, 14}, {14, 17, 17, 15, 1, 1, 14},
    {0, 0, 0, 0, 0, 0, 0},        {0, 0, 0, 0, 0, 12, 12},
    {0, 12, 12, 0, 12, 12, 0},    {0, 0, 0, 31, 0, 0, 0},
    {1, 2, 2, 4, 8, 8, 16},       {0, 4, 4, 31, 4, 4, 0},
    {17, 2, 4, 8, 16, 17, 0},     {14, 8, 8, 8, 8, 8, 14},
    {14, 2, 2, 2, 2, 2, 14},      {2, 4, 8, 8, 8, 4, 2},
    {8, 4, 2, 2, 2, 4, 8},        {14, 17, 1, 2, 4, 0, 4},
    {0, 0, 31, 0, 31, 0, 0},      {4, 4, 4, 4, 4, 0, 4},
    {0, 0, 0, 0, 0, 0, 31},       {2, 4, 8, 16, 8, 4, 2},
    {8, 4, 2, 1, 2, 4, 8},
    {0,0,0,0,0,4,8}, {0,4,0,0,4,4,8}, {4,4,8,0,0,0,0},
    {10,10,0,0,0,0,0}, {12,18,20,8,21,18,13}, {0,21,14,31,14,21,0},
    {4,4,4,4,4,4,4}, {10,31,10,10,31,10,0}, {16,8,8,4,2,2,1},
    {8,4,0,0,0,0,0}, {2,4,4,8,4,4,2}, {8,4,4,2,4,4,8},
    {14,17,23,21,23,16,14}, {4,15,20,14,5,30,4}, {4,10,17,0,0,0,0},
    {0,0,9,22,0,0,0}};
static uint32_t mix(uint32_t a, uint32_t b, float f) {
  int t = (int)(clampf(f, 0, 1) * 256), s = 256 - t;
  return 0xff000000u |
         ((((a >> 16) & 255) * s + ((b >> 16) & 255) * t) >> 8) << 16 |
         ((((a >> 8) & 255) * s + ((b >> 8) & 255) * t) >> 8) << 8 |
         (((a & 255) * s + (b & 255) * t) >> 8);
}
/* Only the optic's visible square needs world rendering when scoped. */
static int world_left(const View *v) {
  return v->zoom > 1 ? (int)fmaxf(0, v->w / 2 - v->h * 43 / 100) : 0;
}
static int world_right(const View *v) { return v->w - world_left(v); }
static void rect(View *v, int x, int y, int w, int h, uint32_t c) {
  int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y, x1 = x + w > v->w ? v->w : x + w,
      y1 = y + h > v->h ? v->h : y + h;
  int scale = v->ui_scale ? v->ui_scale : 1,
      stride = v->stride ? v->stride : v->w;
  for (int yy = y0 * scale; yy < y1 * scale; yy++)
    for (int xx = x0 * scale; xx < x1 * scale; xx++)
      v->pixels[yy * stride + xx] = c;
}
static void pixel(View *v, int x, int y, uint32_t c) { rect(v, x, y, 1, 1, c); }
static void line(View *v, int x0, int y0, int x1, int y1, uint32_t c) {
  int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0),
      sy = y0 < y1 ? 1 : -1, err = dx + dy;
  for (;;) {
    pixel(v, x0, y0, c);
    if (x0 == x1 && y0 == y1)
      break;
    int e = 2 * err;
    if (e >= dy) {
      err += dy;
      x0 += sx;
    }
    if (e <= dx) {
      err += dx;
      y0 += sy;
    }
  }
}
void text_draw(View *v, int x, int y, const char *s, uint32_t color,
               int scale) {
  int start = x;
  for (; *s; s++) {
    if (*s == '\n') {
      y += 9 * scale;
      x = start;
      continue;
    }
    int ch = *s;
    if (ch >= 'a' && ch <= 'z')
      ch -= 32;
    const char *p = strchr(glyph_chars, ch);
    if (p) {
      int idx = (int)(p - glyph_chars);
      for (int yy = 0; yy < 7; yy++)
        for (int xx = 0; xx < 5; xx++)
          if (glyphs[idx][yy] & (1 << (4 - xx))) {
            rect(v, x + xx * scale + 1, y + yy * scale + 1, scale, scale,
                 0xff172018);
            rect(v, x + xx * scale, y + yy * scale, scale, scale, color);
          }
    }
    x += 6 * scale;
  }
}
bool view_init(View *v, int w, int h) {
  memset(v, 0, sizeof *v);
  if (!visuals_load()) return false;
  if (w < 160 || h < 90 || w > 4096 || h > 2160)
    return false;
  v->w = w;
  v->h = h;
  v->stride = w;
  v->ui_scale = 1;
  v->draw_distance = 1700;
  v->zoom = 1;
  v->focal = w * .78f;
  v->pixels = calloc((size_t)w * h, 4);
  v->depth = malloc((size_t)w * h * sizeof(float));
  v->minimap = calloc(256 * 256, 4);
  v->cover_w = (w + 15) / 16;
  v->cover_h = (h + 15) / 16;
  v->sprite_cover = calloc((size_t)v->cover_w * v->cover_h, sizeof(float));
  if (!v->pixels || !v->depth || !v->minimap || !v->sprite_cover) {
    view_free(v);
    return false;
  }
  v->surface = SDL_CreateRGBSurfaceFrom(v->pixels, w, h, 32, w * 4, 0x00ff0000,
                                        0x0000ff00, 0x000000ff, 0xff000000);
  if (!v->surface) {
    view_free(v);
    return false;
  }
  view_map_refresh(v);
  view_distance(v, 1700);
  return true;
}
void view_map_refresh(View *v) {
  if(!v->minimap)return;
  for (int y = 0; y < 256; y++)
    for (int x = 0; x < 256; x++) {
      int i = y * 8 * map.n + x * 8;
      uint32_t c = color32(map.color[i]);
      if (map.kind[i] == 5)
        c = 0xffd0bfa0;
      else if (map.kind[i] == 1)
        c = 0xff31553f;
      else if (map.kind[i] == 3)
        c = 0xffc7ba8a;
      if (((int)map.ground[i] / 500) % 2 == 0)
        c = mix(c, 0xff121e22, .15f);
      v->minimap[y * 256 + x] = c;
    }
}
void view_free(View *v) {
  if (v->surface)
    SDL_FreeSurface(v->surface);
  free(v->pixels);
  free(v->depth);
  free(v->sprite_cover);
  free(v->minimap);
  memset(v, 0, sizeof *v);
}
static uint32_t tree_sprite[6][64 * 64];
static uint32_t shrub_sprite[3][64 * 64];
static uint8_t shrub_bounds[3][64][2];
static uint32_t forest_sprite[6][128 * 96];
static uint8_t tree_bounds[6][64][2], forest_bounds[6][96][2];
static bool sprites_ready;
static uint32_t fogged(uint32_t c, int f);
static unsigned noise(unsigned n) {
  n ^= n >> 16;
  n *= 0x7feb352d;
  n ^= n >> 15;
  n *= 0x846ca68b;
  n ^= n >> 16;
  return n;
}
static void make_sprites(void) {
  if (sprites_ready)
    return;
  sprites_ready = true;
  for (int k = 0; k < 3; k++)
    for (int y = 0; y < 64; y++)
      for (int x = 0; x < 64; x++) {
        uint32_t c = 0;
        unsigned r = noise((unsigned)(x + y * 64 + k * 4096));
        if (x >= 30 && x <= 33 && y > 25)
          c = 0xff5d5140;
        if (k == 0) {
          float width = (y - 3) * .51f;
          if (y < 53 && y > 3 && abs(x - 32) < width && (r % 17 > 1)) {
            int l = (int)(r % 22);
            c = RGB(32 + l, 62 + l, 41 + l / 2);
          }
        } else {
          bool crown = false;
          for (int j = 0; j < 7; j++) {
            float cx = 32 + cosf(j * 2.7f) * (j == 0 ? 0 : 12),
                  cy = 24 + sinf(j * 2.7f) * 10, dx = (x - cx) / 16,
                  dy = (y - cy) / 17;
            if (dx * dx + dy * dy < 1)
              crown = true;
          }
          if (crown && r % 19 > 0) {
            int l = (int)(r % 29) + (63 - x) / 5;
            c = k == 1 ? RGB(46 + l, 76 + l, 40 + l / 2)
                       : RGB(74 + l, 82 + l, 35 + l / 2);
          }
        }
        tree_sprite[k][y * 64 + x] = c;
      }
  for (int k = 0; k < 3; k++)
    for (int y = 0; y < 64; y++) {
      int left = 64, right = 0;
      for (int x = 0; x < 64; x++) {
        unsigned r = noise((unsigned)(x + y * 64 + k * 9871));
        bool crown = false;
        for (int j = 0; j < 5; j++) {
          float cx = 32 + cosf(j * 2.4f) * 13, cy = 39 + sinf(j * 2.4f) * 9;
          float dx = (x - cx) / 17, dy = (y - cy) / 17;
          if (dx * dx + dy * dy < 1) crown = true;
        }
        if (y >= 53 && abs(x - 32) < 20 - (y - 53)) crown = true;
        if (crown && r % 31) {
          int light = (int)(r % 22) + (63 - y) / 6;
          shrub_sprite[k][y * 64 + x] =
              k == 1 ? RGB(50 + light, 72 + light, 39 + light / 2)
                     : RGB(36 + light, 65 + light, 37 + light / 2);
          if (x < left) left = x;
          right = x + 1;
        }
      }
      shrub_bounds[k][y][0] = (uint8_t)left;
      shrub_bounds[k][y][1] = (uint8_t)right;
    }
  for(int k=0;k<3;k++)for(int y=0;y<64;y++)for(int x=0;x<64;x++) {
    uint32_t color=y<35?tree_sprite[k][(y*64/35)*64+x]:0;
    if(y>=30 && x>=31 && x<=33)color=RGB(83+(y%5)*2,71+(y%5),52);
    tree_sprite[k+3][y*64+x]=color;
  }
  /* Small, reusable canopy impostors. No extra full-screen render target. */
  for (int k = 0; k < 6; k++)
    for (int j = 0; j < 12; j++) {
      unsigned r = noise((unsigned)(j + k * 31));
      int w = 34 + r % 18, h = 56 + (r >> 8) % 28,
          left = (int)((j % 4) * 26) - 6 + (r >> 16) % 10,
          bottom = 73 + (j / 4) * 10;
      for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
          int tx = left + x, ty = bottom - h + y;
          uint32_t c = tree_sprite[(r >> 4) % 3+(k>=3?3:0)][y * 64 / h * 64 + x * 64 / w];
          if (c && tx >= 0 && tx < 128 && ty >= 0 && ty < 96)
            forest_sprite[k][ty * 128 + tx] = c;
        }
    }
  for (int k = 0; k < 6; k++)
    for (int group = 0; group < 2; group++) {
      int w = group ? 128 : 64, h = group ? 96 : 64;
      uint32_t *pixels = group ? forest_sprite[k] : tree_sprite[k];
      uint8_t (*bounds)[2] = group ? forest_bounds[k] : tree_bounds[k];
      for (int y = 0; y < h; y++) {
        int left = w, right = 0;
        for (int x = 0; x < w; x++)
          if (pixels[y * w + x]) {
            if (x < left)
              left = x;
            right = x + 1;
          }
        bounds[y][0] = (uint8_t)left;
        bounds[y][1] = (uint8_t)right;
      }
    }

}
static void sprite(View *v, const uint32_t *src, int sw, int sh,
                   uint8_t (*bounds)[2], float x, float base, float z,
                   float width, float height, const Actor *cam, float yaw,
                   float pitch,const Visual *indexed,const Visual *head,int head_shift,int face,int head_x) {
  const uint32_t *colors=visual_colors(face),*head_colors=visual_colors(-1);
  float dx = x - cam->x, dz = z - cam->z,
        dist = dx * sinf(yaw) + dz * cosf(yaw);
  if (dist < .7f || dist > v->draw_distance)
    return;
  float right = -dx * cosf(yaw) + dz * sinf(yaw), focal = v->focal,
        hor = v->h * .5f + tanf(pitch) * focal;
  float fx = v->w * .5f + right * focal / dist,
        fy = hor + (cam->y - base - height) * focal / dist;
  float fw = width * focal / dist, fh = height * focal / dist;
  if (fx + fw < 0 || fx - fw > v->w || fy + fh < 0 || fy > v->h)
    return;
  int x0 = (int)(fx - fw * .5f), y0 = (int)fy, x1 = (int)ceilf(fx + fw * .5f),
      y1 = (int)ceilf(fy + fh);
  /* Conservative depth tiles reject whole trees hidden by hills or buildings.
   */
  int left = x0 < world_left(v) ? world_left(v) : x0, top = y0 < 0 ? 0 : y0,
      right_edge = x1 > world_right(v) ? world_right(v) : x1,
      bottom = y1 > v->h ? v->h : y1;
  if (left >= right_edge || top >= bottom)
    return;
  bool covered = true;
  float inverse = 1 / dist;
  for (int y = top / 16; y <= (bottom - 1) / 16 && covered; y++)
    for (int x = left / 16; x <= (right_edge - 1) / 16; x++)
      if (v->sprite_cover[y * v->cover_w + x] < inverse) {
        covered = false;
        break;
      }
  if (covered)
    return;
  float fog = clampf(dist / v->draw_distance, 0, 1);
  int fog_weight = (int)(fog * fog * 256);
  float u_scale = sw / fw, v_scale = sh / fh, left_edge = fx - fw * .5f;
  int texture_x[4096];
  for (int x = left; x < right_edge; x++)
    texture_x[x] = (int)clampf((x - left_edge) * u_scale, 0, sw - 1);
  for (int sy = y0 < 0 ? 0 : y0; sy < y1 && sy < v->h; sy++) {
    int ty = (int)clampf((sy - fy) * v_scale, 0, sh - 1);
    int start = left, end = right_edge;
    if (bounds) {
      if (bounds[ty][0] >= bounds[ty][1])
        continue;
      if (bounds[ty][0])
        start = (int)fmaxf(start, ceilf(left_edge + bounds[ty][0] / u_scale));
      if (bounds[ty][1] < sw)
        end = (int)fminf(end, ceilf(left_edge + bounds[ty][1] / u_scale));
    }
    for (int sx = start; sx < end; sx++) {
      int i = sy * v->w + sx;
      if (v->depth[i] >= inverse)
        continue;
      int tx = texture_x[sx];
      uint32_t c = indexed?visual_texel(indexed,(unsigned)(ty*sw+tx),colors):src[ty*sw+tx];
      int hx=tx-sw/2+16-head_x,hy=ty-head_shift;
      if(head && hx>=0 && hx<32 && hy>=0 && hy<40) {
        uint32_t h=visual_texel(head,(unsigned)(hy*32+hx),head_colors);if(h)c=h;
      }
      if (c) {
        v->pixels[i] = fogged(c, fog_weight);
        v->depth[i] = inverse;
      }
    }
  }
}
static float fract(float x) { return x - floorf(x); }
static const uint32_t plaster_colors[] = {0xffd0cbb6, 0xffb7bfba, 0xffc9bb93,
                                          0xffd6d0bc, 0xffafb8a0, 0xffd3cabb,
                                          0xffb9ada0, 0xffbab8ad};
static uint32_t facade(const Building *b, float x, float y, float z,
                       float shade) {

  float u = x * b->ux + z * b->uz, other = -x * b->uz + z * b->ux;
  float horizontal = u + other;
  float bay = fract(horizontal / 5.6f) * 5.6f;
  float fx = bay - 1.4f, fy = fract(y / 3.f) * 3.f;
  unsigned style = b->variant % 8;
  uint32_t c = plaster_colors[style];
  bool shutters = style == 0 || style == 2 || style == 5;
  uint32_t shutter = style == 2 ? 0xff735249 : 0xff53634f;
  if (style == 3 && y > .42f) {
    float panel = bay < 2.8f ? (bay - .20f) / 1.5f : (bay - 3.9f) / 1.5f;
    float rise = (fy - .25f) / 2.5f;
    bool brace = panel > 0 && panel < 1 && rise > 0 && rise < 1 &&
                 (fabsf(panel - rise) < .055f || fabsf(panel + rise - 1) < .055f);
    if (bay < .16f || bay > 5.44f || fy < .15f || fy > 2.85f ||
        fabsf(bay - 1.85f) < .075f || fabsf(bay - 3.75f) < .075f || brace)
      c = 0xff493d2e;
  }
  if (style == 6 && y < 3 &&
      (fract(horizontal / .52f + floorf(y / .24f) * .5f) < .035f || fract(y / .24f) < .06f))
    c = 0xffa29582;
  float door = fract((horizontal + 4.6f) / 11.2f) * 11.2f;
  if (y < .42f) {
    c = 0xffa19e92;
    if (fract(horizontal / .65f) < .025f || fract(y / .21f) < .06f)
      c = 0xffc1bcae;
  } else if (door > 5.2f && door < 6.35f && y < 2.25f) {
    c = 0xff70604d;
    if (door < 5.29f || door > 6.26f || y > 2.16f)
      c = 0xffd2c8b3;
    else if (y > 1.3f && door > 5.45f && door < 6.10f)
      c = 0xff687c7e;
    else if (fract((door - 5.3f) * 3) < .055f || fabsf(y - .58f) < .025f)
      c = 0xff4c463b;
    if (fabsf(door - 6.12f) < .035f && y > 1 && y < 1.12f)
      c = 0xffe5d7a4;
  } else if (shutters && ((fx > .31f && fx < .68f) || (fx > 2.12f && fx < 2.49f)) && fy > .82f && fy < 2.31f) {
    c = fract(fy * 14) < .15f ? 0xff3d4b3b : shutter;
  } else if (style == 4 && fx > .72f && fx < 2.08f && fy > .79f && fy < 2.36f) {
    c = 0xffece9d9;
    if (fx > .80f && fx < 2.f && fy > .87f && fy < 2.28f)
      c = 0xff70888b;
  } else if (fx > .72f && fx < 2.08f && fy > .79f && fy < 2.36f) {
    // Reveals, a light frame, two panes and a protruding sill in world metres.
    c = 0xff9f9e91;
    if (fx > .78f && fx < 2.02f && fy > .85f && fy < 2.30f) {
      c = 0xffeeeadb;
      if (fx > .86f && fx < 1.94f && fy > .94f && fy < 2.22f) {
        c = mix(0xff304954, 0xff9db4b9, (fy - .94f) / 1.28f * .65f);
        if (fabsf(fx - 1.40f) < .035f || fabsf(fy - 1.62f) < .032f)
          c = 0xffd5dace;
      }
    }
    if (fy < .88f)
      c = 0xffb3b0a1;
  } else {
    unsigned n = noise((unsigned)(int)floorf(horizontal * 12) ^
                       ((unsigned)(int)floorf(y * 12) * 374761393u));
    c = mix(c, 0xff8a857a, (n & 15) * .003f);
    if (door < .075f)
      c = 0xff939b96;
  }
  if (y > b->eaves - b->base - .16f)
    c = 0xff77766c;
  return mix(c, 0xff273b42, 1 - shade);
}
/* Textures are built once; no procedural facade work in the pixel loop. */
static uint32_t rural_facade(int style, float x, float y) {
  float u = fract(x / 11.2f) * 11.2f, v = fract(y / 6) * 6;
  uint32_t c = 0xffc7c1af;
  if (style == BARN) {
    c = 0xff96816b;
    if (u > 3.5f && u < 7.8f && v < 3.8f) {
      c = 0xff65503a;
      if (fract(u * 5) < .10f || fabsf(u - 5.65f) < .04f)
        c = 0xff3d382f;
      if (fabsf(v - 1) < .05f || fabsf(v - 2.8f) < .05f)
        c = 0xff343b37;
    } else if (v > 4.2f && v < 4.9f && u > 5 && u < 6.3f)
      c = 0xff263a3e;
    else if (fract(u / .6f + floorf(v / .23f) * .5f) < .025f || fract(v / .23f) < .04f)
      c = 0xffb1a08a;
  } else if (style == GARAGE) {
    c = 0xffc4c0af;
    float bay = fract(u / 3.73f) * 3.73f;
    if (bay > .25f && bay < 3.45f && v < 2.35f) {
      c = fract(v / .23f) < .12f ? 0xff717876 : 0xffa0a5a0;
      if (fabsf(bay - 1.85f) < .18f && v > .9f && v < .96f)
        c = 0xff343c3c;
    }
  } else if (style == CHURCH || style == TOWER) {
    c = 0xffdfd5b6;
    float bay = fract(u / 5.6f) * 5.6f;
    float centre = bay - 2.8f;
    if (v < .48f || bay < .24f)
      c = 0xffb49b77;
    float radius = style == CHURCH ? .85f : .45f;
    bool opening = fabsf(centre) < radius && v > 1.5f &&
                   (v < 4.4f || centre * centre + (v - 4.4f) * (v - 4.4f) < radius * radius);
    if (opening) {
      c = fabsf(centre) > radius - .14f || v < 1.64f ? 0xffb09772 : 0xff344447;
      if (fabsf(centre) < .035f || fabsf(v - 2.8f) < .04f)
        c = 0xffa9a69a;
    }
    if (style == TOWER && y >= 6) {
      float dy = v - 3.2f, r = centre * centre + dy * dy;
      if (r < 1.1f) {
        c = r > .88f ? 0xffc8b787 : 0xff303c37;
        if ((fabsf(centre) < .045f && dy > -.1f && dy < .7f) ||
            (fabsf(dy - centre * .5f) < .045f && centre > -.65f && centre < 0))
          c = 0xffe6dcaf;
      }
    }
  } else if (style == WALL || style == PROP) {
    float row = floorf(y / .24f);
    c = style == PROP ? 0xff929291 : 0xff9f9887;
    if (fract(x / .68f + row * .5f) < .035f || fract(y / .24f) < .065f)
      c = 0xff6e726a;
  } else if (style == TIMBER) {
    c = 0xffd7d2c2;
    if (fract(u / 2.8f) < .06f || fract(v / 3) < .055f ||
        fabsf(fract(u / 2.8f) - fract(v / 3)) < .045f)
      c = 0xff51473a;
  }
  return c;
}
static uint32_t roof_material(const Building *b, float x, float z) {
  float u = x * b->ux + z * b->uz, v = -x * b->uz + z * b->ux;
  float row = floorf(v / .32f);
  float seam = fract(u / .24f + row * .5f), vertical = fract(v / .32f);
  uint32_t c = b->color | 0xff000000u;
  if (vertical < .06f || seam < .045f)
    c = mix(c, 0xff302e2a, .32f);
  else
    c = mix(c, 0xffd2a27c, (1 - seam) * .11f);
  return c;
}
static uint32_t facade_texture[15][2][128][256];
static uint32_t roof_texture[8][128][192];
static uint32_t gable_texture[8][128][128];
static bool materials_ready;
static void make_materials(void) {
  if (materials_ready)
    return;
  materials_ready = true;
  for (int style = 0; style < 8; style++) {
    Building b = {.ux = 1, .eaves = 1000, .variant = (uint32_t)style};
    for (int floor = 0; floor < 2; floor++)
      for (int y = 0; y < 128; y++)
        for (int x = 0; x < 256; x++)
          facade_texture[style][floor][y][x] =
              facade(&b, (x + .5f) * 11.2f / 256,
                     (y + .5f) * 3.f / 128 + floor * 3, 0, .92f);
  }
  for (int style = 0; style < 8; style++)
    for (int y = 0; y < 128; y++)
      for (int x = 0; x < 128; x++) {
        float u = (x + .5f) / 32 - 2, h = (y + .5f) / 32;
        uint32_t c = plaster_colors[style];
        if (style == 3 && ((fabsf(u) < .075f && h > 1.6f) || h < .13f ||
            (fabsf(u) > .72f && fabsf(u) < 1.8f &&
             (fabsf(fabsf(u) - h * .55f) < .09f)))) c = 0xff493d2e;
        if (fabsf(u) < .53f && h > .4f && h < 1.45f) {
          c = 0xffdeded0;
          if (fabsf(u) < .43f && h > .50f && h < 1.35f) {
            c = 0xff657d83;
            if (fabsf(u) < .025f) c = 0xffd4d7cb;
          }
        }
        gable_texture[style][y][x] = mix(c, 0xff273b42, .08f);
      }
  const int rural[] = {BARN, GARAGE, CHURCH, WALL, TIMBER, TOWER, PROP};
  for (int style = 0; style < 7; style++)
    for (int floor = 0; floor < 2; floor++)
      for (int y = 0; y < 128; y++)
        for (int x = 0; x < 256; x++)
          facade_texture[8 + style][floor][y][x] = rural_facade(
              rural[style], (x + .5f) * 11.2f / 256,
              (y + .5f) * 6.f / 128 + floor * 6);
  const uint32_t colors[] = {0x9b6348, 0x76584b, 0x986a53, 0x646360,
                             0xb7794f, 0x464c51, 0xaaa79c, 0x777e70};
  for (int style = 0; style < 8; style++) {
    Building b = {.ux = 1, .color = colors[style]};
    for (int y = 0; y < 128; y++)
      for (int x = 0; x < 192; x++)
        roof_texture[style][y][x] =
            roof_material(&b, (x + .5f) * .01f, (y + .5f) * .01f);
  }
}
static inline uint32_t fogged(uint32_t c, int t) {
  uint32_t inv = (uint32_t)(256 - t), f = (uint32_t)t;
  return 0xff000000u |
         ((((c & 0xff00ff) * inv + (0xb9c9c4u & 0xff00ff) * f) >> 8) &
          0xff00ff) |
         ((((c & 0xff00) * inv + (0xb9c9c4u & 0xff00) * f) >> 8) & 0xff00);
}
/* Front-to-back heightfield terrain and CPU span rasterization for buildings.
 */
void view_zoom(View *v, float zoom) {
  zoom = clampf(zoom, 1, 48);
  if (v->zoom == zoom)
    return;
  v->zoom = zoom;
  v->focal = v->w * .78f * zoom;
  view_distance(v, v->draw_distance);
}
void view_distance(View *v, float distance) {
  v->draw_distance = distance;
  v->sample_count = 0;
  for (float d = .8f; d < distance && v->sample_count < 2048;) {
    int i = v->sample_count++;
    v->samples[i].distance = d;
    v->samples[i].scale = v->focal * .01f / d;
    v->samples[i].inverse = 1 / d;
    float detail = d / v->zoom;
    v->samples[i].lod = (uint8_t)(detail < 180   ? 0
                                  : detail < 420 ? 1
                                  : detail < 900 ? 2
                                                 : 3);
    float step = d < 70     ? .8f
                 : d < 200  ? 1.6f
                 : d < 500  ? 3.2f
                 : d < 1000 ? 6.4f
                            : 10.f;
    d += fmaxf(.8f, step / sqrtf(v->zoom));
  }
}
static uint32_t ground_color(float x, float z, int idx) {
  float fx = x * .5f - .5f, fz = z * .5f - .5f;
  int ix = (int)fx, iz = (int)fz;
  if (ix < 0 || iz < 0 || ix + 1 >= map.n || iz + 1 >= map.n)
    return color32(map.color[idx]);
  int a = iz * map.n + ix, c = a + map.n;
  return mix(mix(color32(map.color[a]), color32(map.color[a + 1]), fx - ix),
             mix(color32(map.color[c]), color32(map.color[c + 1]), fx - ix),
             fz - iz);
}
static uint32_t water_color(float x,float z,int tick) {
  static int wave[64];static bool ready;
  if(!ready){for(int i=0;i<64;i++)wave[i]=(int)(sinf(i*2*PI/64)*30);ready=true;}
  int a=((int)(x*19+z*31)-tick)&63,b=((int)(x*43-z*17)+tick/2)&63;
  int shimmer=(wave[a]+wave[b])/4,glint=wave[a]+wave[b]>49?15:0;
  return RGB(47+shimmer/2+glint,94+shimmer+glint,108+shimmer+glint);
}
static void clear_view(View *v, float pitch) {
  float focal = v->focal, hor = v->h * .5f + tanf(pitch) * focal;
  for (int y = 0; y < v->h; y++) {
    uint32_t color =
        mix(0xff72919f, 0xffc7cfbc, clampf((float)y / fmaxf(1, hor), 0, 1));
    uint32_t *p = v->pixels + (size_t)y * v->w;
    float *z = v->depth + (size_t)y * v->w;
    for (int x = 0; x < v->w; x++) {
      p[x] = color;
      z[x] = 0;
    }
  }
}
static void terrain(View *v, const Actor *cam, float yaw, float pitch) {
  int water_tick=(int)(game.time*14);
  float water_rows[4096];
  float focal = v->focal, hor = v->h * .5f + tanf(pitch) * focal,
        sy = sinf(yaw), cy = cosf(yaw);
  for(int y=0;y<v->h;y++){float delta=y+.5f-hor;water_rows[y]=fabsf(delta)>.001f?v->focal/delta:0;}
  int ceiling[4096], block[4096];
  float dx[4096], dz[4096], invx[4096], invz[4096], exit[4096], maximum[4096],
      skip[4096];
  for (int x = world_left(v); x < world_right(v); x++) {
    float offset = (x - v->w * .5f) / focal;
    dx[x] = sy - cy * offset;
    dz[x] = cy + sy * offset;
    invx[x] = fabsf(dx[x]) > 1e-6f ? 1 / dx[x] : 1e10f;
    invz[x] = fabsf(dz[x]) > 1e-6f ? 1 / dz[x] : 1e10f;
    ceiling[x] = v->h;
    block[x] = -1;
    exit[x] = maximum[x] = skip[x] = 0;
  }
  /* Depth rows keep adjacent terrain samples and framebuffer writes together.
   */
  for (int sample = 0; sample < v->sample_count; sample++) {
    float d = v->samples[sample].distance, inverse = v->samples[sample].inverse;
    int lod = v->samples[sample].lod;
    if (lod >= map.mip_count)
      lod = map.mip_count - 1;
    TerrainMip *m = &map.mips[lod];
    float fog = d / v->draw_distance;
    int fog_weight = (int)(fog * fog * 256);
    for (int x = world_left(v); x < world_right(v); x++) {
      int limit_y = ceiling[x];
      if (!limit_y || d < skip[x])
        continue;
      while (limit_y > 0 &&
             v->depth[(size_t)(limit_y - 1) * v->w + x] > inverse)
        limit_y--;
      ceiling[x] = limit_y;
      if (!limit_y)
        continue;
      float wx = cam->x + dx[x] * d, wz = cam->z + dz[x] * d;
      if (wx < 0 || wz < 0 || wx >= map.extent || wz >= map.extent) {
        ceiling[x] = 0;
        continue;
      }
      if (map.block_max) {
        int bx = (int)wx >> 5, bz = (int)wz >> 5, index = bz * map.block_n + bx;
        if (index != block[x]) {
          block[x] = index;
          maximum[x] = map.block_max[index];
          float tx = fabsf(dx[x]) > 1e-6f
                         ? ((bx + (dx[x] > 0)) * 32 - wx) * invx[x]
                         : 1e10f;
          float tz = fabsf(dz[x]) > 1e-6f
                         ? ((bz + (dz[x] > 0)) * 32 - wz) * invz[x]
                         : 1e10f;
          exit[x] = d + (tx < tz ? tx : tz);
        }
        float delta = cam->y - maximum[x];
        float projected =
            hor + delta * focal *
                      (delta < 0 ? inverse : 1 / (exit[x] > d ? exit[x] : d));
        if (projected >= limit_y + 1) {
          skip[x] = exit[x];
          continue;
        }
      }
      int index = ((int)wz >> m->shift) * m->n + ((int)wx >> m->shift);
      float height =
          d < 100 * v->zoom ? ground_at(wx, wz) * 100 : m->height[index];
      int y0 = (int)clampf(
          hor + (cam->y * 100 - height) * v->samples[sample].scale, 0, v->h);
      if (y0 >= limit_y)
        continue;
      uint32_t color = d < 100 * v->zoom ? ground_color(wx, wz, cell_at(wx, wz))
                                         : color32(m->color[index]);
      bool water=map.kind[cell_at(wx,wz)]==4;
      if(water)color=water_color(wx,wz,water_tick);
      color = fogged(color, fog_weight);
      uint32_t *p = v->pixels + (size_t)y0 * v->w + x;
      float *z = v->depth + (size_t)y0 * v->w + x;
      uint32_t fragment=color;
      for (int y = y0; y < limit_y; y++) {
        if(water && (y==y0 || !(y&3))) {
          float distance=(cam->y-height*.01f)*water_rows[y];
          if(distance>0)fragment=fogged(water_color(cam->x+dx[x]*distance,cam->z+dz[x]*distance,water_tick),fog_weight);
        }
        if (inverse > *z) {
          *p = fragment;
          *z = inverse;
        }
        p += v->w;
        z += v->w;
      }
      ceiling[x] = y0;
    }
  }
}
typedef struct {
  float right, up, z, u, v;
} CameraVertex;
typedef struct {
  float x, y, iz, uiz, viz;
} ScreenVertex;
static inline uint32_t lit(uint32_t c, int brightness, int fog) {
  unsigned shade = (unsigned)brightness;
  uint32_t color = 0xff000000u | ((((c & 0xff00ff) * shade) >> 8) & 0xff00ff) |
                   ((((c & 0xff00) * shade) >> 8) & 0xff00);
  return fog ? fogged(color, fog) : color;
}
static void triangle(View *v, ScreenVertex a, ScreenVertex b, ScreenVertex c,
                     const Building *building, const Face *face, int fog) {
  if (a.y > b.y) {
    ScreenVertex t = a;
    a = b;
    b = t;
  }
  if (b.y > c.y) {
    ScreenVertex t = b;
    b = c;
    c = t;
  }
  if (a.y > b.y) {
    ScreenVertex t = a;
    a = b;
    b = t;
  }
  int top = (int)ceilf(a.y - .5f), bottom = (int)ceilf(c.y - .5f);
  if (top < 0)
    top = 0;
  if (bottom > v->h)
    bottom = v->h;
  if (top >= bottom || c.y - a.y < .00001f)
    return;
  float long_dy = 1 / (c.y - a.y);
  unsigned profile = BUILDING_STYLE(building);
  int style = (building->variant & SURVEYED_GEOMETRY)
                  ? (int)((building->variant >> 3) & 7)
                  : (int)(building->variant % 8);
  if (profile == BARN) style = 8;
  else if (profile == GARAGE) style = 9;
  else if (profile == CHURCH) style = 10;
  else if (profile == WALL) style = 11;
  else if (profile == TIMBER) style = 12;
  else if (profile == TOWER) style = 13;
  else if (profile == PROP) style = 14;
  float repeat = style < 8 ? 3.f : 6.f;
  uint32_t gable = style < 8 ? gable_texture[style][0][0]
                    : profile == BARN ? 0xff96816b
                    : profile == GARAGE ? 0xffc4c0af : 0xffdfd5b6;
  int shade = (int)(face->shade * 256);
  uint32_t flat =
      (face->material == 1 || face->material == 3) ? building->color | 0xff000000u : 0xffc5c6ad;
  if (face->material == 2 || face->material == 4 || face->material == 5) flat = gable;
  if (profile == MISSION_MESH || profile == VEHICLE || profile==BRIDGE || profile==FERRY || profile==RAIL || (profile==INTERIOR && (face->material&0x01000000u))) flat = 0xff000000u | (face->material & 0xffffffu);
  for (int y = top; y < bottom; y++) {
    float py = y + .5f, t = (py - a.y) * long_dy;
    ScreenVertex left = {a.x + (c.x - a.x) * t, py, a.iz + (c.iz - a.iz) * t,
                         a.uiz + (c.uiz - a.uiz) * t,
                         a.viz + (c.viz - a.viz) * t};
    ScreenVertex start = py < b.y ? a : b, end = py < b.y ? b : c;
    float dy = end.y - start.y;
    if (dy < .00001f)
      continue;
    t = (py - start.y) / dy;
    ScreenVertex right = {start.x + (end.x - start.x) * t, py,
                          start.iz + (end.iz - start.iz) * t,
                          start.uiz + (end.uiz - start.uiz) * t,
                          start.viz + (end.viz - start.viz) * t};
    if (left.x > right.x) {
      ScreenVertex swap = left;
      left = right;
      right = swap;
    }
    float width = right.x - left.x;
    if (width < .00001f)
      continue;
    int x0 = (int)ceilf(left.x - .5f), x1 = (int)ceilf(right.x - .5f);
    if (x0 < world_left(v))
      x0 = world_left(v);
    if (x1 > world_right(v))
      x1 = world_right(v);
    if (x0 >= x1)
      continue;
    float iz_step = (right.iz - left.iz) / width,
          ui_step = (right.uiz - left.uiz) / width,
          vi_step = (right.viz - left.viz) / width;
    float offset = x0 + .5f - left.x, iz = left.iz + offset * iz_step,
          ui = left.uiz + offset * ui_step, vi = left.viz + offset * vi_step;
    size_t pixel = (size_t)y * v->w + x0;
    for (int x = x0; x < x1;) {
      int count = x1 - x;
      if (count > 8)
        count = 8;
      int span = count - 1;
      float z = 1 / iz, end_iz = iz + iz_step * span, end_z = 1 / end_iz;
      float u = ui * z, w = vi * z;
      float du = span ? ((ui + ui_step * span) * end_z - u) / span : 0;
      float dv = span ? ((vi + vi_step * span) * end_z - w) / span : 0;
      for (int i = 0; i < count;
           i++, pixel++, iz += iz_step, u += du, w += dv) {
        if (iz <= v->depth[pixel])
          continue;
        uint32_t color = flat;
        if (face->material == 5 && style < 8) {
          int tx = (int)clampf((u + 2) * 32, 0, 127);
          int ty = (int)clampf(w * 32, 0, 127);
          color = gable_texture[style][ty][tx];
        } else if(ground_surface(profile) && profile!=RAIL) {
          unsigned seed=building->variant&65535u;
          int iu=(int)floorf(u*5),iv=(int)floorf(w*5);unsigned noise=(unsigned)iu*73856093u^(unsigned)iv*19349663u^(seed*83492791u);
          int grain=(int)(noise%11)-5;
          if(profile==GRAVEL)grain=(int)(noise%23)-11;
          if(profile==PAVING && (((int)floorf(u*8)&7)==0 || ((int)floorf(w*8)&7)==0))grain=-14;
          color=RGB((unsigned)clampf(((flat>>16)&255)+grain,0,255),(unsigned)clampf(((flat>>8)&255)+grain,0,255),(unsigned)clampf((flat&255)+grain,0,255));
          if(profile==ASPHALT && (seed&1) && ((fabsf(u)>building->half-.19f && fabsf(u)<building->half-.07f) || (fabsf(u)<.07f && ((int)floorf(w)%8+8)%8<3)))color=0xffd5d3bd;
        } else if (face->material == 0) {
          int tx = ((int)(u * (256.f / 11.2f))) & 255,
              ty = ((int)((w < 0 ? 0 : w) * (128.f / repeat))) & 127;
          color = facade_texture[style][w >= repeat][ty][tx];
        } else if (face->material == 1) {
          int tx = ((int)(u * 100)) % 192, ty = ((int)(w * 100)) & 127;
          if (tx < 0)
            tx += 192;
          color = roof_texture[(building->variant & SURVEYED_GEOMETRY) ? building->variant & 7 : building->variant % 4][ty][tx];
          if (profile == CHURCH || profile == TOWER)
            color = building->color | 0xff000000u;
        } else if (face->material == 3) {
          /* Restrained paving joints, using metre UVs with no extra geometry. */
          if (profile == PAVING &&
              ((((int)(u * 5)) & 15) == 0 || (((int)(w * 5)) & 15) == 0))
            color = 0xff777b75;
        }
        v->pixels[pixel] = lit(color, shade, fog);
        v->depth[pixel] = iz;
      }
      ui += ui_step * count;
      vi += vi_step * count;
      x += count;
    }
  }
}
typedef struct {
  uint32_t index;
  float forward;
} BuildingOrder;
static int nearer(const void *pa, const void *pb) {
  float a = ((const BuildingOrder *)pa)->forward,
        b = ((const BuildingOrder *)pb)->forward;
  return a < b ? -1 : a > b;
}
static bool occluded(View *v, const Building *b, const Actor *cam, float sy,
                     float cy, float focal, float hor) {
  float minx = 1e9f, miny = 1e9f, maxx = -1e9f, maxy = -1e9f, nearest = 1e9f;
  for (int corner = 0; corner < 8; corner++) {
    float x = (corner & 1 ? b->xmax : b->xmin) - cam->x,
          z = (corner & 2 ? b->zmax : b->zmin) - cam->z;
    float depth = x * sy + z * cy;
    if (depth < .2f)
      return false;
    float sx = v->w * .5f + (-x * cy + z * sy) * focal / depth;
    float sy_screen =
        hor +
        (cam->y - (corner & 4 ? b->eaves + b->rise : b->base)) * focal / depth;
    if (depth < nearest)
      nearest = depth;
    if (sx < minx)
      minx = sx;
    if (sx > maxx)
      maxx = sx;
    if (sy_screen < miny)
      miny = sy_screen;
    if (sy_screen > maxy)
      maxy = sy_screen;
  }
  int x0 = (int)clampf(floorf(minx), 0, v->w),
      x1 = (int)clampf(ceilf(maxx), 0, v->w);
  int y0 = (int)clampf(floorf(miny), 0, v->h),
      y1 = (int)clampf(ceilf(maxy), 0, v->h);
  float inverse = 1 / nearest;
  for (int y = y0; y < y1; y++)
    for (int x = x0; x < x1; x++)
      if (v->depth[(size_t)y * v->w + x] < inverse)
        return false;
  return true;
}
static void buildings(View *v, const Actor *cam, float yaw, float pitch) {
  float sy = sinf(yaw), cy = cosf(yaw), focal = v->focal,
        hor = v->h * .5f + tanf(pitch) * focal;
  static BuildingOrder order[MAX_BUILDINGS];
  static uint32_t candidates[MAX_BUILDINGS],candidate_count,cached_hash;
  unsigned static_count=map.scene_heads?map.scene_base:map.building_count;
  static bool cached_enabled;
  static const Building *cached_map;
  static int cell_x=-999,cell_z=-999,cached_heading;
  static float cached_distance,cached_fov;
  float cone=(v->w*.5f-world_left(v))/v->focal,field=hypotf(1,cone);
  int bx=(int)cam->x/32,bz=(int)cam->z/32,heading=(int)floorf(yaw/(PI/16));
  const char *flag=getenv("FRANKENFORCE_BUILDING_CACHE");bool cache=flag && *flag && strcmp(flag,"0");
  if(cache && (cached_enabled!=cache || cached_map!=map.buildings || cached_hash!=map.hash ||
     bx!=cell_x || bz!=cell_z || heading!=cached_heading || cached_distance!=v->draw_distance || cached_fov!=field)) {
    candidate_count=0;float x=bx*32+16,z=bz*32+16,angle=(heading+.5f)*PI/16;
    float sy=sinf(angle),cy=cosf(angle),half=atanf(cone)+PI/32,cs=cosf(half),sn=sinf(half);
    for(uint32_t i=0;i<static_count;i++) {
      const Building *b=&map.buildings[i];float radius=v->draw_distance*field+b->radius*(1+field)+24;
      float dx=b->cx-x,dz=b->cz-z,forward=dx*sy+dz*cy,right=-dx*cy+dz*sy;
      /* Cell offset is at most 23 m; the cone includes the entire heading bin. */
      if(dx*dx+dz*dz<=radius*radius && fabsf(right)*cs-forward*sn<=2*b->radius+24)
        candidates[candidate_count++]=i;
    }
    cached_enabled=cache;cached_map=map.buildings;cached_hash=map.hash;cell_x=bx;cell_z=bz;
    cached_heading=heading;cached_distance=v->draw_distance;cached_fov=field;
  }
  cached_enabled=cache;
  size_t count_order = 0;
  for (uint32_t candidate = 0; candidate<(cache?candidate_count+map.building_count-static_count:map.building_count); candidate++) {
    uint32_t i=cache?(candidate<candidate_count?candidates[candidate]:static_count+candidate-candidate_count):candidate;
    const Building *b = &map.buildings[i];
    if(b->point_count<3 || !b->face_count)continue;
    float dx = b->cx - cam->x, dz = b->cz - cam->z;
    float forward = dx * sy + dz * cy, right = -dx * cy + dz * sy;
    if (BUILDING_STYLE(b) == VEHICLE && forward-b->radius > 600*v->zoom) continue;
    if (ground_surface(BUILDING_STYLE(b)) && forward - b->radius > 350 * v->zoom)
      continue;
    if (forward + b->radius < .2f || forward - b->radius > v->draw_distance ||
        fabsf(right) - b->radius >
            fmaxf(0, forward + b->radius) *
                ((v->w * .5f - world_left(v)) / v->focal))
      continue;
    order[count_order++] = (BuildingOrder){i, forward};
  }
  qsort(order, count_order, sizeof(BuildingOrder), nearer);
  for (size_t item = 0; item < count_order; item++) {
    const Building *b = &map.buildings[order[item].index];
    float forward = order[item].forward;
    if (occluded(v, b, cam, sy, cy, focal, hor))
      continue;
    float fog = clampf(forward / v->draw_distance, 0, 1);
    int fog_weight = (int)(fog * fog * 256);
    for (uint32_t j = 0; j < b->face_count; j++) {
      const Face *f = &b->faces[j];
      if (f->nx * cam->x + f->ny * cam->y + f->nz * cam->z <= f->plane + .0001f)
        continue;
      CameraVertex source[5], clipped[5];
      for (int k = 0; k < 3; k++) {
        const Vertex *p = &f->v[k];
        float x = p->x - cam->x, z = p->z - cam->z;
        source[k] = (CameraVertex){-x * cy + z * sy, cam->y - p->y,
                                   x * sy + z * cy, p->u, p->v};
      }
      int count = 0;
      for (int k = 0; k < 3; k++) {
        CameraVertex a = source[k], c = source[(k + 1) % 3];
        if (a.z >= .2f)
          clipped[count++] = a;
        if ((a.z < .2f) != (c.z < .2f)) {
          float t = (.2f - a.z) / (c.z - a.z);
          clipped[count++] = (CameraVertex){
              a.right + (c.right - a.right) * t, a.up + (c.up - a.up) * t, .2f,
              a.u + (c.u - a.u) * t, a.v + (c.v - a.v) * t};
        }
      }
      if (count < 3)
        continue;
      ScreenVertex screen[5];
      for (int k = 0; k < count; k++) {
        CameraVertex p = clipped[k];
        float inverse = 1 / p.z;
        screen[k] = (ScreenVertex){v->w * .5f + p.right * focal * inverse,
                                   hor + p.up * focal * inverse, inverse,
                                   p.u * inverse, p.v * inverse};
      }
      for (int k = 1; k + 1 < count; k++)
        triangle(v, screen[0], screen[k], screen[k + 1], b, f, fog_weight);
    }
  }
}
/* Prepared body surfaces retain map-space position and yaw through every view. */
static void fallen_body(View *v,const Actor *body,const Actor *cam,float yaw,float pitch) {
  float sy=sinf(yaw),cy=cosf(yaw),dx=body->x-cam->x,dz=body->z-cam->z;
  float forward=dx*sy+dz*cy,right=-dx*cy+dz*sy;
  if(forward< -2 || forward>fminf(v->draw_distance,250*v->zoom) ||
     fabsf(right)>fmaxf(0,forward)*(v->w*.5f/v->focal)+2)return;
  unsigned count;const CorpseFace *faces=visual_corpse(actor_visual_frame(body)-POSE_DIE,&count);
  float bs=sinf(body->yaw),bc=cosf(body->yaw),base=body->y-1.75f;
  float gx=clampf(ground_at(body->x+.5f,body->z)-ground_at(body->x-.5f,body->z),-.7f,.7f);
  float gz=clampf(ground_at(body->x,body->z+.5f)-ground_at(body->x,body->z-.5f),-.7f,.7f);
  float horizon=v->h*.5f+tanf(pitch)*v->focal;
  Building prop={.variant=VEHICLE<<16};Face paint={0};
  int fog=(int)(clampf(forward/v->draw_distance,0,1)*clampf(forward/v->draw_distance,0,1)*256);
  for(unsigned i=0;i<count;i++) {
    const CorpseFace *face=&faces[i];CameraVertex source[3],clipped[4];
    float nx=face->nx*bc+face->nz*bs,ny=face->ny,nz=-face->nx*bs+face->nz*bc;
    nx-=gx*ny;nz-=gz*ny;
    for(int k=0;k<3;k++) {
      const float *p=face->p[k];float wx=p[0]*bc+p[2]*bs,wz=-p[0]*bs+p[2]*bc;
      float x=body->x+wx-cam->x,z=body->z+wz-cam->z,y=base+p[1]+gx*wx+gz*wz;
      source[k]=(CameraVertex){-x*cy+z*sy,cam->y-y,x*sy+z*cy,0,0};
    }
    float wx=body->x+face->p[0][0]*bc+face->p[0][2]*bs;
    float wz=body->z-face->p[0][0]*bs+face->p[0][2]*bc;
    float wy=base+face->p[0][1]+gx*(wx-body->x)+gz*(wz-body->z);
    if(nx*(cam->x-wx)+ny*(cam->y-wy)+nz*(cam->z-wz)<=0)continue;
    int n=0;
    for(int k=0;k<3;k++) {
      CameraVertex a=source[k],b=source[(k+1)%3];
      if(a.z>=.2f)clipped[n++]=a;
      if((a.z<.2f)!=(b.z<.2f)) {
        float t=(.2f-a.z)/(b.z-a.z);
        clipped[n++]=(CameraVertex){a.right+(b.right-a.right)*t,a.up+(b.up-a.up)*t,.2f,0,0};
      }
    }
    if(n<3)continue;
    float length=sqrtf(nx*nx+ny*ny+nz*nz);
    paint.shade=.62f+.38f*fmaxf(0,(-.35f*nx+.80f*ny+.48f*nz)/length);
    paint.material=0x01000000u|(visual_skin_color(face->color,body->face)&0xffffffu);
    ScreenVertex screen[4];
    for(int k=0;k<n;k++) {
      float inverse=1/clipped[k].z;
      screen[k]=(ScreenVertex){v->w*.5f+clipped[k].right*v->focal*inverse,
         horizon+clipped[k].up*v->focal*inverse,inverse,0,0};
    }
    for(int k=1;k+1<n;k++)triangle(v,screen[0],screen[k],screen[k+1],&prop,&paint,fog);
  }
}
/* Small oriented chips on the hit surface, sharing the world's depth buffer. */
static void civilian_limb(uint32_t*p,int x,int y,int tx,int ty,int radius,uint32_t color){
  int steps=abs(tx-x)>abs(ty-y)?abs(tx-x):abs(ty-y);
  for(int i=0;i<=steps;i++){int cx=x+(steps?(tx-x)*i/steps:0),cy=y+(steps?(ty-y)*i/steps:0);
    for(int yy=cy-radius;yy<=cy+radius;yy++)for(int xx=cx-radius;xx<=cx+radius;xx++)if(xx>=0 && xx<48 && yy>=0 && yy<80 && (xx-cx)*(xx-cx)+(yy-cy)*(yy-cy)<=radius*radius)p[yy*48+xx]=color;
  }
}
static void hostages(View*v,const Actor*cam,float yaw,float pitch){
  static uint32_t images[8][10][48*80];static bool ready;
  if(!ready){
    ready=true;
    for(int d=0;d<8;d++)for(int f=0;f<10;f++){
      uint32_t*p=images[d][f];float phase=f>0 && f<9?2*PI*(f-1)/8:0,side=fabsf(sinf(d*PI/4));
      int width=(int)(9-4*side),step=f?(int)(sinf(phase)*5):0;
      uint32_t shirt=d<4?0xff7d8c99:0xff6d7d88,skin=0xffc19b78,pants=0xff615b4b;
      civilian_limb(p,24-width/2,43,21-step,66,4,pants);civilian_limb(p,24+width/2,43,27+step,66,4,pants);
      civilian_limb(p,21-step,66,18-step,69,3,0xff35382f);civilian_limb(p,27+step,66,30+step,69,3,0xff35382f);
      for(int y=19;y<44;y++)for(int x=24-width;x<=24+width;x++)p[y*48+x]=shirt;
      civilian_limb(p,24-width,23,24-width-2-step,43,3,shirt);civilian_limb(p,24+width,23,24+width+2+step,43,3,shirt);
      if(!f){civilian_limb(p,24-width,41,23,38,2,skin);civilian_limb(p,24+width,41,25,38,2,skin);civilian_limb(p,22,38,26,38,1,0xff8a7047);}
      else {civilian_limb(p,24-width-2-step,43,24-width-2-step,46,2,skin);civilian_limb(p,24+width+2+step,43,24+width+2+step,46,2,skin);}
      civilian_limb(p,24,16,24,20,3,skin);
      for(int y=4;y<18;y++)for(int x=18;x<31;x++)if((x-24)*(x-24)*2+(y-11)*(y-11)<55)p[y*48+x]=y<7 || (d>=3&&d<=5)?0xff4a4034:skin;
      if(d<3 || d>5){p[10*48+21]=0xff494436;p[10*48+27]=0xff494436;}
    }
  }
  for(int i=0;i<game.object_count;i++)if(missions[game.mission].objects[i].kind==OBJ_HOSTAGE){
    ObjectState*s=&game.objects[i];Actor person={.x=s->x,.z=s->z,.y=s->y+1.75f,.yaw=s->yaw,.hp=s->hp,.face=i%FACE_COUNT};
    if(s->hp<=0){person.death_time=1.1f;fallen_body(v,&person,cam,yaw,pitch);continue;}
    unsigned dir=actor_view_direction(&person,cam->x,cam->z),frame=s->state==HOSTAGE_BOUND?0:9;
    if(s->state==HOSTAGE_FOLLOW && s->follow>=0 && s->follow<PLAYERS && hypotf(game.actors[s->follow].x-s->x,game.actors[s->follow].z-s->z)>2.05f)frame=1+(unsigned)(s->stride*8)%8;
    sprite(v,images[dir][frame],48,80,NULL,s->x,s->y-.2f,s->z,1.08f,2.05f,cam,yaw,pitch,NULL,NULL,0,-1,0);
  }
}
static void impact_marks(View *v,const Actor *cam,float yaw,float pitch) {
  float sy=sinf(yaw),cy=cosf(yaw),hor=v->h*.5f+tanf(pitch)*v->focal;
  Building stamp={.variant=VEHICLE<<16};Face paint={.shade=1};
  for(int i=0;i<IMPACTS;i++) {
    const Impact *hit=&game.impacts[i];if(!hit->serial)continue;
    float dx=hit->x-cam->x,dz=hit->z-cam->z,forward=dx*sy+dz*cy;
    if(forward<.4f || forward>fminf(v->draw_distance,180*v->zoom))continue;
    float length=sqrtf(hit->nx*hit->nx+hit->nz*hit->nz);
    float ux=length>.01f?hit->nz/length:1,uy=0,uz=length>.01f?-hit->nx/length:0;
    float vx=hit->ny*uz,vy=hit->nz*ux-hit->nx*uz,vz=-hit->ny*ux;
    for(int layer=0;layer<2;layer++) {
      float radius=layer?.026f:.065f,offset=.018f+layer*.002f;
      paint.material=0x01000000u|(layer?0x24241fu:0x9b9683u);
      ScreenVertex screen[8];bool clipped=false;
      for(int k=0;k<8;k++) {
        float angle=k*2*PI/8,r=radius*(k%2?.78f:1);
        float x=hit->x+hit->nx*offset+(ux*cosf(angle)+vx*sinf(angle))*r-cam->x;
        float y=hit->y+hit->ny*offset+(uy*cosf(angle)+vy*sinf(angle))*r;
        float z=hit->z+hit->nz*offset+(uz*cosf(angle)+vz*sinf(angle))*r-cam->z;
        float depth=x*sy+z*cy;if(depth<.2f){clipped=true;break;}
        screen[k]=(ScreenVertex){v->w*.5f+(-x*cy+z*sy)*v->focal/depth,
          hor+(cam->y-y)*v->focal/depth,1/depth,0,0};
      }
      if(!clipped)for(int k=1;k<7;k++)triangle(v,screen[0],screen[k],screen[k+1],&stamp,&paint,0);
    }
  }
}
static void tracer_lines(View *v,const Actor *cam,float yaw,float pitch) {
  float sy=sinf(yaw),cy=cosf(yaw),horizon=v->h*.5f+tanf(pitch)*v->focal;
  for(int i=0;i<TRACERS;i++) {
    const Tracer *t=&game.tracers[i];if(!t->serial)continue;
    float dx=t->tx-t->x,dy=t->ty-t->y,dz=t->tz-t->z,length=sqrtf(dx*dx+dy*dy+dz*dz);
    if(length<.001f || t->duration<=0 || t->age>t->duration)continue;
    bool grenade=t->kind==W_FRAG || t->kind==W_SMOKE;
    float head=fminf(t->duration,t->age),tail=fmaxf(0,head-18/fmaxf(1,t->speed));
    if(grenade)tail=head;
    float px[2],py[2],iz[2];bool visible=true;
    for(int k=0;k<2;k++) {
      float time=k?head:tail,x=t->x+dx*time-cam->x,z=t->z+dz*time-cam->z,y=t->y+dy*time-4.905f*time*time;
      float forward=x*sy+z*cy;if(forward<.15f){visible=false;break;}
      iz[k]=1/forward;px[k]=v->w*.5f+(-x*cy+z*sy)*v->focal*iz[k];py[k]=horizon+(cam->y-y)*v->focal*iz[k];
    }
    if(!visible)continue;
    if(grenade) {
      int radius=(int)clampf(v->focal*.08f*iz[1],1,5),cx=(int)px[1],cy=(int)py[1];
      for(int y=cy-radius;y<=cy+radius;y++)for(int x=cx-radius;x<=cx+radius;x++)
        if(x>=world_left(v) && x<world_right(v) && y>=0 && y<v->h && iz[1]>=v->depth[(size_t)y*v->w+x])v->pixels[(size_t)y*v->w+x]=0xff48533b;
      continue;
    }
    int steps=(int)fmaxf(fabsf(px[1]-px[0]),fabsf(py[1]-py[0]))+1;if(steps>v->w+v->h)steps=v->w+v->h;
    for(int step=0;step<=steps;step++) {
      float f=step/(float)steps;int x=(int)(px[0]+(px[1]-px[0])*f),y=(int)(py[0]+(py[1]-py[0])*f);
      if(x<world_left(v) || x>=world_right(v) || y<0 || y>=v->h)continue;
      float depth=iz[0]+(iz[1]-iz[0])*f;size_t at=(size_t)y*v->w+x;
      if(depth+.0000001f>=v->depth[at])v->pixels[at]=step>steps*.75f?0xffffedab:0xffc7ba82;
    }
  }
}
static void blast_sprites(View *v,const Actor *cam,float yaw,float pitch) {
  static uint32_t fire[32*32];
  if(!fire[16*32+16])for(int y=0;y<32;y++)for(int x=0;x<32;x++)
    if(hypotf(x-15.5f,y-15.5f)<15)fire[y*32+x]=0xfff4b94e;
  float sy=sinf(yaw),cy=cosf(yaw),horizon=v->h*.5f+tanf(pitch)*v->focal;
  for(int i=0;i<SMOKES;i++) {const Blast *b=&game.blasts[i];if(!b->serial || b->age>(b->smoke?20:.45f))continue;
    float size=b->smoke?fminf(14,2+b->age*4):1+b->age*14;
    if(!b->smoke){sprite(v,fire,32,32,NULL,b->x,b->y,b->z,size,size,cam,yaw,pitch,NULL,NULL,0,-1,0);continue;}
    float dx=b->x-cam->x,dz=b->z-cam->z,depth=dx*sy+dz*cy;if(depth<.1f || depth>v->draw_distance)continue;
    float radius=size*v->focal/depth*.5f,cx=v->w*.5f+(-dx*cy+dz*sy)*v->focal/depth;
    float center=horizon+(cam->y-b->y-size*.5f)*v->focal/depth,inverse=1/depth;
    int x0=(int)fmaxf(world_left(v),cx-radius),x1=(int)fminf(world_right(v),cx+radius);
    int y0=(int)fmaxf(0,center-radius),y1=(int)fminf(v->h,center+radius);
    float fade=fminf(1,(20-b->age)*.5f);
    for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++) {
      float u=(x-cx)/radius,w=(y-center)/radius,alpha=(1-u*u-w*w)*.9f*fade;
      size_t at=(size_t)y*v->w+x;if(alpha>0 && inverse>v->depth[at])v->pixels[at]=mix(v->pixels[at],0xff8b9082,alpha);
    }
  }
}
static void disc(View *v, int cx, int cy, int radius, uint32_t c) {
  for (int y = -radius; y <= radius; y++)
    for (int x = -radius; x <= radius; x++)
      if (x * x + y * y <= radius * radius)
        pixel(v, cx + x, cy + y, c);
}
static void tactical_map(View *v, const Actor *a, bool full) {
  int size = full ? v->h - 60 : 106,
      x0 = full ? (v->w - size) / 2 : v->w - size - 14,
      y0 = full ? 30 : v->h - size - 48;
  rect(v, x0 - 3, y0 - 3, size + 6, size + 6, 0xffa5aa80);
  for (int y = 0; y < size; y++)
    for (int x = 0; x < size; x++)
      pixel(v, x0 + x, y0 + y,
            v->minimap[(y * 256 / size) * 256 + x * 256 / size]);
  if(map.ferry_building>=0) {
    int ax=x0+(int)(map.ferry_route[0]/map.extent*size),az=y0+(int)(map.ferry_route[1]/map.extent*size);
    int bx=x0+(int)(map.ferry_route[2]/map.extent*size),bz=y0+(int)(map.ferry_route[3]/map.extent*size);
    line(v,ax,az,bx,bz,0xffd8debb);disc(v,ax,az,2,0xffd8debb);disc(v,bx,bz,2,0xffd8debb);
    text_draw(v,ax+5,az-8,"SEILFAEHRE",0xffe6d29a,1);
  }
  if(full && game.mission>=0 && game.mission<mission_count){
    const Mission*m=&missions[game.mission];
    int sx=x0+(int)(m->spawn_x/map.extent*size),sz=y0+(int)(m->spawn_z/map.extent*size);
    for(int i=0;i<m->waypoint_count;i++){
      int tx=x0+(int)(m->waypoints[i].x/map.extent*size),tz=y0+(int)(m->waypoints[i].z/map.extent*size);
      line(v,sx,sz,tx,tz,0xff819777);disc(v,tx,tz,2,0xffd5c795);
      char label[8];snprintf(label,sizeof label,"W%d",i+1);text_draw(v,tx+4,tz-4,label,0xffd5c795,1);sx=tx;sz=tz;
    }
    if(m->waypoint_count)line(v,sx,sz,x0+(int)(m->goals[0].x/map.extent*size),y0+(int)(m->goals[0].z/map.extent*size),0xff819777);
  }
  for(int i=0;i<game.object_count;i++){
    int kind=missions[game.mission].objects[i].kind;ObjectState*o=&game.objects[i];
    if(kind!=OBJ_HOSTAGE && kind!=OBJ_TOWER && kind!=OBJ_TRUCK && kind!=OBJ_PICKUP)continue;
    int x=x0+(int)(o->x/map.extent*size),z=y0+(int)(o->z/map.extent*size);disc(v,x,z,2,o->hp>0?0xff9ecbda:0xff666b61);
    if(full){char label[12];snprintf(label,sizeof label,"%c%d",kind==OBJ_HOSTAGE?'G':kind==OBJ_TOWER?'T':'F',i+1);text_draw(v,x+4,z+3,label,0xffa4c5cf,1);}
  }
  int next=mission_next();
  if(next>=0) {
    int sx=x0+(int)(a->x/map.extent*size),sz=y0+(int)(a->z/map.extent*size);
    for(int k=next;k<OBJECTIVES;k++)if(!game.objectives[k].done){
      int tx=x0+(int)(game.objectives[k].x/map.extent*size),tz=y0+(int)(game.objectives[k].z/map.extent*size);
      line(v,sx,sz,tx,tz,k==next?0xffead28b:0xff819777);sx=tx;sz=tz;
    }
    text_draw(v,x0,y0+size+17,mission_action(game.mission,next),0xffead28b,1);
  }
  for (int k = 0; k < OBJECTIVES; k++) {
    Objective *o = &game.objectives[k];
    int x = x0 + (int)(o->x / map.extent * size),
        y = y0 + (int)(o->z / map.extent * size);
    disc(v, x, y, 3, o->done ? 0xff6cdfb4 : 0xfff0b857);
    char s[2] = {(char)('A' + k), 0};
    text_draw(v, x + 5, y - 3, s, 0xffffffff, 1);
  }
  for (int i = 0; i < PLAYERS; i++)
    if (game.actors[i].active) {
      Actor *p = &game.actors[i];
      disc(v, x0 + (int)(p->x / map.extent * size),
           y0 + (int)(p->z / map.extent * size), 2, 0xffd8f6dd);
    }
  int px = x0 + (int)(a->x / map.extent * size),
      py = y0 + (int)(a->z / map.extent * size);
  line(v, px, py, px + (int)(sinf(a->yaw) * 9), py + (int)(cosf(a->yaw) * 9),
       0xffffffff);
  text_draw(v, x0, y0 + size + 7,
            full ? "SEKTOR 01 / 4.096 KM / N OBEN" : "N / 4.096 KM", 0xffc9d6c1,
            1);
}
/* North-up local GPS; only teammates and mission waypoints are marked. */
static void gps(View *v, const Actor *a) {
  const int size=80, x0=10, y0=49;
  rect(v,x0-2,y0-2,size+4,size+4,0xff67765c);
  for(int y=0;y<size;y++) for(int x=0;x<size;x++) {
    int mx=(int)((a->x+(x-size/2)*4)/map.extent*256);
    int mz=(int)((a->z+(y-size/2)*4)/map.extent*256);
    pixel(v,x0+x,y0+y,mx>=0&&mx<256&&mz>=0&&mz<256 ?
          v->minimap[mz*256+mx] : 0xff172018);
  }
  for(int i=0;i<OBJECTIVES+PLAYERS;i++) {
    float dx,dz; uint32_t color;
    if(i<OBJECTIVES) {
      Objective *o=&game.objectives[i];
      dx=o->x-a->x;dz=o->z-a->z;color=o->done?0xff75b49b:0xffe6c179;
    } else {
      Actor *p=&game.actors[i-OBJECTIVES];if(!p->active)continue;
      dx=p->x-a->x;dz=p->z-a->z;color=0xffd0dbad;
    }
    int x=(int)(dx/4)+size/2,y=(int)(dz/4)+size/2;
    if(x>2&&x<size-3&&y>2&&y<size-3)disc(v,x0+x,y0+y,2,color);
  }
  int x=x0+size/2,y=y0+size/2;
  line(v,x,y,x+(int)(sinf(a->yaw)*9),y+(int)(cosf(a->yaw)*9),0xffffffff);
  text_draw(v,x0,y0+size+5,"N / 320 M",0xffbdc8a9,1);
}
static void combat_hud(View *v, const Actor *a, float yaw) {
  uint32_t pale=0xffc8d2b5,gold=0xffd1ba7e,dim=0xff71816a;
  char s[120];int cx=v->w/2, nearest=-1,done=0;float distance=1e9f;
  for(int k=0;k<OBJECTIVES;k++) {
    Objective *o=&game.objectives[k];done+=o->done;
    float d=hypotf(a->x-o->x,a->z-o->z);
    if(!o->done&&d<distance){nearest=k;distance=d;}
  }
  rect(v,6,6,v->w-12,32,0xff172119);
  /* The posture silhouette shares the health bar's muted palette. */
  if(a->water_state==WATER_SWIM || a->stance==LIE) {
    disc(v,24,24,3,pale);line(v,8,27,19,26,pale);line(v,8,29,18,27,pale);line(v,18,27,27,28,pale);
    if(a->water_state==WATER_SWIM){line(v,8,33,26,33,dim);line(v,10,35,23,35,dim);}
  } else if(a->stance==KNEEL) {
    disc(v,18,18,3,pale);rect(v,15,22,6,6,pale);line(v,18,28,12,32,pale);line(v,12,32,8,32,pale);
    line(v,19,28,24,28,pale);line(v,24,28,24,33,pale);line(v,20,24,27,25,pale);
  } else {
    disc(v,17,13,3,pale);rect(v,14,17,7,9,pale);
    line(v,15,25,13,33,pale);line(v,20,25,22,33,pale);
    line(v,13,19,10,26,pale);line(v,21,19,26,23,pale);
  }
  rect(v,31,11,4,22,dim);
  int hp=(int)(clampf(a->hp/kits[a->kit].health,0,1)*22);
  rect(v,31,33-hp,4,hp,a->hp>kits[a->kit].health*.3f?pale:0xffdd896c);
  snprintf(s,sizeof s,"%03d",(int)a->hp);text_draw(v,41,11,s,pale,1);
  text_draw(v,41,25,a->water_state==WATER_SWIM?"SCHWIMMEN":a->water_state==WATER_WADE?"WATEN":a->stance==LIE?"LIEGEN":a->stance==KNEEL?"KNIEN":a->speed>5?"SPRINT":a->speed>.15f?"LAUFEN":"STEHEN",dim,1);
  text_draw(v,102,11,weapons[a->weapon].name,pale,1);
  for(int k=0;k<4;k++){char label[4];snprintf(label,sizeof label,"%d",k+1);text_draw(v,246+k*18,25,label,k==a->slot?gold:dim,1);}
  if(a->weapon==W_KNIFE)snprintf(s,sizeof s,"BEREIT");
  else snprintf(s,sizeof s,"%02d + %03d",a->ammo,inventory_reserve(a));
  text_draw(v,102,25,s,gold,1);
  rect(v,157,25,4,6,a->ammo>0&&a->reload<=0?gold:dim);
  text_draw(v,169,25,a->reload>0?"LADEN":a->weapon==W_KNIFE?"MESSER":a->weapon>=W_FRAG?"WURF":a->weapon==W_RIFLE || a->weapon==W_SMG?"AUTO":"EINZEL",dim,1);
  int right=v->w-176;
  snprintf(s,sizeof s,"ZIELE %d/%d  %02d:%02d",done,OBJECTIVES,
           (int)game.time/60,(int)game.time%60);
  text_draw(v,right,11,s,pale,1);
  nearest=mission_next();if(nearest>=0)distance=hypotf(a->x-game.objectives[nearest].x,a->z-game.objectives[nearest].z);
  if(nearest>=0)snprintf(s,sizeof s,"WEGPUNKT %c / %04d M",'A'+nearest,(int)distance);
  else snprintf(s,sizeof s,game.goal_count?"ALLE ZIELE ERFUELLT":"FREIER EINSATZ");
  if(nearest>=0){
    const MissionGoal*g=&missions[game.mission].goals[nearest];
    if(g->kind==GOAL_ELIMINATE){int alive=0;for(int i=PLAYERS;i<ACTORS;i++)alive+=game.actors[i].active && game.actors[i].hp>0;snprintf(s,sizeof s,"GEGNER UEBRIG: %d",alive);}
    if(g->kind==GOAL_RESCUE || g->kind==GOAL_DESTROY){
      int total=0,complete=0;
      for(int i=0;i<game.object_count;i++){int kind=missions[game.mission].objects[i].kind;
        bool match=g->kind==GOAL_RESCUE?kind==OBJ_HOSTAGE:(g->target?i==g->target-1:(kind==OBJ_TRUCK || kind==OBJ_PICKUP));
        if(match && (!g->target || i==g->target-1)){total++;complete+=g->kind==GOAL_RESCUE?game.objects[i].state==HOSTAGE_SAFE:game.objects[i].hp<=0;}
      }
      snprintf(s,sizeof s,g->kind==GOAL_RESCUE?"GEISELN GERETTET %d/%d":"FAHRZEUGE %d/%d",complete,total);
    }
  }
  text_draw(v,right,25,s,gold,1);
  if(v->zoom==1)gps(v,a);
  float heading=fmodf(180-yaw*180/PI+360,360);
  int y=v->h-51;
  rect(v,cx-96,y-5,192,24,0xff172119);
  for(int degrees=0;degrees<360;degrees+=15) {
    float d=fmodf(degrees-heading+540,360)-180;
    if(fabsf(d)>85)continue;
    int x=cx+(int)d;
    line(v,x,y+7,x,y+(degrees%90==0?1:4),pale);
    if(degrees%90==0) {
      const char *names[]={"N","O","S","W"};
      text_draw(v,x-3,y-4,names[degrees/90],pale,1);
    }
  }
  line(v,cx,y+8,cx-3,y+12,gold);line(v,cx,y+8,cx+3,y+12,gold);
  if(nearest>=0) {
    Objective *o=&game.objectives[nearest];
    float bearing=180-atan2f(o->x-a->x,o->z-a->z)*180/PI;
    float d=fmodf(bearing-heading+540,360)-180;
    int x=cx+(int)clampf(d,-89,89);
    text_draw(v,x-3,y-13,(char[]){(char)('A'+nearest),0},gold,1);
  }
  snprintf(s,sizeof s,"%03d",(int)heading);
  text_draw(v,cx+103,y+2,s,pale,1);
}
static void weapon(View *v, Actor *a) {
  const Visual *image = visual_weapon((unsigned)a->weapon);
  int size = (int)(v->h * .65f);
  int x0 = v->w / 2 - (int)(size * .12f);
  int bottom = v->h + (int)(sinf(game.time * 8) * 2 *
      (fabsf(a->input.forward) + fabsf(a->input.strafe)));
  if(a->stance==KNEEL)bottom+=size/20;
  if(a->stance==LIE)bottom+=size/30;
  if (a->reload > 0) bottom += size / 7;
  if (a->flash > 0) bottom += size / 60;
  int y0 = bottom - size;
  int texture_x[4096];
  int left = x0 < 0 ? 0 : x0, right = x0+size < v->w ? x0+size : v->w;
  float scale = (float)image->w / size;
  for (int x = left; x < right; x++) texture_x[x] = (int)((x-x0)*scale);
  for (int y = y0 < 0 ? 0 : y0; y < bottom && y < v->h; y++) {
    unsigned sy = (unsigned)((y-y0) * (int)image->h / size);
    for (int x = left; x < right; x++) {
      unsigned sx = (unsigned)texture_x[x];
      uint32_t c = image->pixels[sy * image->w + sx];
      unsigned alpha = c >> 24;
      if (!alpha) continue;
      size_t at = (size_t)y * v->w + x;
      if (alpha >= 250) v->pixels[at] = c;
      else {
        uint32_t d = v->pixels[at];
        unsigned r = (((c>>16)&255)*alpha + ((d>>16)&255)*(255-alpha))/255;
        unsigned g = (((c>>8)&255)*alpha + ((d>>8)&255)*(255-alpha))/255;
        unsigned b = ((c&255)*alpha + (d&255)*(255-alpha))/255;
        v->pixels[at] = 0xff000000u | (r<<16) | (g<<8) | b;
      }
    }
  }
  if (a->flash > 0 && a->weapon<W_FRAG) {
    static const float muzzle_x[3] = {.453f,.425f,.465f};
    static const float muzzle_y[3] = {.349f,.362f,.396f};
    unsigned type = (unsigned)a->weapon%3;
    float mx=a->weapon==W_HEAVY?.4645f:a->weapon==W_PISTOL?.5499f:muzzle_x[type];
    float my=a->weapon==W_HEAVY?.3609f:a->weapon==W_PISTOL?.4991f:muzzle_y[type];
    int x = x0 + (int)(size * mx);
    int y = y0 + (int)(size * my);
    disc(v, x, y, 7, 0xffffbd53);
    disc(v, x, y, 3, 0xffffefac);
  }
}
static void sprite_occlusion(View *v) {
  for (int by = 0; by < v->cover_h; by++)
    for (int bx = 0; bx < v->cover_w; bx++) {
      float nearest = 1e10f;
      int bottom = (by + 1) * 16, right = (bx + 1) * 16;
      if (bottom > v->h)
        bottom = v->h;
      if (right > v->w)
        right = v->w;
      for (int y = by * 16; y < bottom && nearest > 0; y++)
        for (int x = bx * 16; x < right; x++) {
          float d = v->depth[y * v->w + x];
          if (d < nearest)
            nearest = d;
        }
      v->sprite_cover[by * v->cover_w + bx] = nearest;
    }
}
void render(View *v, int player, float yaw, float pitch, bool tactical,
            bool help, const char *status, float fps) {
  make_sprites();
  make_materials();
  Actor *a = &game.actors[player < 0 ? 0 : player];
  Actor cam = *a;
  cam.yaw = yaw;cam.y=actor_eye(a);
  uint64_t phase = ff_perf_counter();
  double ms = 1000.0 / ff_perf_frequency();
  clear_view(v, pitch);
  uint64_t now = ff_perf_counter();
  double clear_ms = (now - phase) * ms;
  phase = now;
  buildings(v, &cam, yaw, pitch);
  now = ff_perf_counter();
  v->building_ms += (now - phase) * ms;
  phase = now;
  terrain(v, &cam, yaw, pitch);
  now = ff_perf_counter();
  v->terrain_ms += clear_ms + (now - phase) * ms;
  phase = now;
  impact_marks(v,&cam,yaw,pitch);
  sprite_occlusion(v);
  float syaw = sinf(yaw), cyaw = cosf(yaw),
        cone = (v->w * .5f - world_left(v)) / v->focal;
  for (int z = 0; z < map.block_n; z++)
    for (int x = 0; x < map.block_n; x++) {
      if (!map.forest)
        continue;
      ForestPatch *p = &map.forest[z * map.block_n + x];
      if (!p->count)
        continue;
      float wx = x * 32 + 16, wz = z * 32 + 16, dx = wx - cam.x,
            dz = wz - cam.z, d = dx * syaw + dz * cyaw,
            right = -dx * cyaw + dz * syaw;
      if (d < -32 || d > v->draw_distance + 32 ||
          fabsf(right) > fmaxf(0, d + 32) * cone + 32)
        continue;
      /* Zoom restores individual trees: LOD follows screen size, not range
       * alone. */
      if (!p->garden && d > 320 * v->zoom && p->count >= 5 && p->high - p->low < 45) {
        sprite(v, forest_sprite[(x * 7 + z) % 3+(p->mature?3:0)], 128, 96,
               forest_bounds[(x * 7 + z) % 3+(p->mature?3:0)], wx, p->low, wz, 38,
               p->high - p->low, &cam, yaw, pitch,NULL,NULL,0,-1,0);
        continue;
      }
      for (uint32_t i = p->first; i < p->first + p->count; i++) {
        Tree *t = &map.trees[i];
        bool shrub = t->variant >= 3 && t->variant <= 5;
        float forward = (t->x - cam.x) * syaw + (t->z - cam.z) * cyaw;
        if (t->variant >= 3 && t->variant < 16 && forward > (shrub ? 180 : 420) * v->zoom) continue;
        unsigned variant = shrub ? t->variant - 3 : t->variant>=16?(t->variant-16)%3+3:t->variant%3;
        sprite(v, shrub ? shrub_sprite[variant] : tree_sprite[variant], 64, 64,
               shrub ? shrub_bounds[variant] : tree_bounds[variant],
               t->x, map.tree_ground[i], t->z,
               t->size * (shrub ? 1.6f : .8f), t->size, &cam, yaw, pitch,NULL,NULL,0,-1,0);
      }
    }
  for (int i = 0; i < ACTORS; i++) {
    Actor *b = &game.actors[i];
    if (i == player || !b->active)
      continue;
    if(b->hp<=0){fallen_body(v,b,&cam,yaw,pitch);continue;}
    unsigned dir=actor_view_direction(b,cam.x,cam.z);
    unsigned frame = actor_visual_frame(b);
    const Visual *image = visual_soldier((unsigned)dir, frame);
    sprite(v, image->pixels, image->w, image->h, NULL, b->x, b->y - 1.77f,
           b->z, 2.08f*image->w/112, 2.08f, &cam, yaw, pitch,image,
           (frame<POSE_HIT || (frame>=POSE_SWIM && frame<POSE_CROUCH))?visual_head((unsigned)b->face,dir):NULL,
           b->water_state==WATER_SWIM?(int)roundf(-.025f*cosf(b->stride*4*PI)*112/2.08f):
             b->speed>.15f?(int)roundf(-.014f*cosf(b->stride*4*PI)*112/2.08f):0,b->face,
           b->water_state==WATER_SWIM?(int)roundf(-.65f*sinf(dir*PI/4)*112/2.08f):0);
  }
  hostages(v,&cam,yaw,pitch);
  uint32_t flag[16 * 48];
  for (int k = 0; k < OBJECTIVES; k++) {
    Objective *o = &game.objectives[k];
    int kind=missions[game.mission].goals[k].kind;
    if(kind==GOAL_ELIMINATE)continue;
    for (int y = 0; y < 48; y++)
      for (int x = 0; x < 16; x++)
        flag[y * 16 + x] = (x == 2 || x == 3) ? 0xffb6bbae
                           : (y > 2 && y < 19 && x > 3)
                               ? (o->done ? 0xff55b694 : 0xffe5b653)
                               : 0;
    if(kind==GOAL_CAPTURE)sprite(v, flag, 16, 48, NULL, o->x, ground_at(o->x, o->z), o->z, 1.8f, 5.4f,
           &cam, yaw, pitch,NULL,NULL,0,-1,0);
    float dx = o->x - cam.x, dz = o->z - cam.z,
          d = dx * sinf(yaw) + dz * cosf(yaw);
    if (d > 1) {
      float focal = v->focal;
      int sx =
          (int)(v->w * .5f + (-dx * cosf(yaw) + dz * sinf(yaw)) * focal / d);
      int sy = (int)(v->h * .5f + tanf(pitch) * focal +
                     (cam.y - ground_at(o->x, o->z) - 7) * focal / d);
      sy = (int)clampf(sy, 65, v->h - 80);
      if (sx > 16 && sx < v->w - 55) {
        char s[32];
        snprintf(s, sizeof s, "%c %03dM", 'A' + k, (int)hypotf(dx, dz));
        text_draw(v, sx - 15, sy, s, o->done ? 0xff7de1ba : 0xffffd18a, 1);
      }
    }
  }
  now = ff_perf_counter();
  v->sprite_ms += (now - phase) * ms;
  phase = now;
  blast_sprites(v,&cam,yaw,pitch);
  View *original_view = v;
  if (v->zoom > 1) {
    int cx = v->w / 2, cy = v->h / 2, radius = v->h * 43 / 100;
    for (int y = 0; y < v->h; y++) {
      int dy = y - cy;
      int half =
          abs(dy) < radius ? (int)sqrtf((float)(radius * radius - dy * dy)) : 0;
      rect(v, 0, y, cx - half, 1, 0xff080c09);
      rect(v, cx + half, y, v->w - cx - half, 1, 0xff080c09);
    }
    uint32_t ink = 0xff162019;
    line(v, cx - radius, cy, cx + radius, cy, ink);
    line(v, cx, cy - radius, cx, cy + radius, ink);
    /* Tick spacing represents 1 milliradian at every magnification. */
    float spacing = v->focal * .001f;
    for (int i = -4; i <= 4; i++) {
      if (!i)
        continue;
      int delta = (int)(i * spacing), tick = v->h / 180 + 1;
      if (abs(delta) < radius) {
        line(v, cx + delta, cy - tick, cx + delta, cy + tick, ink);
        line(v, cx - tick, cy + delta, cx + tick, cy + delta, ink);
      }
    }
    char label[32];
    snprintf(label, sizeof label, "%.0fX / 1 MIL", v->zoom);
    int scale = v->h / 360;
    if (scale < 1)
      scale = 1;
    text_draw(v, cx - 40 * scale, cy + radius - 15 * scale, label, 0xffb5c490,
              scale);
  } else if (a->hp > 0) {
    if(a->water_state!=WATER_SWIM)weapon(v,a);
  }
  if (a->hit > 0) {
    rect(v, 0, 0, v->w, 3, 0xffc65b4a);
    rect(v, 0, v->h - 3, v->w, 3, 0xffc65b4a);
  }
  tracer_lines(v,&cam,yaw,pitch);
  if (v->hide_hud) {
    original_view->ui_ms += (ff_perf_counter() - phase) * ms;
    original_view->render_calls++;
    return;
  }
  View hud = *v;
  int ui_scale = v->h / 360;
  if (ui_scale < 1)
    ui_scale = 1;
  hud.ui_scale = ui_scale;
  hud.stride = v->w;
  hud.w = v->w / ui_scale;
  hud.h = v->h / ui_scale;
  v = &hud;
  uint32_t pale = 0xffc8d2b5, gold = 0xffb5c490;
  char s[160];
  int cx = v->w / 2, cy = v->h / 2;
  combat_hud(v,a,yaw);
  (void)fps;
  for(int k=0;k<OBJECTIVES;k++) {
    Objective *o=&game.objectives[k];
    int kind=missions[game.mission].goals[k].kind;
    if(kind!=GOAL_CAPTURE && kind!=GOAL_CLEAR && kind!=GOAL_TOWER)continue;
    if (!o->done && hypotf(a->x - o->x, a->z - o->z) < 12) {
      text_draw(v, cx - 96, cy + 35, mission_action(game.mission,k), gold,
                1);
      rect(v, cx - 70, cy + 47, 140, 3, 0xff2a3929);
      rect(v, cx - 70, cy + 47, (int)(140 * o->progress / 5), 3, gold);
    }
  }
  if (v->zoom == 1 && a->water_state!=WATER_SWIM) {
    line(v, cx - 5, cy, cx - 2, cy, pale);
    line(v, cx + 2, cy, cx + 5, cy, pale);
    line(v, cx, cy - 5, cx, cy - 2, pale);
    line(v, cx, cy + 2, cx, cy + 5, pale);
  }
  if (tactical)
    tactical_map(v, a, true);
  if (help) {
    int x = v->w / 2 - 145, y = v->h / 2 - 68;
    rect(v, x - 8, y - 8, 306, 145, 0xff1b281d);
    text_draw(v, x, y, missions[game.mission].name, gold, 1);
    text_draw(v, x, y + 17,
              "WASD / MAUS ODER PFEILE\nSHIFT RENNEN / LEER SPRINGEN\nC KNIEN / X LIEGEN: UMSCHALTEN\nLMB "
              "SCHIESSEN / R NACHLADEN\n1-4 WAFFEN / RAD WECHSEL\nRMB/Z ZIELFERNROHR; RAD ZOOM\nE INTERAGIEREN / "
              "ESC MENUE\nF5 AUFLOESUNG / F11 "
              "VOLLBILD\nM KARTE / F1 HILFE AUS",
              pale, 1);
    text_draw(v, x, y + 115, status, gold, 1);
  }
  if(map.ferry_building>=0 && a->hp>0) {
    float x=map.ferry_route[0]+(map.ferry_route[2]-map.ferry_route[0])*game.ferry_position;
    float z=map.ferry_route[1]+(map.ferry_route[3]-map.ferry_route[1])*game.ferry_position;
    bool aboard=hypotf(a->x-x,a->z-z)<3;
    bool dock=hypotf(a->x-map.ferry_route[0],a->z-map.ferry_route[1])<10 || hypotf(a->x-map.ferry_route[2],a->z-map.ferry_route[3])<10;
    if(aboard || dock)text_draw(v,cx-96,cy+55,fabsf(game.ferry_target-game.ferry_position)>.001f?"SEILFAEHRE UNTERWEGS":aboard?"E: SEILFAEHRE STARTEN":"E: SEILFAEHRE RUFEN",gold,1);
  }
  if(a->water_state==WATER_SWIM)text_draw(v,cx-72,cy+35,"SCHWIMMEN / WAFFE VERSTAUT",gold,1);
  if (a->reload > 0)
    text_draw(v, cx - 30, cy + 20, "NACHLADEN", gold, 1);
  if (a->hp <= 0) {
    snprintf(s, sizeof s, "VERWUNDET / RESPAWN %d", (int)ceilf(a->respawn));
    text_draw(v, cx - 78, cy - 20, s, gold, 1);
  }
  int nearby=mission_object_at(a->x,a->z,3);
  if(nearby>=0 && game.objects[nearby].hp>0){
    int kind=missions[game.mission].objects[nearby].kind;
    if(kind==OBJ_HOSTAGE && game.objects[nearby].state==HOSTAGE_BOUND)text_draw(v,cx-72,cy+60,"E: GEISEL BEFREIEN",gold,1);
    if(kind==OBJ_AMMO){char hint[80];snprintf(hint,sizeof hint,"E: MUNITION / %d VORRAETE",game.objects[nearby].uses);text_draw(v,cx-86,cy+60,hint,gold,1);}
  }
  if(game.failed)text_draw(v,cx-90,44,"MISSION GESCHEITERT",0xffdf8d73,1);
  if (game.won)
    text_draw(v, cx - 90, 44, "MISSION ERFUELLT", gold, 1);

  original_view->ui_ms += (ff_perf_counter() - phase) * ms;
  original_view->render_calls++;
}
void save_ppm(View *v, const char *path) {
  char native[1024];
  ff_native_path(native, sizeof native, path);
  FILE *f = fopen(native, "wb");
  if (!f) {
    perror(path);
    return;
  }
  fprintf(f, "P6\n%d %d\n255\n", v->w, v->h);
  for (int i = 0; i < v->w * v->h; i++) {
    uint32_t c = v->pixels[i];
    unsigned char rgb[3] = {(unsigned char)(c >> 16), (unsigned char)(c >> 8),
                            (unsigned char)c};
    fwrite(rgb, 1, 3, f);
  }
  fclose(f);
  printf("SCREENSHOT %s\n", path);
}

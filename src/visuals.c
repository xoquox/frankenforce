#include "visuals.h"
#include "platform.h"
#include <stdio.h>
#include <stdlib.h>
#include <zlib.h>

#define VISUAL_COUNT 179
static Visual images[VISUAL_COUNT];
static size_t memory;
static bool ready;

static void release(void) {
  for (unsigned i = 0; i < VISUAL_COUNT; i++) {
    free(images[i].pixels);
    images[i].pixels = NULL;
  }
  memory = 0;
  ready = false;
}
static unsigned little16(const unsigned char *p) {
  return p[0] | ((unsigned)p[1] << 8);
}
bool visuals_load(void) {
  if (ready) return true;
  char path[128];
  ff_native_path(path, sizeof path, "assets/visuals.ffz");
  gzFile f = gzopen(path, "rb");
  if (!f) {
    fprintf(stderr, "Missing prepared graphics: assets/visuals.ffz\n");
    return false;
  }
  unsigned char header[12];
  bool ok = gzread(f, header, 12) == 12;
  const unsigned char magic[8] = {'F','F','A','R','T','0','0','1'};
  for (unsigned i = 0; i < 8 && ok; i++) ok = header[i] == magic[i];
  ok = ok && little16(header + 8) == VISUAL_COUNT && !header[10] && !header[11];
  for (unsigned i = 0; i < VISUAL_COUNT && ok; i++) {
    unsigned char wh[4];
    if (gzread(f, wh, 4) != 4) { ok = false; break; }
    Visual *v = &images[i];
    v->w = little16(wh); v->h = little16(wh + 2);
    unsigned expected_w = i < 3 ? 512 : i < 35 ? 96 : 144;
    unsigned expected_h = i < 3 ? 512 : i < 35 ? 144 : 96;
    if (v->w != expected_w || v->h != expected_h) { ok = false; break; }
    size_t bytes = (size_t)v->w * v->h * 4;
    v->pixels = malloc(bytes);
    if (!v->pixels || gzread(f, v->pixels, (unsigned)bytes) != (int)bytes) {
      ok = false; break;
    }
    unsigned char *raw = (unsigned char *)v->pixels;
    for (unsigned p = 0; p < v->w * v->h; p++) {
      unsigned char *c = raw + p * 4;
      uint32_t value = (uint32_t)c[0] | ((uint32_t)c[1] << 8) |
                       ((uint32_t)c[2] << 16) | ((uint32_t)c[3] << 24);
      /* World sprites use a cutout; filtering fringes must not write depth. */
      v->pixels[p] = i >= 3 && c[3] < 128 ? 0 : value;
    }
    memory += bytes;
  }
  if (ok && gzgetc(f) != -1) ok = false;
  int error;
  gzerror(f, &error);
  if (error != Z_OK && error != Z_STREAM_END) ok = false;
  if (gzclose(f) != Z_OK) ok = false;
  if (!ok) { release(); fprintf(stderr, "Invalid prepared graphics\n"); return false; }
  ready = true;
  atexit(release);
  return true;
}
size_t visuals_bytes(void) { return memory; }
const Visual *visual_weapon(unsigned weapon) { return &images[weapon % 3]; }
const Visual *visual_soldier(unsigned direction, unsigned frame) {
  return &images[3 + (frame % 4) * 8 + direction % 8];
}
const Visual *visual_vehicle(unsigned variant, unsigned direction) {
  return &images[35 + (variant % 9) * 16 + direction % 16];
}

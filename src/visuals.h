#ifndef FF_VISUALS_H
#define FF_VISUALS_H
#include "types.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef struct {
  uint32_t *pixels;
  uint8_t *indices;
  unsigned w,h;
} Visual;
bool visuals_load(void);
size_t visuals_bytes(void);
const Visual *visual_weapon(unsigned weapon);
const Visual *visual_soldier(unsigned direction,unsigned frame);
const Visual *visual_head(unsigned face,unsigned direction);
const Visual *visual_preview(unsigned weapon,unsigned kit,unsigned frame);
const Visual *visual_portrait(unsigned face);
const uint32_t *visual_colors(int face);
static inline uint32_t visual_texel(const Visual *v,unsigned at,const uint32_t *colors) {
  return v->indices?colors[v->indices[at]]:v->pixels[at];
}
#endif

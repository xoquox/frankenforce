#ifndef FF_VISUALS_H
#define FF_VISUALS_H
#include "types.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef struct {
  uint32_t *pixels;
  unsigned w, h;
} Visual;
bool visuals_load(void);
size_t visuals_bytes(void);
const Visual *visual_weapon(unsigned weapon);
const Visual *visual_soldier(unsigned direction, unsigned frame);
const Visual *visual_vehicle(unsigned variant, unsigned direction);
#endif

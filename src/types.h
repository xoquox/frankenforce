#ifndef FRANKENFORCE_TYPES_H
#define FRANKENFORCE_TYPES_H
#if defined(FF_CLASSIC_MAC)
/* Classic SDL supplies fixed-width types through MacTypes.h. */
#include <SDL.h>
#ifndef UINT32_MAX
#define UINT32_MAX ((uint32_t)0xffffffffUL)
#endif
#ifndef UINT64_C
#define UINT64_C(n) n##ULL
#endif
#else
#include <stdint.h>
#endif
typedef char FFInteger32MustHaveFourBytes[(sizeof(uint32_t) == 4) ? 1 : -1];
typedef char FFInteger64MustHaveEightBytes[(sizeof(uint64_t) == 8) ? 1 : -1];
#endif

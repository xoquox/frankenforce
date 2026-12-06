#ifndef FRANKENFORCE_PLATFORM_H
#define FRANKENFORCE_PLATFORM_H
#include "types.h"
#include <stdbool.h>
#include <stddef.h>

#if defined(FF_CLASSIC_MAC) && !defined(FF_SDL_NET)
#error Classic Mac OS requires SDL_net 1.2.7 (FF_SDL_NET)
#endif

/* Path arguments use portable '/' separators; Classic Mac uses HFS ':' paths.
 */
void ff_native_path(char *out, size_t size, const char *path);
bool ff_config_path(char *out, size_t size);
bool ff_config_parents(const char *path);
bool ff_replace_file(const char *source, const char *destination);
/* Changes only the game window; never requests a display mode change. */
int ff_desktop_fullscreen(bool enabled);
unsigned long ff_process_id(void);
uint32_t ff_session_token(void);
#endif

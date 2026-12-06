#include "video.h"
#include "platform.h"
#include <stdlib.h>
#include <string.h>
#if defined(FF_CLASSIC_MAC)
#include <Timer.h>
#elif defined(_WIN32)
#include <windows.h>
#elif defined(__APPLE__)
#include <mach/mach_time.h>
#else
#include <time.h>
#endif
struct FFWindow {
  SDL_Surface *screen, *scaled;
  int width, height;
  bool fullscreen;
};
static FFEvent queue[64];
static unsigned queue_head, queue_count;
static uint8_t keyboard[FF_KEY_COUNT];
static FFWindow *current;
static bool relative, text_enabled;
static void grab(void) {
  SDL_WM_GrabInput(relative ? SDL_GRAB_ON : SDL_GRAB_OFF);
  SDL_ShowCursor(relative ? SDL_DISABLE : SDL_ENABLE);
}
static int video_mode(FFWindow *w, int width, int height, bool fullscreen) {
  SDL_Surface *screen = SDL_SetVideoMode(width, height, 32,
                                         SDL_SWSURFACE | SDL_RESIZABLE);
  if (!screen) {
    w->screen = SDL_GetVideoSurface();
    return -1;
  }
  w->screen = screen;
  w->width = width;
  w->height = height;
  w->fullscreen = fullscreen;
  grab();
  return 0;
}
FFWindow *ff_create_window(const char *title, int width, int height) {
  FFWindow *w = calloc(1, sizeof *w);
  if (!w)
    return NULL;
  if (current) {
    SDL_SetError("Only one software window is supported");
    free(w);
    return NULL;
  }
  SDL_WM_SetCaption(title, title);
  if (video_mode(w, width, height, false) < 0) {
    free(w);
    return NULL;
  }
  current = w;
  SDL_EnableUNICODE(1);
  SDL_EnableKeyRepeat(0, 0);
  return w;
}
void ff_destroy_window(FFWindow *w) {
  if (!w)
    return;
  SDL_FreeSurface(w->scaled);
  if (current == w)
    current = NULL;
  /* SDL owns the display surface; SDL_Quit releases it. */
  free(w);
}
void ff_window_size(FFWindow *w, int *width, int *height) {
  *width = w->width;
  *height = w->height;
}
SDL_Surface *ff_window_surface(FFWindow *w) { return w->screen; }
int ff_fullscreen(FFWindow *w, bool enabled) {
  if(w->fullscreen==enabled)return 0;
  if(ff_desktop_fullscreen(enabled)<0)return -1;
  w->fullscreen=enabled;return 0;
}
void ff_relative_mouse(bool enabled) {
  relative = enabled;
  if (current)
    grab();
}
int ff_update_window(FFWindow *w) {
  return w->screen ? SDL_Flip(w->screen) : -1;
}
int ff_blit_scaled(SDL_Surface *src, SDL_Surface *dst, SDL_Rect *rect) {
  if (src->w == rect->w && src->h == rect->h) {
    SDL_SetAlpha(src, 0, 255);
    return SDL_BlitSurface(src, NULL, dst, rect);
  }
  if (!current)
    return -1;
  SDL_Surface *scaled = current->scaled;
  if (!scaled || scaled->w != rect->w || scaled->h != rect->h) {
    SDL_FreeSurface(scaled);
    current->scaled = scaled = SDL_CreateRGBSurface(
        SDL_SWSURFACE, rect->w, rect->h, 32, src->format->Rmask,
        src->format->Gmask, src->format->Bmask, 0);
    if (!scaled)
      return -1;
  }
  /* SDL 1.2 stretch requires matching formats; blitting converts display depth.
   */
  if (SDL_MUSTLOCK(src) && SDL_LockSurface(src) < 0)
    return -1;
  if (SDL_MUSTLOCK(scaled) && SDL_LockSurface(scaled) < 0) {
    if (SDL_MUSTLOCK(src))
      SDL_UnlockSurface(src);
    return -1;
  }
  for (int y = 0; y < scaled->h; y++) {
    const uint32_t *from =
        (const uint32_t *)((const uint8_t *)src->pixels +
                           (size_t)(y * src->h / scaled->h) * src->pitch);
    uint32_t *to =
        (uint32_t *)((uint8_t *)scaled->pixels + (size_t)y * scaled->pitch);
    for (int x = 0; x < scaled->w; x++)
      to[x] = from[x * src->w / scaled->w];
  }
  if (SDL_MUSTLOCK(scaled))
    SDL_UnlockSurface(scaled);
  if (SDL_MUSTLOCK(src))
    SDL_UnlockSurface(src);
  return SDL_BlitSurface(scaled, NULL, dst, rect);
}
int ff_push_event(const FFEvent *event) {
  if (queue_count == 64)
    return -1;
  queue[(queue_head + queue_count++) % 64] = *event;
  return 1;
}
void ff_flush_event(unsigned type) {
  unsigned count = queue_count;
  for (unsigned i = 0; i < count; i++) {
    FFEvent e = queue[queue_head];
    queue_head = (queue_head + 1) % 64;
    queue_count--;
    if (e.type != type)
      ff_push_event(&e);
  }
  if (type == FF_MOUSEMOTION) {
    SDL_Event e;
    SDL_PumpEvents();
    while (SDL_PeepEvents(&e, 1, SDL_GETEVENT, SDL_EVENTMASK(SDL_MOUSEMOTION)) >
           0) {
    }
  }
}
void ff_start_text(void) { text_enabled = true; }
void ff_stop_text(void) { text_enabled = false; }
int ff_poll_event(FFEvent *out) {
  if (queue_count) {
    *out = queue[queue_head];
    queue_head = (queue_head + 1) % 64;
    queue_count--;
    return 1;
  }
  SDL_Event e;
  while (SDL_PollEvent(&e)) {
    memset(out, 0, sizeof *out);
    switch (e.type) {
    case SDL_QUIT:
      out->type = FF_QUIT;
      return 1;
    case SDL_KEYDOWN:
      out->type = FF_KEYDOWN;
      out->data.key.keysym.sym = e.key.keysym.sym;
      out->data.key.keysym.mod = e.key.keysym.mod;
      if (text_enabled &&
          !(e.key.keysym.mod & (KMOD_CTRL | KMOD_ALT | KMOD_META)) &&
          e.key.keysym.unicode >= 32 && e.key.keysym.unicode < 127) {
        FFEvent text;
        memset(&text, 0, sizeof text);
        text.type = FF_TEXTINPUT;
        text.data.text.text[0] = (char)e.key.keysym.unicode;
        ff_push_event(&text);
      }
      return 1;
    case SDL_MOUSEMOTION:
      out->type = FF_MOUSEMOTION;
      out->data.motion.x = e.motion.x;
      out->data.motion.y = e.motion.y;
      out->data.motion.xrel = e.motion.xrel;
      out->data.motion.yrel = e.motion.yrel;
      return 1;
    case SDL_MOUSEBUTTONDOWN:
      if (e.button.button == 4 || e.button.button == 5) {
        out->type = FF_MOUSEWHEEL;
        out->data.wheel.y = e.button.button == 4 ? 1 : -1;
        return 1;
      }
      out->type = FF_MOUSEBUTTONDOWN;
      out->data.button.button = e.button.button;
      out->data.button.x = e.button.x;
      out->data.button.y = e.button.y;
      return 1;
    case SDL_ACTIVEEVENT:
      /* Grabbing the keyboard can queue FocusOut followed by FocusIn.
       * SDL_PollEvent has already pumped both, so use the current focus state.
       */
      if ((e.active.state & SDL_APPINPUTFOCUS) && !e.active.gain &&
          !(SDL_GetAppState() & SDL_APPINPUTFOCUS)) {
        out->type = FF_WINDOWEVENT;
        out->data.window.event = FF_FOCUS_LOST;
        return 1;
      }
      break;
    case SDL_VIDEORESIZE:
      if (current && (current->width!=e.resize.w || current->height!=e.resize.h))
        video_mode(current, e.resize.w, e.resize.h, current->fullscreen);
      break;
    default:
      break;
    }
  }
  return 0;
}
const uint8_t *ff_keyboard(void) {
  const Uint8 *keys = SDL_GetKeyState(NULL);
  static const int source[] = {SDLK_a,    SDLK_d,     SDLK_w,      SDLK_s,
                               SDLK_e,    SDLK_r,     SDLK_UP,     SDLK_DOWN,
                               SDLK_LEFT, SDLK_RIGHT, SDLK_LSHIFT, SDLK_SPACE, SDLK_c, SDLK_x};
  for (int i = 0; i < FF_KEY_COUNT; i++)
    keyboard[i] = keys[source[i]];
  return keyboard;
}
uint64_t ff_perf_counter(void) {
#if defined(FF_CLASSIC_MAC)
  UnsignedWide us;
  Microseconds(&us);
  return (uint64_t)us.hi << 32 | us.lo;
#elif defined(_WIN32)
  LARGE_INTEGER value;
  QueryPerformanceCounter(&value);
  return (uint64_t)value.QuadPart;
#elif defined(__APPLE__)
  return mach_absolute_time();
#else
  struct timespec value;
  if (clock_gettime(CLOCK_MONOTONIC, &value) != 0)
    return 0;
  return (uint64_t)value.tv_sec * UINT64_C(1000000000) +
         (uint64_t)value.tv_nsec;
#endif
}
uint64_t ff_perf_frequency(void) {
#if defined(FF_CLASSIC_MAC)
  return 1000000;
#elif defined(_WIN32)
  LARGE_INTEGER value;
  QueryPerformanceFrequency(&value);
  return (uint64_t)value.QuadPart;
#elif defined(__APPLE__)
  mach_timebase_info_data_t info;
  mach_timebase_info(&info);
  return UINT64_C(1000000000) * info.denom / info.numer;
#else
  return UINT64_C(1000000000);
#endif
}

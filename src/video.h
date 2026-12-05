#ifndef FRANKENFORCE_VIDEO_H
#define FRANKENFORCE_VIDEO_H
#include "types.h"
#include <SDL.h>
#include <stdbool.h>

typedef struct FFWindow FFWindow;
typedef int32_t FFKeycode;
enum {
  FF_QUIT = 1,
  FF_KEYDOWN,
  FF_MOUSEMOTION,
  FF_MOUSEBUTTONDOWN,
  FF_MOUSEWHEEL,
  FF_TEXTINPUT,
  FF_WINDOWEVENT
};
enum { FF_FOCUS_LOST = 1 };
enum {
  FF_KEY_A,
  FF_KEY_D,
  FF_KEY_W,
  FF_KEY_S,
  FF_KEY_E,
  FF_KEY_R,
  FF_KEY_UP,
  FF_KEY_DOWN,
  FF_KEY_LEFT,
  FF_KEY_RIGHT,
  FF_KEY_LSHIFT,
  FF_KEY_SPACE,
  FF_KEY_C,
  FF_KEY_X,
  FF_KEY_COUNT
};
typedef struct {
  unsigned type;
  /* Named payload union keeps the event interface within C99. */
  union {
    struct {
      int repeat;
      struct {
        FFKeycode sym;
        unsigned mod;
      } keysym;
    } key;
    struct {
      int x, y, xrel, yrel;
    } motion;
    struct {
      int x, y;
      unsigned button;
    } button;
    struct {
      int y;
    } wheel;
    struct {
      char text[32];
    } text;
    struct {
      unsigned event;
    } window;
  } data;
} FFEvent;
FFWindow *ff_create_window(const char *title, int width, int height);
void ff_destroy_window(FFWindow *window);
void ff_window_size(FFWindow *window, int *width, int *height);
SDL_Surface *ff_window_surface(FFWindow *window);
int ff_fullscreen(FFWindow *window, bool enabled);
void ff_relative_mouse(bool enabled);
int ff_update_window(FFWindow *window);
int ff_blit_scaled(SDL_Surface *source, SDL_Surface *destination,
                   SDL_Rect *rect);
int ff_poll_event(FFEvent *event);
int ff_push_event(const FFEvent *event);
void ff_flush_event(unsigned type);
void ff_start_text(void);
void ff_stop_text(void);
const uint8_t *ff_keyboard(void);
uint64_t ff_perf_counter(void);
uint64_t ff_perf_frequency(void);
#endif

#include "platform.h"
#include "video.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x)                                                               \
  do {                                                                         \
    if (!(x)) {                                                                \
      fprintf(stderr, "FAIL %d: %s (%s)\n", __LINE__, #x, SDL_GetError());     \
      return 1;                                                                \
    }                                                                          \
  } while (0)
static int raw(SDL_Event *event, FFEvent *out) {
  if (SDL_PushEvent(event) < 0)
    return 0;
  return ff_poll_event(out);
}
int main(int argc, char **argv) {
  (void)argc;
  (void)argv;
  CHECK(SDL_Init(SDL_INIT_TIMER | SDL_INIT_VIDEO) == 0);
  FFWindow *window = ff_create_window("Frankenforce platform test", 320, 240);
  CHECK(window);
  CHECK(!(ff_window_surface(window)->flags & SDL_FULLSCREEN));
  CHECK(ff_fullscreen(window,true)<0);
  CHECK(!(ff_window_surface(window)->flags & SDL_FULLSCREEN));
  CHECK(ff_fullscreen(window,false)==0);
  FFEvent e;
  while (ff_poll_event(&e)) {
  }
  SDL_Event native;
  memset(&native, 0, sizeof native);
  ff_start_text();
  native.type = SDL_KEYDOWN;
  native.key.keysym.sym = SDLK_PERIOD;
  native.key.keysym.unicode = '.';
  CHECK(raw(&native, &e) && e.type == FF_KEYDOWN &&
        e.data.key.keysym.sym == SDLK_PERIOD);
  CHECK(ff_poll_event(&e) && e.type == FF_TEXTINPUT &&
        !strcmp(e.data.text.text, "."));
  native.key.keysym.sym = SDLK_a;
  native.key.keysym.unicode = 'a';
  native.key.keysym.mod = KMOD_CTRL;
  CHECK(raw(&native, &e) && e.type == FF_KEYDOWN);
  CHECK(!ff_poll_event(&e));
  ff_stop_text();
  memset(&native, 0, sizeof native);
  native.type = SDL_MOUSEBUTTONDOWN;
  native.button.button = 4;
  CHECK(raw(&native, &e) && e.type == FF_MOUSEWHEEL && e.data.wheel.y == 1);
  native.button.button = 5;
  CHECK(raw(&native, &e) && e.data.wheel.y == -1);
  memset(&native, 0, sizeof native);
  native.type = SDL_ACTIVEEVENT;
  native.active.state = SDL_APPINPUTFOCUS;
  native.active.gain = 0;
  /* SDL_PushEvent does not change SDL's native focus state. */
  int focused = (SDL_GetAppState() & SDL_APPINPUTFOCUS) != 0;
  int delivered = raw(&native, &e);
  if (focused)
    CHECK(!delivered);
  else
    CHECK(delivered && e.type == FF_WINDOWEVENT &&
          e.data.window.event == FF_FOCUS_LOST);
  e.type = FF_MOUSEMOTION;
  CHECK(ff_push_event(&e) == 1);
  e.type = FF_QUIT;
  CHECK(ff_push_event(&e) == 1);
  ff_flush_event(FF_MOUSEMOTION);
  CHECK(ff_poll_event(&e) && e.type == FF_QUIT);
  CHECK(!ff_poll_event(&e));
  uint32_t pixels[] = {0xffff0000, 0xff00ff00};
  SDL_Surface *source = SDL_CreateRGBSurfaceFrom(pixels, 2, 1, 32, 8, 0xff0000,
                                                 0xff00, 0xff, 0xff000000);
  SDL_Surface *dest = SDL_CreateRGBSurface(0, 8, 4, 16, 0xf800, 0x7e0, 0x1f, 0);
  CHECK(source && dest);
  SDL_Rect r = {1, 1, 4, 2};
  CHECK(ff_blit_scaled(source, dest, &r) == 0);
  Uint8 red, green, blue;
  Uint16 *row = (Uint16 *)((Uint8 *)dest->pixels + dest->pitch);
  SDL_GetRGB(row[1], dest->format, &red, &green, &blue);
  CHECK(red > 240 && green == 0 && blue == 0);
  SDL_GetRGB(row[4], dest->format, &red, &green, &blue);
  CHECK(green > 240 && red == 0 && blue == 0);
  SDL_FreeSurface(source);
  SDL_FreeSurface(dest);
  memset(&native, 0, sizeof native);
  native.type = SDL_VIDEORESIZE;
  native.resize.w = 640;
  native.resize.h = 480;
  SDL_PushEvent(&native);
  while (ff_poll_event(&e)) {
  }
  int w, h;
  ff_window_size(window, &w, &h);
  CHECK(w == 640 && h == 480);
  uint64_t counter = ff_perf_counter();
  SDL_Delay(3);
  CHECK(ff_perf_frequency() > 0 && ff_perf_counter() > counter);
  char first[128], second[128];
  snprintf(first, sizeof first, "/tmp/frankenforce-%lu-a.cfg", ff_process_id());
  snprintf(second, sizeof second, "/tmp/frankenforce-%lu-b.cfg",
           ff_process_id());
  FILE *f = fopen(first, "w");
  CHECK(f);
  fputs("new", f);
  fclose(f);
  f = fopen(second, "w");
  CHECK(f);
  fputs("old", f);
  fclose(f);
  CHECK(ff_replace_file(first, second));
  CHECK(!ff_replace_file(first, second));
  char text[8];
  f = fopen(second, "r");
  CHECK(f);
  CHECK(fgets(text, sizeof text, f));
  fclose(f);
  CHECK(!strcmp(text, "new"));
  remove(second);
  ff_destroy_window(window);
  SDL_Quit();
  puts("PLATFORM PASS: native SDL 1.2 events, text, wheel, focus, queue, "
       "resize, 16-bit scaled blit, clock and settings replacement");
  return 0;
}

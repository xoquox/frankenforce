#ifndef FRANKENFORCE_MENU_H
#define FRANKENFORCE_MENU_H
#include "game.h"
typedef struct {
  int profile, width, height, fullscreen, invert;
  float sensitivity;
  int sound_volume, music_volume, voice_volume, midi_output, face;
} Settings;
typedef enum {
  UI_CLOSED,
  UI_MAIN,
  UI_MULTI,
  UI_MISSIONS,
  UI_LOADOUT,
  UI_SETTINGS,
  UI_INGAME,
  UI_LEAVE,
  UI_QUIT_CONFIRM,
  UI_CONNECTING,
  UI_AUDIO,
  UI_FACE,
  UI_LICENSE,
  UI_SUCCESS
} UiPage;
typedef enum { MODE_SINGLE, MODE_HOST, MODE_JOIN } SessionMode;
typedef enum {
  UI_NONE,
  UI_START,
  UI_APPLY,
  UI_RESUME,
  UI_END_SESSION,
  UI_EXIT,
  UI_RESTART
} UiAction;
typedef struct {
  UiPage page, parent;
  SessionMode mode;
  int selected, mission, weapon, kit, secondary, utility;
  int license_document, license_line;
  bool editing, active;
  Settings settings;
  char address[128], port[6], message[160];
} Menu;
void settings_defaults(Settings *s);
void settings_profile(Settings *s, int profile);
bool settings_load(Settings *s);
bool settings_save(const Settings *s);
void menu_init(Menu *u, const Settings *settings);
void menu_open(Menu *u, UiPage page);
UiAction menu_event(Menu *u, const FFEvent *event, const View *v, int mouse_x,
                    int mouse_y);
void menu_draw(View *v, const Menu *u, const char *status);
int menu_port(const Menu *u);
int menu_self_test(void);
#endif

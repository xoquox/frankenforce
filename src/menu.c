#include "menu.h"
#include "audio.h"
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int widths[] = {640, 800, 960, 1280, 1920};
static const int heights[] = {480, 600, 540, 720, 1080};
static bool resolution_ok(int w, int h) {
  for (int i = 0; i < 5; i++)
    if (w == widths[i] && h == heights[i])
      return true;
  return false;
}
void settings_profile(Settings *s, int profile) {
  s->profile = profile;
  s->width = profile == 0 ? 640 : profile == 2 ? 1280 : 960;
  s->height = profile == 0 ? 480 : s->width * 9 / 16;
}
void settings_defaults(Settings *s) {
  memset(s, 0, sizeof *s);
  settings_profile(s, 1);
  s->sensitivity = 1;
  s->sound_volume=70;s->music_volume=40;s->voice_volume=45;s->midi_output=1;
}
bool settings_load(Settings *s) {
  settings_defaults(s);
  char path[1024], line[160];
  if (!ff_config_path(path, sizeof path))
    return false;
  FILE *f = fopen(path, "r");
  if (!f)
    return false;
  Settings loaded = *s;
  while (fgets(line, sizeof line, f)) {
    int value;
    float factor;
    if (sscanf(line, "profile=%d", &value) == 1)
      loaded.profile = value;
    else if (sscanf(line, "width=%d", &value) == 1)
      loaded.width = value;
    else if (sscanf(line, "height=%d", &value) == 1)
      loaded.height = value;
    else if (sscanf(line, "fullscreen=%d", &value) == 1)
      loaded.fullscreen = value;
    else if (sscanf(line, "invert=%d", &value) == 1)
      loaded.invert = value;
    else if (sscanf(line,"sound_volume=%d",&value)==1) loaded.sound_volume=value;
    else if (sscanf(line,"music_volume=%d",&value)==1) loaded.music_volume=value;
    else if (sscanf(line,"voice_volume=%d",&value)==1) loaded.voice_volume=value;
    else if (sscanf(line,"midi_output=%d",&value)==1) loaded.midi_output=value;
    else if (sscanf(line, "sensitivity=%f", &factor) == 1)
      loaded.sensitivity = factor;
  }
  fclose(f);
  if (loaded.profile < 0 || loaded.profile > 2 ||
      !resolution_ok(loaded.width, loaded.height) || loaded.fullscreen < 0 ||
      loaded.fullscreen > 1 || loaded.invert < 0 || loaded.invert > 1 ||
      !isfinite(loaded.sensitivity) || loaded.sensitivity < .5f ||
      loaded.sensitivity > 3 || loaded.sound_volume<0 || loaded.sound_volume>100 ||
      loaded.music_volume<0 || loaded.music_volume>100 || loaded.voice_volume<0 || loaded.voice_volume>100 || loaded.midi_output<0 || loaded.midi_output>1)
    return false;
  *s = loaded;
  return true;
}
bool settings_save(const Settings *s) {
  char path[1024], temp[1060];
  if (!ff_config_path(path, sizeof path) || !ff_config_parents(path))
    return false;
  if (snprintf(temp, sizeof temp, "%s.tmp.%ld", path, (long)ff_process_id()) >=
      (int)sizeof temp)
    return false;
  FILE *f = fopen(temp, "w");
  if (!f)
    return false;
  bool ok = fprintf(f,
                    "# Frankenforce "
                    "settings\nprofile=%d\nwidth=%d\nheight=%d\nfullscreen=%"
                    "d\ninvert=%d\nsensitivity=%.2f\nsound_volume=%d\nmusic_volume=%d\nvoice_volume=%d\nmidi_output=%d\n",
                    s->profile, s->width, s->height, s->fullscreen, s->invert,
                    s->sensitivity,s->sound_volume,s->music_volume,s->voice_volume,s->midi_output) > 0;
  if (fclose(f) != 0)
    ok = false;
  if (ok && ff_replace_file(temp, path))
    return true;
  remove(temp);
  return false;
}
void menu_open(Menu *u, UiPage page) {
  u->page = page;
  u->selected = page == UI_MISSIONS ? u->mission : 0;
  u->editing = false;
  u->message[0] = 0;
}
void menu_init(Menu *u, const Settings *settings) {
  memset(u, 0, sizeof *u);
  u->settings = *settings;
  snprintf(u->address, sizeof u->address, "127.0.0.1");
  snprintf(u->port, sizeof u->port, "%d", PORT);
  menu_open(u, UI_MAIN);
}
int menu_port(const Menu *u) {
  char *end;
  long n = strtol(u->port, &end, 10);
  return !*u->port || *end || n < 1 || n > 65535 ? 0 : (int)n;
}
typedef struct {
  int x, y, w, h;
  char label[160];
} Row;
typedef struct {
  int scale, w, h, x, y;
  Row rows[8];
  int count;
} Layout;
static void row(Layout *l, int y, int width, const char *label) {
  Row *r = &l->rows[l->count++];
  *r = (Row){l->x + 20, l->y + y, width, 25, {0}};
  snprintf(r->label, sizeof r->label, "%s", label);
}
static void layout(const Menu *u, const View *v, Layout *l) {
  memset(l, 0, sizeof *l);
  l->scale = v->h / 360;
  if (l->scale < 1)
    l->scale = 1;
  l->w = v->w / l->scale;
  l->h = v->h / l->scale;
  l->x = (l->w - 600) / 2;
  l->y = (l->h - 334) / 2;
  char label[160];
  switch (u->page) {
  case UI_MAIN:
    row(l, 126, 244, "SINGLEPLAYER");
    row(l, 161, 244, "MULTIPLAYER");
    row(l, 196, 244, "EINSTELLUNGEN");
    row(l, 266, 244, "BEENDEN");
    break;
  case UI_INGAME:
    row(l, 126, 244, "ZURUECK ZUM SPIEL");
    row(l, 161, 244, "EINSTELLUNGEN");
    row(l, 196, 244, "EINSATZ VERLASSEN");
    row(l, 266, 244, "SPIEL BEENDEN");
    break;
  case UI_CONNECTING:
    row(l, 275, 265, "ABBRECHEN / HAUPTMENUE");
    break;
  case UI_MULTI:
    snprintf(label, sizeof label, "SERVERADRESSE  %s%s", u->address,
             u->editing && u->selected == 0 ? "_" : "");
    row(l, 91, 556, label);
    snprintf(label, sizeof label, "UDP-PORT       %s%s", u->port,
             u->editing && u->selected == 1 ? "_" : "");
    row(l, 126, 556, label);
    row(l, 183, 265, "LAN-SPIEL HOSTEN");
    row(l, 218, 265, "SPIEL BEITRETEN");
    row(l, 274, 265, "ZURUECK");
    break;
  case UI_MISSIONS:
    for (int i = 0; i < MISSION_COUNT; i++)
      row(l, 94 + i * 33, 265, missions[i].name);
    row(l, 242, 265, "WEITER ZUR AUSRUESTUNG");
    row(l, 275, 265, "ZURUECK");
    break;
  case UI_LOADOUT:
    snprintf(label, sizeof label, "PRIMAERWAFFE   < %s >",
             weapons[u->weapon].name);
    row(l, 91, 556, label);
    snprintf(label, sizeof label, "AUSRUESTUNG    < %s >", kits[u->kit].name);
    row(l, 126, 556, label);
    row(l, 242, 265,
        u->mode == MODE_JOIN   ? "VERBINDEN"
        : u->mode == MODE_HOST ? "EINSATZ HOSTEN"
                               : "EINSATZ STARTEN");
    row(l, 275, 265, "ZURUECK");
    break;
  case UI_SETTINGS:
    snprintf(label, sizeof label, "PROFIL         < %s >",
             u->settings.profile == 0   ? "LOW"
             : u->settings.profile == 1 ? "BALANCED"
                                        : "HIGH");
    row(l, 77, 556, label);
    snprintf(label, sizeof label, "AUFLOESUNG     < %d X %d >",
             u->settings.width, u->settings.height);
    row(l, 106, 556, label);
    snprintf(label, sizeof label, "VOLLBILD       < %s >",
             u->settings.fullscreen ? "AN" : "AUS");
    row(l, 135, 556, label);
    snprintf(label, sizeof label, "MAUS           < %.1f >",
             u->settings.sensitivity);
    row(l, 164, 556, label);
    snprintf(label, sizeof label, "MAUS Y UMKEHREN < %s >",
             u->settings.invert ? "AN" : "AUS");
    row(l, 193, 556, label);
    row(l, 222, 556, "TON UND MIDI-MUSIK");
    row(l, 252, 265, "ANWENDEN UND SPEICHERN");
    row(l, 283, 265, "ZURUECK");
    break;
  case UI_AUDIO:
    snprintf(label,sizeof label,"GERAEUSCHE     < %d %% >",u->settings.sound_volume);
    row(l,110,556,label);
    snprintf(label,sizeof label,"TITELMUSIK     < %d %% >",u->settings.music_volume);
    row(l,145,556,label);
    snprintf(label,sizeof label,"STIMMEN        < %d %% >",u->settings.voice_volume);
    row(l,180,556,label);
    snprintf(label,sizeof label,"MIDI-AUSGABE   < %s >",u->settings.midi_output?"AUTO / HARDWARE":"INTERN");
    row(l,215,556,label);row(l,275,265,"ZURUECK");break;
  case UI_LEAVE:
  case UI_QUIT_CONFIRM:
    row(l, 242, 265,
        u->page == UI_LEAVE ? "EINSATZ VERLASSEN" : "SPIEL BEENDEN");
    row(l, 275, 265, "ABBRECHEN");
    break;
  default:
    break;
  }
}
static void adjust(Menu *u, int delta) {
  if (u->page==UI_AUDIO) {
    int *volume=u->selected==0?&u->settings.sound_volume:u->selected==1?&u->settings.music_volume:&u->settings.voice_volume;
    if (u->selected<3) *volume=(int)clampf(*volume+delta*10,0,100);
    if (u->selected==3) u->settings.midi_output=!u->settings.midi_output;
    return;
  }
  if (u->page == UI_MISSIONS && u->selected < MISSION_COUNT) {
    u->mission = u->selected;
    return;
  }
  if (u->page == UI_LOADOUT) {
    if (u->selected == 0)
      u->weapon = (u->weapon + delta + WEAPON_COUNT) % WEAPON_COUNT;
    if (u->selected == 1)
      u->kit = (u->kit + delta + KIT_COUNT) % KIT_COUNT;
  }
  if (u->page == UI_SETTINGS) {
    Settings *s = &u->settings;
    switch (u->selected) {
    case 0:
      settings_profile(s, (s->profile + delta + 3) % 3);
      break;
    case 1: {
      int i = 0;
      for (int n = 0; n < 5; n++)
        if (s->width == widths[n] && s->height == heights[n])
          i = n;
      i = (i + delta + 5) % 5;
      s->width = widths[i];
      s->height = heights[i];
      break;
    }
    case 2:
      s->fullscreen = !s->fullscreen;
      break;
    case 3:
      s->sensitivity += delta * .1f;
      if (s->sensitivity > 3.01f)
        s->sensitivity = .5f;
      if (s->sensitivity < .49f)
        s->sensitivity = 3;
      s->sensitivity = roundf(s->sensitivity * 10) / 10;
      break;
    case 4:
      s->invert = !s->invert;
      break;
    }
  }
}
static UiAction back(Menu *u) {
  if (u->editing) {
    u->editing = false;
    return UI_NONE;
  }
  switch (u->page) {
  case UI_CLOSED:
    return UI_NONE;
  case UI_CONNECTING:
    return UI_END_SESSION;
  case UI_INGAME:
    menu_open(u, UI_CLOSED);
    return UI_RESUME;
  case UI_AUDIO:
    menu_open(u,UI_SETTINGS);u->selected=5;break;
  case UI_SETTINGS:
    menu_open(u, u->parent);
    break;
  case UI_LEAVE:
  case UI_QUIT_CONFIRM:
    menu_open(u, UI_INGAME);
    break;
  case UI_MISSIONS:
    menu_open(u, u->mode == MODE_SINGLE ? UI_MAIN : UI_MULTI);
    break;
  case UI_LOADOUT:
    menu_open(u, u->mode == MODE_JOIN ? UI_MULTI : UI_MISSIONS);
    break;
  default:
    menu_open(u, UI_MAIN);
    break;
  }
  return UI_NONE;
}
static UiAction activate(Menu *u) {
  int selected = u->selected;
  switch (u->page) {
  case UI_MAIN:
    if (selected == 0) {
      u->mode = MODE_SINGLE;
      menu_open(u, UI_MISSIONS);
    }
    if (selected == 1)
      menu_open(u, UI_MULTI);
    if (selected == 2) {
      u->parent = UI_MAIN;
      menu_open(u, UI_SETTINGS);
    }
    if (selected == 3)
      return UI_EXIT;
    break;
  case UI_INGAME:
    if (selected == 0) {
      menu_open(u, UI_CLOSED);
      return UI_RESUME;
    }
    if (selected == 1) {
      u->parent = UI_INGAME;
      menu_open(u, UI_SETTINGS);
    }
    if (selected == 2)
      menu_open(u, UI_LEAVE);
    if (selected == 3)
      menu_open(u, UI_QUIT_CONFIRM);
    break;
  case UI_CONNECTING:
    return UI_END_SESSION;
  case UI_MULTI:
    if (selected < 2) {
      u->editing = true;
      break;
    }
    if (selected == 4)
      return back(u);
    if (!menu_port(u)) {
      snprintf(u->message, sizeof u->message,
               "Port muss zwischen 1 und 65535 liegen.");
      break;
    }
    if (selected == 2) {
      u->mode = MODE_HOST;
      menu_open(u, UI_MISSIONS);
    }
    if (selected == 3) {
      if (!*u->address) {
        snprintf(u->message, sizeof u->message,
                 "Bitte eine Serveradresse eingeben.");
        break;
      }
      u->mode = MODE_JOIN;
      menu_open(u, UI_LOADOUT);
    }
    break;
  case UI_MISSIONS:
    if (selected < MISSION_COUNT) {
      u->mission = selected;
      break;
    }
    if (selected == 3)
      menu_open(u, UI_LOADOUT);
    else
      return back(u);
    break;
  case UI_LOADOUT:
    if (selected < 2)
      adjust(u, 1);
    else if (selected == 2)
      return UI_START;
    else
      return back(u);
    break;
  case UI_SETTINGS:
    if (selected < 5)
      adjust(u, 1);
    else if (selected == 5) menu_open(u,UI_AUDIO);
    else if (selected == 6)
      return UI_APPLY;
    else
      return back(u);
    break;
  case UI_AUDIO:
    if (selected<4) adjust(u,1);else return back(u);
    break;
  case UI_LEAVE:
    if (selected == 0)
      return UI_END_SESSION;
    return back(u);
  case UI_QUIT_CONFIRM:
    if (selected == 0)
      return UI_EXIT;
    return back(u);
  default:
    break;
  }
  return UI_NONE;
}
UiAction menu_event(Menu *u, const FFEvent *e, const View *v, int mx, int my) {
  if (u->page == UI_CLOSED)
    return UI_NONE;
  Layout l;
  layout(u, v, &l);
  if (e->type == FF_TEXTINPUT && u->editing) {
    char *text = u->selected == 0 ? u->address : u->port;
    size_t capacity = u->selected == 0 ? sizeof u->address : sizeof u->port;
    for (const unsigned char *p = (const unsigned char *)e->data.text.text; *p;
         p++) {
      bool valid = (*p >= '0' && *p <= '9') ||
                   (u->selected == 0 &&
                    ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') ||
                     *p == '.' || *p == '-' || *p == '_'));
      size_t n = strlen(text);
      if (valid && n + 1 < capacity) {
        text[n] = (char)*p;
        text[n + 1] = 0;
      }
    }
    return UI_NONE;
  }
  if (e->type == FF_MOUSEMOTION || e->type == FF_MOUSEBUTTONDOWN) {
    mx /= l.scale;
    my /= l.scale;
    for (int i = 0; i < l.count; i++) {
      Row *r = &l.rows[i];
      if (mx >= r->x && mx < r->x + r->w && my >= r->y && my < r->y + r->h) {
        u->selected = i;
        if (e->type == FF_MOUSEBUTTONDOWN) {
          u->message[0] = 0;
          if (e->data.button.button == SDL_BUTTON_RIGHT) {
            adjust(u, -1);
            return UI_NONE;
          }
          if (e->data.button.button == SDL_BUTTON_LEFT)
            return activate(u);
        }
        break;
      }
    }
    return UI_NONE;
  }
  if (e->type != FF_KEYDOWN)
    return UI_NONE;
  FFKeycode key = e->data.key.keysym.sym;
  if (key == SDLK_ESCAPE)
    return back(u);
  if (u->editing) {
    char *text = u->selected == 0 ? u->address : u->port;
    size_t n = strlen(text);
    if (key == SDLK_BACKSPACE && n)
      text[n - 1] = 0;
    if ((e->data.key.keysym.mod & KMOD_CTRL) && key == SDLK_a)
      text[0] = 0;
    if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {
      u->editing = false;
      return UI_NONE;
    }
    if (key != SDLK_TAB)
      return UI_NONE;
    u->editing = false;
  }
  if (key == SDLK_UP)
    u->selected = (u->selected + l.count - 1) % l.count;
  else if (key == SDLK_DOWN || key == SDLK_TAB)
    u->selected = (u->selected + 1) % l.count;
  else if (key == SDLK_LEFT || key == SDLK_RIGHT) {
    u->message[0] = 0;
    adjust(u, key == SDLK_LEFT ? -1 : 1);
  } else if ((key == SDLK_RETURN || key == SDLK_KP_ENTER ||
              key == SDLK_SPACE) &&
             !e->data.key.repeat) {
    u->message[0] = 0;
    return activate(u);
  }
  if (u->page == UI_MISSIONS && u->selected < MISSION_COUNT)
    u->mission = u->selected;
  return UI_NONE;
}
static void fill(View *v, int x, int y, int w, int h, uint32_t color) {
  int scale = v->ui_scale, stride = v->stride;
  int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y, x1 = x + w > v->w ? v->w : x + w,
      y1 = y + h > v->h ? v->h : y + h;
  for (int yy = y0 * scale; yy < y1 * scale; yy++)
    for (int xx = x0 * scale; xx < x1 * scale; xx++)
      v->pixels[(size_t)yy * stride + xx] = color;
}
static void paragraph(View *v, int x, int y, const char *text, int columns,
                      uint32_t color) {
  char line[100];
  int used = 0;
  const char *p = text;
  while (*p) {
    const char *end = p;
    while (*end && *end != ' ')
      end++;
    int length = (int)(end - p);
    if (used && used + length + 1 > columns) {
      line[used] = 0;
      text_draw(v, x, y, line, color, 1);
      y += 12;
      used = 0;
    }
    if (used)
      line[used++] = ' ';
    while (p < end) {
      if (used < (int)sizeof line - 1)
        line[used++] = *p;
      p++;
    }
    if (*p == ' ')
      p++;
  }
  line[used] = 0;
  if (used)
    text_draw(v, x, y, line, color, 1);
}
void menu_draw(View *view, const Menu *u, const char *status) {
  if (u->page == UI_CLOSED)
    return;
  Layout l;
  layout(u, view, &l);
  View canvas = *view;
  canvas.w = l.w;
  canvas.h = l.h;
  canvas.ui_scale = l.scale;
  canvas.stride = view->w;
  View *v = &canvas;
  uint32_t pale = 0xffd5dbc8, gold = 0xffb6c68f, muted = 0xff91a18b;
  if (!u->active) {
    fill(v, 0, 0, v->w, v->h, 0xff121c18);
    for (int y = 0; y < v->h; y += 24)
      fill(v, 0, y, v->w, 1, 0xff1a2921);
    for (int x = 0; x < v->w; x += 24)
      fill(v, x, 0, 1, v->h, 0xff1a2921);
  }
  fill(v, l.x, l.y, 600, 334, 0xff1b2821);
  fill(v, l.x, l.y, 600, 3, gold);
  text_draw(v, l.x + 20, l.y + 17, "FRANKENFORCE", pale, 4);
  const char *title =
      u->page == UI_MAIN         ? "TAKTISCHER EINSATZ / STETTFELD"
      : u->page == UI_MULTI      ? "MULTIPLAYER / LOKALES NETZ"
      : u->page == UI_MISSIONS   ? "MISSIONSWAHL / STETTFELD"
      : u->page == UI_LOADOUT    ? "EINSATZVORBEREITUNG / AUSRUESTUNG"
      : u->page == UI_AUDIO      ? "TON UND MIDI-MUSIK"
      : u->page == UI_SETTINGS   ? "EINSTELLUNGEN"
      : u->page == UI_CONNECTING ? "VERBINDUNG WIRD AUFGEBAUT"
      : u->page == UI_INGAME     ? "EINSATZMENUE / SIMULATION LAEUFT WEITER"
      : u->page == UI_LEAVE      ? "EINSATZ WIRKLICH VERLASSEN?"
                                 : "FRANKENFORCE WIRKLICH BEENDEN?";
  text_draw(v, l.x + 20, l.y + 57, title, gold, 1);
  if (u->page == UI_MAIN || u->page == UI_INGAME) {
    for (int y = 0; y < 164; y++)
      for (int x = 0; x < 256; x++) {
        uint32_t c = view->minimap[(y * 256 / 164) * 256 + x];
        c = 0xff000000u | ((c & 0xfefefe) >> 1);
        fill(v, l.x + 316 + x, l.y + 91 + y, 1, 1, c);
      }
    text_draw(v, l.x + 324, l.y + 99, "STETTFELD / 96188", pale, 1);
    text_draw(v, l.x + 316, l.y + 263,
              u->active ? missions[game.mission].name
                        : "AUFKLAERUNG / SICHERUNG / KOOP",
              gold, 1);
    if (u->active)
      paragraph(v, l.x + 316, l.y + 280, status, 42, muted);
  }
  if (u->page == UI_MISSIONS) {
    text_draw(v, l.x + 312, l.y + 98, missions[u->mission].route, gold, 1);
    paragraph(v, l.x + 312, l.y + 122, missions[u->mission].description, 42,
              pale);
    paragraph(v, l.x + 312, l.y + 178,
              "Drei Ziele. Neun Gegner. Gleiche echte Gelaendekarte, "
              "unterschiedliche Einsatzorte.",
              42, muted);
  }
  if (u->page == UI_LOADOUT) {
    char stats[160];
    const Weapon *w = &weapons[u->weapon];
    snprintf(stats, sizeof stats,
             "MAGAZIN %d / SCHADEN %.0f / REICHWEITE %.0f M", w->magazine,
             w->damage, w->range);
    text_draw(v, l.x + 20, l.y + 169, stats, gold, 1);
    paragraph(v, l.x + 20, l.y + 186, w->description, 88, pale);
    paragraph(v, l.x + 20, l.y + 205, kits[u->kit].description, 88, muted);
    text_draw(v, l.x + 312, l.y + 250,
              u->mode == MODE_JOIN ? "MISSION BESTIMMT DER HOST"
                                   : missions[u->mission].name,
              gold, 1);
  }
  if (u->page==UI_AUDIO) {
    text_draw(v,l.x+20,l.y+248,audio_backend(),muted,1);

  }
  if (u->page == UI_SETTINGS)
    text_draw(v, l.x + 312, l.y + 250,
              u->active ? "DAS SPIEL LAEUFT WEITER" : "GILT FUER ALLE EINSATZE",
              muted, 1);
  if (u->page == UI_CONNECTING) {
    paragraph(v, l.x + 20, l.y + 110, status, 88, pale);
    paragraph(v, l.x + 20, l.y + 150,
              "Mission und Ausruestung werden mit dem Host abgeglichen. Du "
              "kannst jederzeit abbrechen.",
              88, muted);
  }
  if (u->page == UI_MULTI)
    paragraph(v, l.x + 316, l.y + 185,
              "Host waehlt die Mission. Gaeste waehlen ihre Ausruestung und "
              "verbinden sich per LAN-Adresse.",
              42, pale);
  if (u->page == UI_LEAVE || u->page == UI_QUIT_CONFIRM)
    paragraph(
        v, l.x + 20, l.y + 112,
        "Der laufende Einsatz endet fuer dich. Als Host beendest du auch das "
        "LAN-Spiel. Die Simulation laeuft bis zur Bestaetigung weiter.",
        86, pale);
  for (int i = 0; i < l.count; i++) {
    const Row *r = &l.rows[i];
    bool chosen = i == u->selected;
    fill(v, r->x, r->y, r->w, r->h, chosen ? 0xff3d5137 : 0xff25352b);
    if (chosen)
      fill(v, r->x, r->y, 3, r->h, gold);
    text_draw(v, r->x + 10, r->y + 9, r->label, chosen ? pale : muted, 1);
    if (u->page == UI_MISSIONS && i == u->mission)
      text_draw(v, r->x + r->w - 14, r->y + 9, "+", gold, 1);
  }
  text_draw(v, l.x + 20, v->h - 22, "(C) OPENSTREETMAP CONTRIBUTORS / ODBL 1.0",
            0xff74876b, 1);
  text_draw(v, l.x + 20, v->h - 11,
            "BAYERISCHE VERMESSUNGSVERWALTUNG (DATEN VERAENDERT) / CC BY 4.0",
            0xff74876b, 1);
  if (*u->message)
    paragraph(v, l.x + 20, l.y + 310, u->message, 94, gold);
  else
    text_draw(v, l.x + 20, l.y + 313,
              "MAUS ODER PFEILE / ENTER   LINKS-RECHTS AENDERN   ESC ZURUECK",
              muted, 1);
}
int menu_self_test(void) {
  Settings s;
  settings_defaults(&s);
  Menu u;
  menu_init(&u, &s);
  View v;
  memset(&v, 0, sizeof v);
  v.w = 640;
  v.h = 480;
  FFEvent e;
  memset(&e, 0, sizeof e);
  e.type = FF_KEYDOWN;
  e.data.key.keysym.sym = SDLK_RETURN;
  if (menu_event(&u, &e, &v, 0, 0) != UI_NONE || u.page != UI_MISSIONS)
    return 1;
  u.selected = 2;
  menu_event(&u, &e, &v, 0, 0);
  if (u.mission != 2)
    return 1;
  u.selected = 3;
  menu_event(&u, &e, &v, 0, 0);
  if (u.page != UI_LOADOUT)
    return 1;
  menu_event(&u, &e, &v, 0, 0);
  if (u.weapon != 1)
    return 1;
  u.selected = 1;
  menu_event(&u, &e, &v, 0, 0);
  if (u.kit != 1)
    return 1;
  u.selected = 2;
  if (menu_event(&u, &e, &v, 0, 0) != UI_START)
    return 1;
  menu_open(&u, UI_INGAME);
  u.selected = 1;
  menu_event(&u, &e, &v, 0, 0);
  if (u.page != UI_SETTINGS || u.parent != UI_INGAME)
    return 1;
  u.selected=5;
  menu_event(&u,&e,&v,0,0);
  if (u.page!=UI_AUDIO) return 1;
  u.selected=0;
  e.data.key.keysym.sym=SDLK_LEFT;
  menu_event(&u,&e,&v,0,0);
  if (u.settings.sound_volume!=60) return 1;
  u.selected=2;menu_event(&u,&e,&v,0,0);
  if(u.settings.voice_volume!=35 || u.settings.music_volume!=40) return 1;
  e.data.key.keysym.sym=SDLK_ESCAPE;
  menu_event(&u,&e,&v,0,0);
  if (u.page!=UI_SETTINGS || u.settings.sound_volume!=60) return 1;
  e.data.key.keysym.sym=SDLK_RETURN;
  u.selected = 6;
  if (menu_event(&u, &e, &v, 0, 0) != UI_APPLY)
    return 1;
  e.data.key.keysym.sym = SDLK_ESCAPE;
  menu_event(&u, &e, &v, 0, 0);
  if (u.page != UI_INGAME)
    return 1;
  if (menu_event(&u, &e, &v, 0, 0) != UI_RESUME || u.page != UI_CLOSED)
    return 1;
  menu_init(&u, &s);
  memset(&e, 0, sizeof e);
  e.type = FF_MOUSEBUTTONDOWN;
  e.data.button.button = SDL_BUTTON_LEFT;
  menu_event(&u, &e, &v, 60, 210);
  if (u.page != UI_MISSIONS)
    return 1;
  menu_open(&u, UI_MULTI);
  memset(&e, 0, sizeof e);
  e.type = FF_KEYDOWN;
  e.data.key.keysym.sym = SDLK_RETURN;
  menu_event(&u, &e, &v, 0, 0);
  if (!u.editing)
    return 1;
  e.data.key.keysym.sym = SDLK_a;
  e.data.key.keysym.mod = KMOD_CTRL;
  menu_event(&u, &e, &v, 0, 0);
  memset(&e, 0, sizeof e);
  e.type = FF_TEXTINPUT;
  snprintf(e.data.text.text, sizeof e.data.text.text, "192.168.1.23");
  menu_event(&u, &e, &v, 0, 0);
  if (strcmp(u.address, "192.168.1.23"))
    return 1;
  u.editing = false;
  u.selected = 3;
  snprintf(u.port, sizeof u.port, "70000");
  memset(&e, 0, sizeof e);
  e.type = FF_KEYDOWN;
  e.data.key.keysym.sym = SDLK_RETURN;
  menu_event(&u, &e, &v, 0, 0);
  if (u.page != UI_MULTI || !*u.message)
    return 1;
  snprintf(u.port, sizeof u.port, "26770");
  menu_event(&u, &e, &v, 0, 0);
  if (u.page != UI_LOADOUT || u.mode != MODE_JOIN)
    return 1;
  return 0;
}

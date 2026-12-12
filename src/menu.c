#include "menu.h"
#include "audio.h"
#include "visuals.h"
#include "licenses.h"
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
    else if(sscanf(line,"face=%d",&value)==1) loaded.face=value;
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
      loaded.music_volume<0 || loaded.music_volume>100 || loaded.voice_volume<0 || loaded.voice_volume>100 || loaded.midi_output<0 || loaded.midi_output>1 || loaded.face<0 || loaded.face>=FACE_COUNT)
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
                    "d\ninvert=%d\nsensitivity=%.2f\nsound_volume=%d\nmusic_volume=%d\nvoice_volume=%d\nmidi_output=%d\nface=%d\n",
                    s->profile, s->width, s->height, s->fullscreen, s->invert,
                    s->sensitivity,s->sound_volume,s->music_volume,s->voice_volume,s->midi_output,s->face) > 0;
  if (fclose(f) != 0)
    ok = false;
  if (ok && ff_replace_file(temp, path))
    return true;
  remove(temp);
  return false;
}
void menu_open(Menu *u, UiPage page) {
  u->page = page;
  u->selected = page == UI_MISSIONS ? u->mission : page==UI_FACE?u->settings.face:0;
  if(page==UI_SUCCESS)u->selected=u->mode==MODE_JOIN?0:1;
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
  Row rows[MAX_MISSIONS+20];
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
    row(l, 231, 244, "LIZENZ");
    row(l, 266, 244, "BEENDEN");
    break;
  case UI_INGAME:
    row(l, 126, 244, "ZURUECK ZUM SPIEL");
    row(l, 161, 244, "EINSTELLUNGEN");
    row(l, 196, 244, "EINSATZ VERLASSEN");
    row(l, 231, 244, "LIZENZ");
    row(l, 266, 244, "SPIEL BEENDEN");
    break;
  case UI_SUCCESS:
    if(u->mode!=MODE_JOIN)row(l,164,556,"MISSION NEU STARTEN");
    row(l,203,556,"WEITERSPIELEN");
    row(l,242,556,"ZURUECK ZUM HAUPTMENUE");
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
    for (int i = 0; i < MISSION_COUNT; i++) {
      int first=(u->selected<MISSION_COUNT?u->selected:u->mission)/5*5;
      row(l, i>=first && i<first+5?89+(i-first)*30:-10000, 265, missions[i].name);
      if(i<first || i>=first+5)l->rows[i].h=0;
    }
    row(l, 242, 265, "WEITER ZUR AUSRUESTUNG");
    row(l, 275, 265, "ZURUECK");
    break;
  case UI_LOADOUT:
    snprintf(label, sizeof label, "PRIMAERWAFFE   < %s >",
             weapons[u->weapon].name);
    row(l, 91, 330, label);
    snprintf(label, sizeof label, "AUSRUESTUNG    < %s >", kits[u->kit].name);
    row(l, 126, 330, label);
    snprintf(label,sizeof label,"SEITENWAFFE   < %s >",u->secondary==0?"PISTOLE":u->secondary==1?"KOMPAKT-MP":"KEINE / MEHR MUNITION");row(l,161,330,label);
    snprintf(label,sizeof label,"WURFMITTEL    < %s >",u->utility==0?"SPLITTERGRANATEN":u->utility==1?"RAUCHGRANATEN":"KEINE / MEHR MUNITION");row(l,196,330,label);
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
    row(l,283,244,"GESICHT UND FIGUR");l->rows[8].x=l->x+312;
    break;
  case UI_FACE:
    for(int i=0;i<FACE_COUNT;i++) {
      row(l,80+(i/4)*51,52,"");
      l->rows[i].x=l->x+20+(i%4)*58;l->rows[i].h=46;
    }
    row(l,275,280,"ZURUECK ZU EINSTELLUNGEN");l->rows[16].x=l->x+280;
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
  case UI_LICENSE:
    snprintf(label,sizeof label,"< %s >",license_title(u->license_document));
    row(l,80,556,label);
    row(l,275,170,"VORHERIGE SEITE");
    row(l,275,170,"NAECHSTE SEITE");l->rows[2].x=l->x+211;
    row(l,275,170,"ZURUECK");l->rows[3].x=l->x+406;
    break;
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
  if(u->page==UI_LICENSE) {
    u->license_document=(u->license_document+license_count()+delta)%license_count();
    u->license_line=0;return;
  }
  if(u->page==UI_FACE){u->settings.face=(u->settings.face+delta+FACE_COUNT)%FACE_COUNT;u->selected=u->settings.face;return;}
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
      u->weapon = (u->weapon + delta + PRIMARY_COUNT) % PRIMARY_COUNT;
    if (u->selected == 1)
      u->kit = (u->kit + delta + KIT_COUNT) % KIT_COUNT;
    if(u->selected==2)u->secondary=(u->secondary+delta+3)%3;
    if(u->selected==3)u->utility=(u->utility+delta+3)%3;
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
  case UI_SUCCESS:
  case UI_INGAME:
    menu_open(u, UI_CLOSED);
    return UI_RESUME;
  case UI_FACE:
    menu_open(u,UI_SETTINGS);u->selected=8;break;
  case UI_AUDIO:
    menu_open(u,UI_SETTINGS);u->selected=5;break;
  case UI_SETTINGS:
  case UI_LICENSE:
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
    if(selected==3) {u->parent=UI_MAIN;menu_open(u,UI_LICENSE);}
    if (selected == 4)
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
    if(selected==3) {u->parent=UI_INGAME;menu_open(u,UI_LICENSE);}
    if (selected == 4)
      menu_open(u, UI_QUIT_CONFIRM);
    break;
  case UI_SUCCESS:
    if(u->mode!=MODE_JOIN && selected==0)return UI_RESTART;
    if(selected==(u->mode==MODE_JOIN?0:1)){
      menu_open(u,UI_CLOSED);return UI_RESUME;
    }
    return UI_END_SESSION;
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
    if (selected == MISSION_COUNT)
      menu_open(u, UI_LOADOUT);
    else
      return back(u);
    break;
  case UI_LOADOUT:
    if (selected < 4)
      adjust(u, 1);
    else if (selected == 4)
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
    else if(selected==8)menu_open(u,UI_FACE);
    else
      return back(u);
    break;
  case UI_LICENSE:
    if(selected==0)adjust(u,1);
    else if(selected==3)return back(u);
    else {
      int last=(license_lines(u->license_document)-1)/15*15;
      u->license_line=(int)clampf(u->license_line+(selected==1?-15:15),0,last);
    }
    break;
  case UI_FACE:
    if(selected<FACE_COUNT)u->settings.face=selected;else return back(u);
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
  if(e->type==FF_MOUSEWHEEL && u->page==UI_MISSIONS && MISSION_COUNT){
    int delta=e->data.wheel.y>0?-1:1;u->mission=(u->mission+delta+MISSION_COUNT)%MISSION_COUNT;u->selected=u->mission;return UI_NONE;
  }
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
  if(u->page==UI_LICENSE) {
    int last=(license_lines(u->license_document)-1)/15*15;
    if(key==SDLK_PAGEUP || key==SDLK_PAGEDOWN) {
      u->license_line=(int)clampf(u->license_line+(key==SDLK_PAGEUP?-15:15),0,last);return UI_NONE;
    }
    if(key==SDLK_HOME || key==SDLK_END) {
      u->license_line=key==SDLK_HOME?0:last;return UI_NONE;
    }
  }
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
static void picture(View *v,const Visual *image,int x0,int y0,int width,int height,int face) {
  const uint32_t *colors=visual_colors(face);
  for(int y=0;y<height;y++)for(int x=0;x<width;x++) {
    uint32_t c=visual_texel(image,(unsigned)(y*image->h/height*image->w+x*image->w/width),colors);
    if(c>>24)fill(v,x0+x,y0+y,1,1,c);
  }
}
static void figure_preview(View *v,const Menu *u,int x0,int y0,int width,int height) {
  float phase=(game_ticks()%1000)/1000.f;
  const Visual *body=visual_preview((unsigned)u->weapon,(unsigned)u->kit,(unsigned)(phase*8));
  const Visual *head=visual_head((unsigned)u->settings.face,1);
  const uint32_t *colors=visual_colors(u->settings.face),*head_colors=visual_colors(-1);
  int shift=(int)roundf(-.014f*cosf(floorf(phase*8)/8*4*PI)*160/2.08f);
  for(int y=0;y<height;y++)for(int x=0;x<width;x++) {
    int tx=x*128/width,ty=y*160/height;
    uint32_t c=visual_texel(body,(unsigned)(ty*128+tx),colors);
    int hx=(int)floorf((tx-64)*112.f/160+16),hy=(int)floorf((ty-shift)*112.f/160);
    if(hx>=0 && hx<32 && hy>=0 && hy<40) {
      uint32_t h=visual_texel(head,(unsigned)(hy*32+hx),head_colors);if(h)c=h;
    }
    if(c>>24)fill(v,x0+x,y0+y,1,1,c);
  }
}
static void briefing_map(View *v,const View *source,int mission,int x0,int y0) {
  float x,z;Point goals[MAX_OBJECTIVES];mission_points(mission,&x,&z,goals);
  Point path[1+32+MAX_OBJECTIVES]={{x,z}};int count=1;
  for(int i=0;i<missions[mission].waypoint_count;i++)path[count++]=missions[mission].waypoints[i];
  for(int k=0;k<missions[mission].goal_count;k++)path[count++]=goals[k];
  float xmin=x,xmax=x,zmin=z,zmax=z;
  for(int i=1;i<count;i++){xmin=fminf(xmin,path[i].x);xmax=fmaxf(xmax,path[i].x);zmin=fminf(zmin,path[i].z);zmax=fmaxf(zmax,path[i].z);}
  float scale=fmaxf((xmax-xmin+240)/256,(zmax-zmin+240)/104),cx=(xmin+xmax)*.5f,cz=(zmin+zmax)*.5f;
  for(int yy=0;yy<104;yy++)for(int xx=0;xx<256;xx++) {
    int mx=(int)((cx+(xx-128)*scale)/map.extent*256),mz=(int)((cz+(yy-52)*scale)/map.extent*256);
    uint32_t color=mx>=0&&mx<256&&mz>=0&&mz<256?source->minimap[mz*256+mx]:0xff162019;
    fill(v,x0+xx,y0+yy,1,1,color);
  }
  int previous_x=0,previous_y=0;
  for(int i=0;i<count;i++) {
    int px=x0+128+(int)((path[i].x-cx)/scale),py=y0+52+(int)((path[i].z-cz)/scale);
    if(i){int dx=px-previous_x,dy=py-previous_y,steps=abs(dx)>abs(dy)?abs(dx):abs(dy);for(int k=0;k<=steps;k++)fill(v,previous_x+(steps?dx*k/steps:0),previous_y+(steps?dy*k/steps:0),1,1,0xffe6ce8c);}
    fill(v,px-2,py-2,5,5,i?0xffe6ce8c:0xffd5ecce);
    if(i==0)text_draw(v,px+5,py-4,"START",0xffe0e9ce,1);
    else if(i>=count-missions[mission].goal_count){char label[2]={(char)('A'+i-(count-missions[mission].goal_count)),0};text_draw(v,px+5,(int)clampf(py+(i==count-1?-12:i==count-2?5:-4),y0,y0+95),label,0xffefe3b5,1);}
    previous_x=px;previous_y=py;
  }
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
  const Visual *logo=visual_logo();
  if(u->page==UI_MAIN && logo->pixels)
    picture(v,logo,l.x+20,l.y+6,370,65,-1);
  else text_draw(v, l.x + 20, l.y + 17, "FRANKENFORCE", pale, 4);
  const char *title =
      u->page == UI_MAIN         ? "TAKTISCHER EINSATZ / SEKTOR 01"
      : u->page == UI_MULTI      ? "MULTIPLAYER / LOKALES NETZ"
      : u->page == UI_MISSIONS   ? "MISSIONSWAHL / SEKTOR 01"
      : u->page == UI_LOADOUT    ? "EINSATZVORBEREITUNG / AUSRUESTUNG"
      : u->page == UI_FACE       ? "GESICHT UND FIGUR"
      : u->page == UI_AUDIO      ? "TON UND MIDI-MUSIK"
      : u->page == UI_SETTINGS   ? "EINSTELLUNGEN"
      : u->page == UI_LICENSE    ? "LIZENZ / QUELLEN UND VOLLSTAENDIGE TEXTE"
      : u->page == UI_SUCCESS    ? (game.failed?"MISSION GESCHEITERT":"MISSION ERFUELLT")
      : u->page == UI_CONNECTING ? "VERBINDUNG WIRD AUFGEBAUT"
      : u->page == UI_INGAME     ? "EINSATZMENUE / SIMULATION LAEUFT WEITER"
      : u->page == UI_LEAVE      ? "EINSATZ WIRKLICH VERLASSEN?"
                                 : "FRANKENFORCE WIRKLICH BEENDEN?";
  text_draw(v, l.x + 20, l.y + (u->page==UI_MAIN?77:57), title, gold, 1);
  if(u->page==UI_LICENSE) {
    for(int i=0;i<15;i++)
      text_draw(v,l.x+20,l.y+112+i*10,license_line(u->license_document,u->license_line+i),pale,1);
    char page[96];
    snprintf(page,sizeof page,"DOKUMENT %d/%d  SEITE %d/%d / BILD AUF-AB / LINKS-RECHTS",u->license_document+1,license_count(),u->license_line/15+1,(license_lines(u->license_document)+14)/15);
    text_draw(v,l.x+20,l.y+265,page,muted,1);
  }
  if (u->page == UI_MAIN || u->page == UI_INGAME) {
    for (int y = 0; y < 164; y++)
      for (int x = 0; x < 256; x++) {
        uint32_t c = view->minimap[(y * 256 / 164) * 256 + x];
        c = 0xff000000u | ((c & 0xfefefe) >> 1);
        fill(v, l.x + 316 + x, l.y + 91 + y, 1, 1, c);
      }
    text_draw(v, l.x + 324, l.y + 99, "SEKTOR 01", pale, 1);
    text_draw(v, l.x + 316, l.y + 263,
              u->active ? missions[game.mission].name
                        : "AUFKLAERUNG / SICHERUNG / KOOP",
              gold, 1);
    if (u->active)
      paragraph(v, l.x + 316, l.y + 280, status, 42, muted);
  }
  if (u->page == UI_MISSIONS) {
    text_draw(v,l.x+20,l.y+77,"MAUSRAD / PFEILE: MISSION WAEHLEN",muted,1);
    text_draw(v, l.x + 312, l.y + 98, missions[u->mission].route, gold, 1);
    paragraph(v, l.x + 312, l.y + 122, missions[u->mission].description, 42,
              pale);
    briefing_map(v,view,u->mission,l.x+312,l.y+168);
    for(int k=0;k<missions[u->mission].goal_count && k<3;k++)text_draw(v,l.x+312,l.y+280+k*10,mission_action(u->mission,k),muted,1);
  }
  if (u->page == UI_LOADOUT) {
    char stats[100];Actor equipment={.weapon=u->weapon,.kit=u->kit,.secondary=u->secondary,.utility=u->utility};inventory_init(&equipment);
    snprintf(stats,sizeof stats,"RESERVE %d SCHUSS / %d MAGAZINE",equipment.reserve[0],equipment.reserve[0]/weapons[u->weapon].magazine);
    text_draw(v,l.x+20,l.y+219,stats,gold,1);
    text_draw(v,l.x+20,l.y+230,kits[u->kit].description,muted,1);
    fill(v,l.x+369,l.y+77,210,226,0xff121c17);
    figure_preview(v,u,l.x+385,l.y+78,176,154);
    for(int slot=0;slot<3;slot++){int weapon=inventory_weapon(&equipment,slot);if(weapon>=0)picture(v,visual_weapon((unsigned)weapon),l.x+375+slot*66,l.y+238,62,48,-1);}
    text_draw(v,l.x+378,l.y+295,"WAFFE / AUSRUESTUNG",muted,1);
  }
  if(u->page==UI_FACE) {
    picture(v,visual_portrait((unsigned)u->settings.face),l.x+282,l.y+83,108,126,-1);
    figure_preview(v,u,l.x+422,l.y+80,130,182);
    char label[80];snprintf(label,sizeof label,"GESICHT %02d / %02d",u->settings.face+1,FACE_COUNT);
    text_draw(v,l.x+282,l.y+220,label,gold,1);
    text_draw(v,l.x+282,l.y+234,u->settings.face<8?"MAENNLICH":"WEIBLICH",muted,1);
    text_draw(v,l.x+282,l.y+250,"LINKS / RECHTS: AUSWAHL",muted,1);
  }
  if (u->page==UI_AUDIO) {
    text_draw(v,l.x+20,l.y+248,audio_backend(),muted,1);

  }
  if (u->page == UI_SETTINGS)
    text_draw(v, l.x + 312, l.y + 250,
              u->active ? "DAS SPIEL LAEUFT WEITER" : "GILT FUER ALLE EINSATZE",
              muted, 1);
  if(u->page==UI_SUCCESS){
    text_draw(v,l.x+20,l.y+100,missions[game.mission].name,pale,2);
    paragraph(v,l.x+20,l.y+130,game.failed==1?"Eine Geisel wurde getoetet.":game.failed==2?"Der Konvoi hat das Einsatzgebiet verlassen.":"Wie soll es weitergehen?",86,muted);
  }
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
    if(!r->h)continue;
    bool chosen = i == u->selected;
    fill(v, r->x, r->y, r->w, r->h, chosen ? 0xff3d5137 : 0xff25352b);
    if (chosen)
      fill(v, r->x, r->y, 3, r->h, gold);
    text_draw(v, r->x + 10, r->y + 9, r->label, chosen ? pale : muted, 1);
    if(u->page==UI_FACE && i<FACE_COUNT) {
      picture(v,visual_portrait((unsigned)i),r->x+8,r->y+2,36,42,-1);
      if(i==u->settings.face)fill(v,r->x+r->w-3,r->y,3,r->h,gold);
    }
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
  u.selected = MISSION_COUNT;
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
  u.selected = 4;
  if (menu_event(&u, &e, &v, 0, 0) != UI_START)
    return 1;
  menu_open(&u, UI_INGAME);
  u.selected = 1;
  menu_event(&u, &e, &v, 0, 0);
  if (u.page != UI_SETTINGS || u.parent != UI_INGAME)
    return 1;
  u.selected=8;menu_event(&u,&e,&v,0,0);
  if(u.page!=UI_FACE)return 1;
  u.selected=15;menu_event(&u,&e,&v,0,0);
  if(u.settings.face!=15)return 1;
  e.data.key.keysym.sym=SDLK_ESCAPE;menu_event(&u,&e,&v,0,0);
  if(u.page!=UI_SETTINGS)return 1;
  e.data.key.keysym.sym=SDLK_RETURN;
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

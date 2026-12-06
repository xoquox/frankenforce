#include "audio.h"
#include <stdio.h>
#include <string.h>
Game game;
const Weapon weapons[WEAPON_COUNT]={{.hearing=140},{.hearing=190},{.hearing=95},{.hearing=500},{.hearing=65},{.hearing=160},{.hearing=30},{.hearing=4}};
int footstep_surface(float x,float z){(void)x;(void)z;return FOOT_GRASS;}
bool visible(float x,float y,float z,float tx,float ty,float tz) { (void)x;(void)y;(void)z;(void)tx;(void)ty;(void)tz;return true; }
static bool available=true,failed;
static unsigned notes,programs,stops,controls;
bool ff_midi_open(void) { return available; }
bool ff_midi_send(unsigned status,unsigned a,unsigned b) {
  (void)a;
  if ((status&0xf0)==0x90 && b) notes++;
  if ((status&0xf0)==0xc0) programs++;
  if ((status&0xf0)==0xb0) controls++;
  return !failed;
}
void ff_midi_silence(void) { stops++; }
void ff_midi_close(void) { stops++; }
const char *ff_midi_name(void) { return "test MIDI output"; }
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"AUDIO FAIL line %d: %s\n",__LINE__,#x);return 1; } } while (0)
int main(void) {
  CHECK(SDL_Init(SDL_INIT_TIMER)==0);
  CHECK(audio_self_test()==0);
  CHECK(audio_init());
  CHECK(audio_bytes()>1000000 && audio_bytes()<5000000);
  audio_configure(70,40,45,1);
  CHECK(!strcmp(audio_backend(),"hardware MIDI"));
  audio_tick(0,false,1,0,.016f);
  CHECK(notes>0 && programs==3 && controls>=3);
  unsigned title_programs=programs;
  audio_tick(0,true,6,0,.016f);CHECK(programs==title_programs+3);
  unsigned stopped=stops;audio_tick(0,true,0,0,.016f);CHECK(stops>stopped);
  unsigned played=notes;audio_tick(0,false,1,0,.016f);CHECK(notes>played);
  failed=true;audio_configure(70,50,45,1);audio_tick(0,false,1,0,.016f);
  CHECK(!strcmp(audio_backend(),"SDL / internal MIDI"));
  audio_configure(70,0,45,0);audio_configure(70,40,45,1);
  CHECK(!strcmp(audio_backend(),"hardware MIDI"));
  audio_close();CHECK(audio_bytes()==0);
  available=false;failed=false;CHECK(audio_init());audio_configure(70,40,45,1);
  CHECK(!strcmp(audio_backend(),"SDL / internal MIDI"));
  audio_close();SDL_Quit();
  puts("AUDIO PASS: MIDI synthesis, stereo effects, mute, title/game transitions, output messages, device failure and internal fallback");return 0;
}

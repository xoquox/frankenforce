#ifndef FF_AUDIO_H
#define FF_AUDIO_H
#include "game.h"
bool audio_init(void);
void audio_close(void);
void audio_configure(int sound,int music,int voice,int midi);
void audio_tick(int listener,bool active,int page,int selection,float dt);
size_t audio_bytes(void);
const char *audio_backend(void);
int audio_self_test(void);
#endif

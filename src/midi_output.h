#ifndef FF_MIDI_OUTPUT_H
#define FF_MIDI_OUTPUT_H
#include "types.h"
#include <stdbool.h>
bool ff_midi_open(void);
bool ff_midi_send(unsigned status, unsigned a, unsigned b);
void ff_midi_silence(void);
void ff_midi_close(void);
const char *ff_midi_name(void);
#endif

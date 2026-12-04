#include "midi_output.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
static char name[128];
#if defined(_WIN32)
#include <windows.h>
#include <mmsystem.h>
static HMIDIOUT port;
bool ff_midi_open(void) {
  const char *selected=getenv("FRANKENFORCE_MIDI_DEVICE");
  for (UINT i=0;i<midiOutGetNumDevs();i++) {
    MIDIOUTCAPSA caps;
    if (midiOutGetDevCapsA(i,&caps,sizeof caps)!=MMSYSERR_NOERROR) continue;
    if (selected) {
      char *end;long id=strtol(selected,&end,10);
      if (*end || id!=(long)i) continue;
    } else if (caps.wTechnology!=MOD_MIDIPORT && caps.wTechnology!=MOD_SYNTH &&
               caps.wTechnology!=MOD_FMSYNTH && caps.wTechnology!=MOD_WAVETABLE) continue;
    if (midiOutOpen(&port,i,0,0,CALLBACK_NULL)==MMSYSERR_NOERROR) {
      snprintf(name,sizeof name,"%s",caps.szPname);return true;
    }
  }
  return false;
}
bool ff_midi_send(unsigned status,unsigned a,unsigned b) {
  return port && midiOutShortMsg(port,(DWORD)(status|(a<<8)|(b<<16)))==MMSYSERR_NOERROR;
}
void ff_midi_silence(void) { if (port) midiOutReset(port); }
void ff_midi_close(void) { if (port) { midiOutReset(port);midiOutClose(port);port=NULL; } }
#elif defined(__linux__)
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>
#ifdef FF_ALSA_MIDI
#include <alsa/asoundlib.h>
static snd_seq_t *sequencer;
static snd_midi_event_t *encoder;
static int source_port,dest_client,dest_port;
static bool open_sequencer(const char *selected) {
  if (access("/dev/snd/seq",W_OK)<0) return false;
  if (snd_seq_open(&sequencer,"default",SND_SEQ_OPEN_OUTPUT,SND_SEQ_NONBLOCK)<0) return false;
  snd_seq_client_info_t *client;
  snd_seq_port_info_t *info;
  snd_seq_client_info_alloca(&client);snd_seq_port_info_alloca(&info);
  snd_seq_client_info_set_client(client,-1);
  bool found=false;
  while (!found && snd_seq_query_next_client(sequencer,client)>=0) {
    int id=snd_seq_client_info_get_client(client);
    if (id==snd_seq_client_id(sequencer) || id==0) continue;
    snd_seq_port_info_set_client(info,id);snd_seq_port_info_set_port(info,-1);
    while (snd_seq_query_next_port(sequencer,info)>=0) {
      unsigned caps=snd_seq_port_info_get_capability(info),type=snd_seq_port_info_get_type(info);
      if (!(caps&SND_SEQ_PORT_CAP_WRITE) || !(caps&SND_SEQ_PORT_CAP_SUBS_WRITE)) continue;
      if (selected) {
        char extra;int c,p;
        if (sscanf(selected,"%d:%d%c",&c,&p,&extra)!=2 || c!=id || p!=snd_seq_port_info_get_port(info)) continue;
      } else if (!(type&SND_SEQ_PORT_TYPE_HARDWARE) &&
                 !((type&SND_SEQ_PORT_TYPE_SYNTHESIZER) && !(type&SND_SEQ_PORT_TYPE_SOFTWARE))) continue;
      dest_client=id;dest_port=snd_seq_port_info_get_port(info);
      snprintf(name,sizeof name,"ALSA %d:%d %.80s",id,dest_port,snd_seq_port_info_get_name(info));found=true;break;
    }
  }
  if (found) {
    snd_seq_set_client_name(sequencer,"Frankenforce");
    source_port=snd_seq_create_simple_port(sequencer,"Title music",SND_SEQ_PORT_CAP_READ|SND_SEQ_PORT_CAP_SUBS_READ,SND_SEQ_PORT_TYPE_MIDI_GENERIC|SND_SEQ_PORT_TYPE_APPLICATION);
    if (source_port>=0 && snd_seq_connect_to(sequencer,source_port,dest_client,dest_port)>=0 &&
        snd_midi_event_new(16,&encoder)>=0) return true;
  }
  snd_seq_close(sequencer);sequencer=NULL;return false;
}
#endif
static int port=-1;
static unsigned char queue[512];
static size_t pending;
static bool flush(void) {
  while (pending) {
    ssize_t n=write(port,queue,pending);
    if (n>0) { pending-=(size_t)n;memmove(queue,queue+n,pending); }
    else if (n<0 && errno==EINTR) continue;
    else return n<0 && (errno==EAGAIN || errno==EWOULDBLOCK);
  }
  return true;
}
static bool open_port(const char *path) {
  struct stat info;
  if (stat(path,&info)<0 || !S_ISCHR(info.st_mode)) return false;
  port=open(path,O_WRONLY|O_NONBLOCK);
  if (port<0) return false;
  pending=0;snprintf(name,sizeof name,"%s",path);return true;
}
bool ff_midi_open(void) {
  const char *path=getenv("FRANKENFORCE_MIDI_DEVICE");
#ifdef FF_ALSA_MIDI
  if ((!path || strchr(path,':')) && open_sequencer(path)) return true;
#endif
  if (path) return open_port(path);
  for (int card=0;card<8;card++) for (int device=0;device<4;device++) {
    char path[80];snprintf(path,sizeof path,"/dev/snd/midiC%dD%d",card,device);
    if (open_port(path)) return true;
  }
  return false;
}
bool ff_midi_send(unsigned status,unsigned a,unsigned b) {
#ifdef FF_ALSA_MIDI
  if (sequencer) {
    unsigned char bytes[3]={(unsigned char)status,(unsigned char)a,(unsigned char)b};
    unsigned length=(status&0xe0)==0xc0 ? 2 : 3;
    snd_seq_event_t event;snd_seq_ev_clear(&event);
    if (snd_midi_event_encode(encoder,bytes,length,&event)!=(long)length) return false;
    snd_seq_ev_set_source(&event,source_port);snd_seq_ev_set_dest(&event,dest_client,dest_port);snd_seq_ev_set_direct(&event);
    return snd_seq_event_output_direct(sequencer,&event)>=0;
  }
#endif
  if (port<0 || !flush()) return false;
  unsigned n=(status&0xe0)==0xc0 ? 2 : 3;
  if (pending+n>sizeof queue) return false;
  queue[pending++]=(unsigned char)status;queue[pending++]=(unsigned char)a;
  if (n==3) queue[pending++]=(unsigned char)b;
  return flush();
}
void ff_midi_silence(void) {
#ifdef FF_ALSA_MIDI
  if (port<0 && !sequencer) return;
#else
  if (port<0) return;
#endif
  for (unsigned ch=0;ch<16;ch++) {
    ff_midi_send(0xb0|ch,64,0);ff_midi_send(0xb0|ch,123,0);ff_midi_send(0xb0|ch,120,0);
  }
}
void ff_midi_close(void) {
  ff_midi_silence();
#ifdef FF_ALSA_MIDI
  if (sequencer) { snd_midi_event_free(encoder);encoder=NULL;snd_seq_close(sequencer);sequencer=NULL; }
#endif
  if (port>=0) { close(port);port=-1;pending=0; }
}
#else
bool ff_midi_open(void) { return false; }
bool ff_midi_send(unsigned status,unsigned a,unsigned b) { (void)status;(void)a;(void)b;return false; }
void ff_midi_silence(void) { }
void ff_midi_close(void) { }
#endif
const char *ff_midi_name(void) { return name; }

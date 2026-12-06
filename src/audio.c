#include "audio.h"
#include "midi_output.h"
#include "menu.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define RATE 22050
#define STEP_VARIANTS 3
#define FOOTSTEP_FIRST 12
#define EFFECTS (FOOTSTEP_FIRST+FOOT_SURFACES*STEP_VARIANTS)
#define VOICES 12
#define SPEECH 8
#define SAMPLES (EFFECTS+SPEECH)
#define EVENTS 4096
#define MAX_FRAMES (RATE*90u)
enum { RIFLE, SNIPER, SMG, HIT_SOUND, RELOAD_SOUND, OBJECTIVE_SOUND, CLICK_SOUND, HEAVY_SOUND, PISTOL_SOUND, THROW_SOUND, KNIFE_SOUND, EXPLOSION_SOUND };
typedef struct { int16_t *pcm; unsigned count; } Sample;
typedef struct { Sample *sample; unsigned pos; int left,right,priority; } Voice;
typedef struct { uint32_t frame; unsigned char status,a,b; } Event;
static Sample samples[SAMPLES],theme,songs[2];
static Voice voices[VOICES];
static Event scores[2][EVENTS],*events=scores[0];
static unsigned score_counts[2];
static int song_index;
static unsigned event_count,theme_pos,event_pos;
static int16_t sine[1024];
static bool opened,hardware,ready,title=true,hw_running,started;
static int sound_volume=70,music_volume=40,voice_volume=45,midi_mode=-1,music_gain,hw_volume=-1;
static uint64_t hw_start;
static unsigned channel_volume[16];
static size_t memory;
static Actor previous[ACTORS];
static float steps[ACTORS],speech_gap;
static unsigned step_number[ACTORS];
static bool was_active,tracked;
static uint32_t last_impact,last_blast;
static int last_page=-1,last_selection=-1,last_objectives;
static unsigned be32(const unsigned char *p) { return ((unsigned)p[0]<<24)|((unsigned)p[1]<<16)|((unsigned)p[2]<<8)|p[3]; }
static bool variable(const unsigned char **p,const unsigned char *end,unsigned *n) {
  *n=0;
  for (int i=0;i<4;i++) {
    if (*p>=end) return false;
    unsigned c=*(*p)++;*n=(*n<<7)|(c&127);
    if (!(c&128)) return true;
  }
  return false;
}
static bool load_midi(const char *name) {
  char path[128];char portable[100];snprintf(portable,sizeof portable,"assets/audio/%s.mid",name);ff_native_path(path,sizeof path,portable);
  FILE *f=fopen(path,"rb");if (!f) return false;
  unsigned char data[65536];size_t size=fread(data,1,sizeof data,f);bool excess=fgetc(f)!=EOF;
  fclose(f);
  if (excess || size<22 || memcmp(data,"MThd",4) || be32(data+4)!=6 ||
      data[8] || data[9] || data[10] || data[11]!=1 || memcmp(data+14,"MTrk",4) ||
      be32(data+18)!=size-22) return false;
  unsigned ppqn=((unsigned)data[12]<<8)|data[13],tempo=500000,running=0;
  if (!ppqn || ppqn&0x8000) return false;
  const unsigned char *p=data+22,*end=data+size;
  uint64_t time=0;event_count=0;bool finished=false;
  while (p<end) {
    unsigned delta;if (!variable(&p,end,&delta) || delta>ppqn*360u) return false;
    time+=(uint64_t)delta*tempo*RATE/ppqn;
    unsigned frame=(unsigned)(time/1000000);
    if (time/1000000>MAX_FRAMES || p>=end) return false;
    unsigned status=*p;
    if (status&128) { p++;if (status<0xf0) running=status; }
    else { if (!running) return false;status=running; }
    if (status==0xff || status==0xf0 || status==0xf7) {
      unsigned type=0,length;
      if (status==0xff) { if (p>=end) return false;type=*p++; }
      if (!variable(&p,end,&length) || length>(unsigned)(end-p)) return false;
      if (status==0xff && type==0x51) {
        if (length!=3) return false;
        tempo=((unsigned)p[0]<<16)|((unsigned)p[1]<<8)|p[2];if (!tempo) return false;
      }
      p+=length;
      if (status==0xff && type==0x2f) { finished=length==0 && p==end;break; }
      continue;
    }
    if (status>=0xf0) return false;
    unsigned n=(status&0xe0)==0xc0 ? 1 : 2;
    if ((unsigned)(end-p)<n || p[0]>127 || (n==2 && p[1]>127) || event_count>=EVENTS) return false;
    events[event_count++]=(Event){frame,(unsigned char)status,p[0],n==2?p[1]:0};p+=n;
  }
  unsigned frames=(unsigned)(time/1000000)+RATE/5;
  if (!finished || !event_count || frames>MAX_FRAMES || frames<RATE) return false;
  theme.count=frames;return true;
}
static void synth_note(unsigned note,unsigned velocity,unsigned program,unsigned channel,unsigned start,unsigned end) {
  if (end<=start || start>=theme.count) return;
  unsigned tail=channel==9 ? RATE/10 : RATE/5;
  if (end+tail>theme.count) tail=theme.count-end;
  uint32_t increment=(uint32_t)(440.0*pow(2.0,((int)note-69)/12.0)*4294967296.0/RATE),phase=0;
  uint32_t noise=note*1337u+start+1;
  unsigned length=end-start;
  for (unsigned i=0;i<length+tail && start+i<theme.count;i++) {
    phase+=increment;
    int value=sine[phase>>22];
    if (channel==9) { noise=noise*1664525u+1013904223u;value=(int)(noise>>17)-16384; }
    else if(program==29 || program==30) {
      int saw=(int)(phase>>17)-16384;
      float drive=(value*2+saw)*.00011f;
      value=(int)(drive/(1+fabsf(drive))*19000);
      value=(value*3+sine[(phase*2u)>>22])/4;
    }
    else if (program>=48 && program<56) value=(value*4+sine[(phase*2u)>>22]+sine[(phase*3u)>>22]/3)/5;
    else if (program>=56 && program<64) value=(value*6+sine[(phase*2u)>>22]*2+sine[(phase*3u)>>22])/9;
    else if (program>=32 && program<40) value=(value*4+sine[(phase*2u)>>22])/5;
    unsigned attack=program>=48 && program<56 ? RATE/20 : program>=56 && program<64 ? RATE/33 : RATE/80;
    float envelope=fminf(1,i/(float)attack);
    if (channel==9) {
      if(note==36){value=(sine[phase>>22]*3+value)/4;envelope*=expf(-(float)i/(RATE/18.f));}
      else envelope*=expf(-(float)i/(RATE/(note==42?55.f:35.f)));
    }
    else if(program==29 || program==30)envelope*=.62f+.38f*expf(-(float)i/(RATE/9.f));
    else if (i>=length) envelope*=1-(i-length)/(float)(tail?tail:1);
    int sample=theme.pcm[start+i]+(int)(value*envelope*velocity/(127.f*9));
    theme.pcm[start+i]=(int16_t)(sample>32767?32767:sample< -32768?-32768:sample);
  }
}
static bool bake_theme(void) {
  theme.pcm=calloc(theme.count,sizeof(int16_t));if (!theme.pcm) return false;
  memory+=(size_t)theme.count*2;
  unsigned starts[16][128]={{0}},velocity[16][128]={{0}},program[16]={0},volume[16];
  for (int ch=0;ch<16;ch++) volume[ch]=100;
  for (unsigned i=0;i<event_count;i++) {
    Event e=events[i];unsigned ch=e.status&15,type=e.status&0xf0;
    if (type==0xc0) program[ch]=e.a;
    if (type==0xb0 && e.a==7) volume[ch]=e.b;
    if (type==0x80 || type==0x90) {
      if (velocity[ch][e.a]) {
        synth_note(e.a,velocity[ch][e.a],program[ch],ch,starts[ch][e.a],e.frame);
        velocity[ch][e.a]=0;
      }
      if (type==0x90 && e.b) { starts[ch][e.a]=e.frame;velocity[ch][e.a]=e.b*volume[ch]/127; }
    }
  }
  for (unsigned ch=0;ch<16;ch++) for (unsigned n=0;n<128;n++)
    if (velocity[ch][n]) synth_note(n,velocity[ch][n],program[ch],ch,starts[ch][n],theme.count-RATE/5);
  int peak=0;
  for (unsigned i=0;i<theme.count;i++) if (abs(theme.pcm[i])>peak) peak=abs(theme.pcm[i]);
  if (peak) for (unsigned i=0;i<theme.count;i++)
    theme.pcm[i]=(int16_t)((int)theme.pcm[i]*12000/peak);
  return true;
}
static bool load_effect(unsigned i,const char *name) {
  char portable[160],path[180];snprintf(portable,sizeof portable,"assets/audio/%s.wav",name);
  ff_native_path(path,sizeof path,portable);
  SDL_AudioSpec spec;Uint8 *data;Uint32 length;
  if (!SDL_LoadWAV(path,&spec,&data,&length)) return false;
  if (spec.freq!=RATE || spec.channels!=1 || length>RATE*8u) { SDL_FreeWAV(data);return false; }
  SDL_AudioCVT cvt;
  if (SDL_BuildAudioCVT(&cvt,spec.format,1,RATE,AUDIO_S16SYS,1,RATE)<0) { SDL_FreeWAV(data);return false; }
  cvt.len=(int)length;cvt.buf=malloc((size_t)length*cvt.len_mult);
  if (!cvt.buf) { SDL_FreeWAV(data);return false; }
  memcpy(cvt.buf,data,length);SDL_FreeWAV(data);
  if (SDL_ConvertAudio(&cvt)<0) { free(cvt.buf);return false; }
  samples[i]=(Sample){(int16_t *)cvt.buf,(unsigned)cvt.len_cvt/2};memory+=(size_t)length*cvt.len_mult;return true;
}
static void mix(void *unused,Uint8 *stream,int bytes) {
  (void)unused;int16_t *out=(int16_t *)stream;int count=bytes/4;
  int next=music_gain+(title && !hardware ? 16 : -24);
  if (next<0) next=0;
  if (next>256) next=256;
  for (int i=0;i<count;i++) {
    int l=0,r=0;
    if (theme.pcm) {
      int gain=music_gain+(next-music_gain)*i/(count?count:1);
      int value=theme.pcm[theme_pos]*music_volume/100*gain/256;l=r=value;
      if (++theme_pos>=theme.count) theme_pos=0;
    }
    for (int v=0;v<VOICES;v++) {
      Voice *s=&voices[v];if (!s->sample) continue;
      int value=s->sample->pcm[s->pos++];
      int volume=s->sample>=samples+EFFECTS ? voice_volume : sound_volume;
      l+=value*s->left/128*volume/100;r+=value*s->right/128*volume/100;
      if (s->pos>=s->sample->count) s->sample=NULL;
    }
    out[i*2]=(int16_t)(l>32767?32767:l< -32768?-32768:l);
    out[i*2+1]=(int16_t)(r>32767?32767:r< -32768?-32768:r);
  }
  music_gain=next;
  if (!next && !title) theme_pos=0;
}
static void lock(void) { if (opened) SDL_LockAudio(); }
static void unlock(void) { if (opened) SDL_UnlockAudio(); }
static void play(unsigned id,float gain,float pan,int priority) {
  if (id>=SAMPLES || !samples[id].pcm || !samples[id].count) return;
  if (!opened || (id>=EFFECTS ? !voice_volume : !sound_volume)) return;
  lock();int chosen=-1;
  for (int i=0;i<VOICES;i++) if (!voices[i].sample) { chosen=i;break; }
  if (chosen<0) for (int i=0;i<VOICES;i++) if (voices[i].priority<priority) { chosen=i;break; }
  if (chosen>=0) voices[chosen]=(Voice){&samples[id],0,(int)(gain*(1-pan*.7f)*110),
      (int)(gain*(1+pan*.7f)*110),priority};
  unlock();
}
void audio_configure(int sound,int music,int voice,int midi) {
  lock();sound_volume=sound;music_volume=music;voice_volume=voice;unlock();
  if (!ready || midi==midi_mode) return;
  ff_midi_close();hw_running=false;midi_mode=midi;
  bool available=midi && ff_midi_open();
  if (available) fprintf(stderr,"MIDI: %s\n",ff_midi_name());
  lock();hardware=available;unlock();
  if (opened && !started) { started=true;SDL_PauseAudio(0); }
}
bool audio_init(void) {
  if (ready) return opened || hardware;
  for (int i=0;i<1024;i++) sine[i]=(int16_t)(sinf(i*6.28318530718f/1024)*16384);
  const char *names[FOOTSTEP_FIRST]={"rifle","sniper","smg","hit","reload","objective","click","heavy","pistol","throw","knife","explosion"};
  for(int song=0;song<2;song++) {
    events=scores[song];theme=(Sample){0};
    if(!load_midi(song?"pause":"title") || !bake_theme()){free(theme.pcm);theme=(Sample){0};audio_close();return false;}
    songs[song]=theme;score_counts[song]=event_count;
  }
  song_index=0;theme=songs[0];events=scores[0];event_count=score_counts[0];
  for (unsigned i=0;i<FOOTSTEP_FIRST;i++) if (!load_effect(i,names[i])) { audio_close();return false; }
  const char *surfaces[FOOT_SURFACES]={"grass","stone","gravel","leaves","water"};
  for(unsigned surface=0;surface<FOOT_SURFACES;surface++)for(unsigned variant=0;variant<STEP_VARIANTS;variant++) {
    char name[48];snprintf(name,sizeof name,"step-%s-%u",surfaces[surface],variant);
    if(!load_effect(FOOTSTEP_FIRST+surface*STEP_VARIANTS+variant,name)){audio_close();return false;}
  }
  for (unsigned i=0;i<SPEECH;i++) {
    char name[24];snprintf(name,sizeof name,"voice-%u",i);
    if (!load_effect(EFFECTS+i,name)) { audio_close();return false; }
  }
  ready=true;
  if (SDL_InitSubSystem(SDL_INIT_AUDIO)==0) {
    SDL_AudioSpec desired;memset(&desired,0,sizeof desired);
    desired.freq=RATE;desired.format=AUDIO_S16SYS;desired.channels=2;desired.samples=512;desired.callback=mix;
    opened=SDL_OpenAudio(&desired,NULL)==0;
  }
  return opened;
}
void audio_close(void) {
  if (opened) { SDL_CloseAudio();opened=false; }
  ff_midi_close();hardware=hw_running=false;
  for (unsigned i=0;i<SAMPLES;i++) { free(samples[i].pcm);samples[i]=(Sample){0}; }
  for(int i=0;i<2;i++){free(songs[i].pcm);songs[i]=(Sample){0};}
  theme=(Sample){0};events=scores[0];song_index=0;memset(voices,0,sizeof voices);
  ready=false;memory=0;midi_mode=-1;tracked=false;speech_gap=0;was_active=false;last_page=-1;started=false;
  title=true;music_gain=0;theme_pos=0;event_count=0;
}
static void midi_tick(bool menu) {
  if (!hardware) return;
  if (!menu || !music_volume) { if (hw_running) ff_midi_silence();hw_running=false;return; }
  uint64_t now=ff_perf_counter(),freq=ff_perf_frequency();
  if (!hw_running) {
    ff_midi_silence();hw_start=now;event_pos=0;hw_running=true;hw_volume=-1;
    for (int ch=0;ch<16;ch++) channel_volume[ch]=100;
  }
  uint64_t elapsed=(now-hw_start)*RATE/freq;
  if (elapsed>=theme.count) { ff_midi_silence();hw_start=now;event_pos=0;elapsed=0;hw_volume=-1; }
  if (hw_volume!=music_volume) {
    for (int ch=0;ch<16;ch++)
      if (!ff_midi_send(0xb0|ch,7,channel_volume[ch]*(unsigned)music_volume/100)) goto failed;
    hw_volume=music_volume;
  }
  while (event_pos<event_count && events[event_pos].frame<=elapsed) {
    Event e=events[event_pos++];unsigned ch=e.status&15;
    if ((e.status&0xf0)==0xb0 && e.a==7) { channel_volume[ch]=e.b;e.b=(unsigned char)(e.b*music_volume/100); }
    if (!ff_midi_send(e.status,e.a,e.b)) goto failed;
  }
  return;
failed:
  ff_midi_close();hw_running=false;lock();hardware=false;unlock();
}
void audio_tick(int listener,bool active,int page,int selection,float dt) {
  if (!ready) return;
  int desired=!active?0:page!=UI_CLOSED?1:-1;
  if(desired>=0 && desired!=song_index) {
    if(hw_running)ff_midi_silence();
    hw_running=false;
    lock();song_index=desired;theme=songs[desired];events=scores[desired];event_count=score_counts[desired];theme_pos=0;music_gain=0;unlock();
  }
  lock();title=desired>=0;unlock();midi_tick(desired>=0);
  if (last_page>=0 && (page!=last_page || selection!=last_selection)) play(CLICK_SOUND,.55f,0,1);
  last_page=page;last_selection=selection;
  if (!active || !tracked || !was_active) {
    memcpy(previous,game.actors,sizeof previous);last_impact=game.impact_serial;last_blast=game.blast_serial;memset(steps,0,sizeof steps);memset(step_number,0,sizeof step_number);tracked=true;was_active=active;
    last_objectives=0;for (int k=0;k<OBJECTIVES;k++) last_objectives+=game.objectives[k].done;
    return;
  }
  speech_gap=fmaxf(0,speech_gap-dt);
  Actor *camera=&game.actors[listener];
  for (int i=0;i<ACTORS;i++) {
    Actor *a=&game.actors[i],*p=&previous[i];
    if (!a->active) continue;
    float dx=a->x-camera->x,dz=a->z-camera->z,d=hypotf(dx,dz);
    float gain=i==listener?1:1/(1+d*d/900);
    float pan=d>1?clampf((-dx*cosf(camera->yaw)+dz*sinf(camera->yaw))/d,-1,1):0;
    bool shot=(a->shot_anim>0 && (p->shot_anim<=0 || a->cooldown>p->cooldown+.02f)) ||
              (a->flash>0 && p->flash<=0) ||
              (a->ammo<p->ammo && a->weapon==p->weapon && p->hp>0);
    if (i>=PLAYERS && a->hp>0 && a->voice_serial!=p->voice_serial && d<35 && speech_gap<=0) {
      float speech_gain=.75f/(1+d*d/100);
      if (!visible(camera->x,camera->y,camera->z,a->x,a->y-.3f,a->z)) speech_gain*=.3f;
      play(EFFECTS+(unsigned)a->voice%SPEECH,speech_gain,pan,2);speech_gap=1.5f;
    }
    if (shot && a->hp>0 && d<weapons[a->weapon].hearing*1.6f) {
      unsigned effect=a->weapon==W_HEAVY?HEAVY_SOUND:a->weapon==W_PISTOL?PISTOL_SOUND:a->weapon==W_KNIFE?KNIFE_SOUND:a->weapon>=W_FRAG?THROW_SOUND:(unsigned)a->weapon;
      float shot_gain=a->weapon==W_HEAVY?1.15f/(1+d*d/14400):gain;
      play(effect,shot_gain,pan,3);
    }
    if (a->hp<p->hp && d<50) play(HIT_SOUND,gain,pan,4);
    if (a->reload>0 && p->reload<=0 && i==listener) play(RELOAD_SOUND,.7f,0,2);
    if (a->hp>0 && a->water_state!=WATER_SWIM && d<25 && fabsf(a->vy)<.2f) {
      steps[i]+=a->speed*fminf(dt,.1f);
      if (steps[i]>.77f) {
        steps[i]=fmodf(steps[i],.77f);
        unsigned surface=(unsigned)footstep_surface(a->x,a->z);
        unsigned variant=(++step_number[i]+(unsigned)i*2)%STEP_VARIANTS;
        play(FOOTSTEP_FIRST+surface*STEP_VARIANTS+variant,gain*.45f,pan,1);
      }
    }
  }
  for(int i=0;i<IMPACTS;i++) {
    Impact *hit=&game.impacts[i];if(!hit->serial || hit->age>.25f || (int32_t)(hit->serial-last_impact)<=0)continue;
    float dx=hit->x-camera->x,dz=hit->z-camera->z,d=hypotf(dx,dz);
    if(d<40) {
      float gain=.6f/(1+d*d/144);
      if(!visible(camera->x,camera->y,camera->z,hit->x+hit->nx*.08f,hit->y+hit->ny*.08f,hit->z+hit->nz*.08f))gain*=.3f;
      float pan=d>1?clampf((-dx*cosf(camera->yaw)+dz*sinf(camera->yaw))/d,-1,1):0;
      play(HIT_SOUND,gain,pan,2);
    }
  }
  for(int i=0;i<SMOKES;i++) {const Blast *b=&game.blasts[i];if(!b->serial || b->smoke || b->age>.25f || (int32_t)(b->serial-last_blast)<=0)continue;
    float dx=b->x-camera->x,dz=b->z-camera->z,d=hypotf(dx,dz);
    if(d<240)play(EXPLOSION_SOUND,1/(1+d*d/3600),d>1?clampf((-dx*cosf(camera->yaw)+dz*sinf(camera->yaw))/d,-1,1):0,4);
  }
  last_blast=game.blast_serial;
  last_impact=game.impact_serial;
  int complete=0;for (int k=0;k<OBJECTIVES;k++) complete+=game.objectives[k].done;
  if (complete>last_objectives) play(OBJECTIVE_SOUND,.65f,0,3);
  last_objectives=complete;memcpy(previous,game.actors,sizeof previous);
}
size_t audio_bytes(void) { return memory; }
const char *audio_backend(void) { return hardware?"hardware MIDI":opened?"SDL / internal MIDI":"disabled"; }
int audio_self_test(void) {
  if (!audio_init()) { audio_close();return 1; }
  audio_configure(80,40,45,0);
  SDL_PauseAudio(1);
  int fail=0,peak=0;
  for (unsigned i=0;i<theme.count;i++) if (abs(theme.pcm[i])>peak) peak=abs(theme.pcm[i]);
  fail|=peak!=12000;
  /* A percussion note must decay without clipping or a sustained DC plateau. */
  Sample song=theme;
  theme=(Sample){calloc(RATE/2,sizeof(int16_t)),RATE/2};
  if (!theme.pcm) { theme=song;audio_close();return 1; }
  synth_note(38,100,0,9,0,RATE/5);
  uint64_t early=0,late=0;
  for (unsigned i=0;i<theme.count;i++) {
    fail|=abs(theme.pcm[i])>=16000;
    if (i<RATE/20) early+=(unsigned)abs(theme.pcm[i]);
    if (i>=RATE/5 && i<RATE/4) late+=(unsigned)abs(theme.pcm[i]);
  }
  fail|=!early || early<late*20;
  free(theme.pcm);theme=song;
  fail|=songs[0].count==songs[1].count || !songs[1].pcm;
  int pause_peak=0;for(unsigned i=0;i<songs[1].count;i++)if(abs(songs[1].pcm[i])>pause_peak)pause_peak=abs(songs[1].pcm[i]);
  fail|=pause_peak!=12000;
  int16_t output[4096];music_gain=256;title=true;theme_pos=0;
  mix(NULL,(Uint8 *)output,sizeof output);
  unsigned energy=0;for (unsigned i=0;i<4096;i++) energy+=(unsigned)abs(output[i]);
  if (!energy) { audio_close();return 1; }
  title=false;music_gain=0;play(RIFLE,1,-1,3);mix(NULL,(Uint8 *)output,sizeof output);
  uint64_t left=0,right=0;for (unsigned i=0;i<2048;i++) { left+=(unsigned)abs(output[i*2]);right+=(unsigned)abs(output[i*2+1]); }
  fail|=left<=right || !right;
  audio_configure(100,0,0,0);
  for(unsigned i=FOOTSTEP_FIRST;i<EFFECTS;i++) {
    fail|=!samples[i].pcm || !samples[i].count || samples[i].count>RATE;
    memset(voices,0,sizeof voices);play(i,.45f,0,1);mix(NULL,(Uint8 *)output,sizeof output);
    uint64_t energy=0;for(unsigned j=0;j<4096;j++)energy+=(unsigned)abs(output[j]);
    fail|=!energy;
  }
  /* Speech stays audible with effects muted, and has an independent mute. */
  memset(voices,0,sizeof voices);audio_configure(0,0,100,0);
  for(unsigned clip=0;clip<SPEECH;clip++) {
    fail|=!samples[EFFECTS+clip].pcm || !samples[EFFECTS+clip].count;
    play(EFFECTS+clip,.7f,0,2);mix(NULL,(Uint8 *)output,sizeof output);
    uint64_t speech=0;
    for(unsigned i=0;i<4096;i++)speech+=(unsigned)abs(output[i]);
    fail|=!speech;memset(voices,0,sizeof voices);
  }
  audio_configure(100,0,0,0);play(EFFECTS,1,0,2);
  mix(NULL,(Uint8 *)output,sizeof output);
  for(unsigned i=0;i<4096;i++)fail|=output[i]!=0;
  audio_configure(0,0,0,0);mix(NULL,(Uint8 *)output,sizeof output);
  for (unsigned i=0;i<4096;i++) fail|=output[i]!=0;
  last_blast=UINT32_MAX;audio_tick(0,false,UI_MAIN,0,.016f);
  fail|=last_blast!=game.blast_serial;
  audio_close();return fail;
}

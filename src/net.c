#include "game.h"
#include "udp.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define HEADER 24
#define SNAP (HEADER + ACTORS * 44 + 20)
enum { HELLO = 1, COMMAND = 2, SNAPSHOT = 3, REJECT = 4, LEAVE = 5, IMPACT_STATE=6, TRACER_STATE=7, INVENTORY_STATE=8, BLAST_STATE=9, GOAL_STATE=10, OBJECT_STATE=11 };
typedef struct {
  FFAddress addr;
  uint32_t token, seq;
  double seen,impact_sent,trace_sent;
  uint32_t impact_serial;
  int used, have_seq;
} Peer;
struct Net {
  FFUdp *socket;
  int server, id, loadout;
  uint32_t token, seq, last_snapshot,last_impact,last_trace,last_inventory,last_blast;
  uint32_t last_goals,last_objects[(MISSION_OBJECTS+15)/16];
  bool have_snapshot, ended;
  FFAddress remote;
  Peer peers[PLAYERS];
  double received, sent;
  float accumulator;
  char status[100];
};
static double now(void) { return game_ticks() / 1000.; }
static void put(uint8_t *p, uint32_t v) {
  p[0] = (uint8_t)(v >> 24);
  p[1] = (uint8_t)(v >> 16);
  p[2] = (uint8_t)(v >> 8);
  p[3] = (uint8_t)v;
}
static uint32_t get(const uint8_t *p) {
  return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 |
         p[3];
}
static bool newer(uint32_t a, uint32_t b) { return (int32_t)(a - b) > 0; }
static void fixed(uint8_t *p, float v, float scale) {
  put(p, (uint32_t)(int32_t)lroundf(v * scale));
}
static float unfixed(const uint8_t *p, float scale) {
  return (int32_t)get(p) / scale;
}
static bool same(FFAddress a, FFAddress b) {
  return a.host == b.host && a.port == b.port;
}
static void header(uint8_t *p, int type, int id, uint32_t seq, uint32_t token) {
  memset(p, 0, HEADER);
  memcpy(p, "FF12", 4);
  p[4] = PROTOCOL;
  p[5] = (uint8_t)type;
  p[6] = (uint8_t)id;
  p[7] = (uint8_t)(type == SNAPSHOT ? game.mission : 0);
  put(p + 8, seq);
  put(p + 12, token);
  put(p + 16, (map.hash ^ missions_hash()));
  put(p + 20, game.tick);
}
static Net *open_net(int port) {
  Net *n = calloc(1, sizeof *n);
  if (!n)
    return NULL;
  n->socket = ff_udp_open((uint16_t)port);
  n->id = -1;
  if (!n->socket) {
    fprintf(stderr, "UDP socket konnte nicht geoeffnet werden.\n");
    free(n);
    return NULL;
  }
  return n;
}
Net *net_server(int port) {
  Net *n = open_net(port);
  if (!n)
    return NULL;
  n->server = 1;
  n->id = 0;
  snprintf(n->status, sizeof n->status, "LAN HOST :%d", port);
  printf("Netzkarte %08x\n",map.hash ^ missions_hash());
  printf("SERVER READY UDP %d\n", port);
  fflush(stdout);
  return n;
}
Net *net_client(const char *host, int port) {
  Net *n = open_net(0);
  if (!n)
    return NULL;
  if (!ff_udp_resolve(&n->remote, host, (uint16_t)port)) {
    fprintf(stderr, "Adresse konnte nicht aufgeloest werden: %s\n", host);
    net_close(n);
    return NULL;
  }
  n->token = ff_session_token();
  n->sent = -1;
  n->received = now();
  snprintf(n->status, sizeof n->status, "VERBINDE %s:%d", host, port);
  return n;
}
void net_loadout(Net *n, int weapon, int kit, int face) {
  if (n)
    n->loadout = (weapon & 3) | ((kit & 3) << 2) | ((face&15)<<4);
}
void net_face(Net *n,int face){if(n)n->loadout=(n->loadout&~240)|((face&15)<<4);}
void net_equipment(Net *n,int secondary,int utility){if(n)n->loadout=(n->loadout&255)|((secondary&3)<<8)|((utility&3)<<10);}
void net_close(Net *n) {
  if (n) {
    uint8_t packet[HEADER];
    if (n->server) {
      for (int i = 1; i < PLAYERS; i++)
        if (n->peers[i].used) {
          header(packet, LEAVE, i, ++n->seq, n->peers[i].token);
          ff_udp_send(n->socket, packet, (int)(HEADER), n->peers[i].addr);
        }
    } else {
      header(packet, LEAVE, n->id < 0 ? 255 : n->id, ++n->seq, n->token);
      ff_udp_send(n->socket, packet, (int)(HEADER), n->remote);
    }
    ff_udp_close(n->socket);
    free(n);
  }
}
int net_id(Net *n) { return n ? n->id : 0; }
bool net_finished(Net *n) { return n && n->ended; }
bool net_connected(Net *n) {
  return !n || n->server ||
         (!n->ended && n->id >= 0 && now() - n->received < 5);
}
int net_peers(Net *n) {
  int count = 0;
  if (n && n->server)
    for (int i = 1; i < PLAYERS; i++)
      count += n->peers[i].used;
  return count;
}
const char *net_status(Net *n) {
  return n ? n->status : "OFFLINE / LOKALE MISSION";
}
static void pack_snapshot(uint8_t *p) {
  for (int i = 0; i < ACTORS; i++, p += 44) {
    Actor *a = &game.actors[i];
    fixed(p, a->x, 100);
    fixed(p + 4, a->z, 100);
    fixed(p + 8, a->y, 100);
    fixed(p + 12, a->yaw, 10000);
    fixed(p + 16, a->pitch, 10000);
    fixed(p + 20, a->hp, 100);
    put(p + 24, (uint32_t)a->ammo | ((uint32_t)a->active << 8) |
                    ((a->flash > 0u ? 1u : 0u) << 9) |
                    ((a->hit > 0 ? 1u : 0u) << 10) |
                    ((uint32_t)(a->weapon&3) << 11) | ((uint32_t)a->kit << 13) |
                    ((a->speed > .15f ? 1u : 0u) << 15) |
                    ((a->aiming ? 1u : 0u) << 16) |
                    ((a->shot_anim > 0 ? 1u : 0u) << 17) |
                    ((uint32_t)(clampf(a->aim,0,1)*63) << 18) |
                    ((uint32_t)(clampf(a->stride,0,.9999f)*255) << 24));
    put(p+40,(uint32_t)(clampf(a->death_time,0,1.1f)*1000) |
        ((uint32_t)(clampf(a->hit,0,.36f)*1000)<<11) | ((uint32_t)(a->face&15)<<20) |
        ((uint32_t)(a->wounds&7)<<24) | ((uint32_t)(a->water_state&3)<<27) | ((uint32_t)(a->stance&3)<<29) | ((uint32_t)(a->weapon>>2)<<31));
    put(p + 28, (uint32_t)a->kills);
    put(p + 36,(uint32_t)(a->voice&7) | ((a->voice_serial&65535u)<<3) | ((uint32_t)(a->alert_state&3)<<19) | ((uint32_t)(a->slot&3)<<21) | ((uint32_t)(a->primary&3)<<23) | ((uint32_t)(a->secondary&3)<<25) | ((uint32_t)(a->utility&3)<<27));
    put(p + 32, (uint32_t)(clampf(a->reload, 0, 60) * 1000) |
                    ((uint32_t)(clampf(a->respawn, 0, 60) * 1000) << 16));
  }
  put(p,game.round);put(p+4,game.round_tick);
  put(p+8,(uint32_t)game.goal_count | ((uint32_t)game.won<<8) | ((uint32_t)game.failed<<9));p+=12;
  fixed(p,game.ferry_position,1000000);fixed(p+4,game.ferry_target,1000000);
}
static void unpack_snapshot(const uint8_t *p) {
  for (int i = 0; i < ACTORS; i++, p += 44) {
    Actor *a = &game.actors[i];
    a->x = unfixed(p, 100);
    a->z = unfixed(p + 4, 100);
    a->y = unfixed(p + 8, 100);
    a->yaw = unfixed(p + 12, 10000);
    a->pitch = unfixed(p + 16, 10000);
    a->hp = unfixed(p + 20, 100);
    uint32_t b = get(p + 24);
    a->speed = (b & (1u << 15)) ? 1.6f : 0;
    a->aiming = (b & (1u << 16)) != 0;
    a->aim = ((b >> 18) & 63) / 63.f;
    a->stride = (b >> 24) / 255.f;
    if (b & (1u << 17)) a->shot_anim = fmaxf(a->shot_anim,.14f);
    a->ammo = (int)(b & 255);
    a->active = (b >> 8) & 1;
    a->weapon = ((b >> 11) & 3) | ((get(p+40)>>31)<<2);
    a->kit = (b >> 13) & 3;
    if (a->weapon >= WEAPON_COUNT)
      a->weapon = 0;
    if (a->kit >= KIT_COUNT)
      a->kit = 0;
    a->flash = (b & (1 << 9)) ? .06f : 0;
    a->hit = (b & (1 << 10)) ? .2f : 0;
    uint32_t speech=get(p+36);
    a->slot=(speech>>21)&3;a->primary=(speech>>23)&3;a->secondary=(speech>>25)&3;a->utility=(speech>>27)&3;
    a->voice=speech&7;a->voice_serial=(speech>>3)&65535u;a->alert_state=(speech>>19)&3;
    uint32_t animation=get(p+40);
    a->death_time=(animation&2047)*.001f;a->hit=((animation>>11)&511)*.001f;
    a->face=(animation>>20)&15;a->wounds=(animation>>24)&7;
    a->stance=(animation>>29)&3;if(a->stance>LIE)a->stance=STAND;
    a->water_state=(animation>>27)&3;if(a->water_state>WATER_SWIM)a->water_state=WATER_DRY;
    a->kills = (int)get(p + 28);
    b = get(p + 32);
    a->reload = (b & 65535) * .001f;
    a->respawn = (b >> 16) * .001f;
  }
  uint32_t round=get(p);game.round_tick=get(p+4);
  uint32_t flags=get(p+8);game.goal_count=flags&255;game.won=(flags>>8)&1;game.failed=(flags>>9)&3;p+=12;
  if(round!=game.round){
    memset(game.impacts,0,sizeof game.impacts);memset(game.tracers,0,sizeof game.tracers);
    memset(game.projectiles,0,sizeof game.projectiles);memset(game.blasts,0,sizeof game.blasts);
    game.ferry_passengers=0;
  }
  game.round=round;
  game.ferry_position=clampf(unfixed(p,1000000),0,1);game.ferry_target=clampf(unfixed(p+4,1000000),0,1);ferry_place(game.ferry_position);
}
static void send_scene(Net*n,int id){
  uint8_t packet[32+16*32];header(packet,GOAL_STATE,id,++n->seq,n->peers[id].token);
  packet[7]=(uint8_t)game.goal_count;put(packet+24,game.round);
  for(int i=0;i<game.goal_count;i++){uint8_t*q=packet+28+i*16;Objective*o=&game.objectives[i];fixed(q,o->x,100);fixed(q+4,o->z,100);fixed(q+8,o->progress,1000);put(q+12,(uint32_t)o->done);}
  ff_udp_send(n->socket,packet,28+game.goal_count*16,n->peers[id].addr);
  for(int first=0;first<game.object_count;first+=16){
    int count=game.object_count-first;if(count>16)count=16;
    header(packet,OBJECT_STATE,id,++n->seq,n->peers[id].token);packet[7]=(uint8_t)count;put(packet+24,game.round);put(packet+28,(uint32_t)first);
    for(int i=0;i<count;i++){uint8_t*q=packet+32+i*32;ObjectState*o=&game.objects[first+i];
      fixed(q,o->x,100);fixed(q+4,o->y,100);fixed(q+8,o->z,100);fixed(q+12,o->yaw,10000);fixed(q+16,o->hp,100);fixed(q+20,o->stride,1000);
      put(q+24,(uint32_t)(o->state&15)|((uint32_t)(o->route&31)<<4)|((uint32_t)((o->follow+1)&31)<<9)|((uint32_t)(o->uses&7)<<14));put(q+28,0);
    }
    ff_udp_send(n->socket,packet,32+count*32,n->peers[id].addr);
  }
}
static void send_impacts(Net *n,int id) {
  if(!game.impact_serial)return;
  Peer *peer=&n->peers[id];
  if(peer->impact_serial==game.impact_serial && now()-peer->impact_sent<1)return;
  peer->impact_serial=game.impact_serial;peer->impact_sent=now();
  uint8_t packet[HEADER+IMPACTS*20];int count=0;
  header(packet,IMPACT_STATE,id,++n->seq,n->peers[id].token);
  for(int i=0;i<IMPACTS;i++) {
    const Impact *hit=&game.impacts[i];if(!hit->serial)continue;
    uint8_t *p=packet+HEADER+count++*20;
    fixed(p,hit->x,1000);fixed(p+4,hit->y,1000);fixed(p+8,hit->z,1000);
    put(p+12,((uint32_t)(int32_t)roundf(hit->nx*127)&255) |
        (((uint32_t)(int32_t)roundf(hit->ny*127)&255)<<8) |
        (((uint32_t)(int32_t)roundf(hit->nz*127)&255)<<16) |
        ((uint32_t)clampf(hit->age*10,0,255)<<24));
    put(p+16,hit->serial);
  }
  packet[7]=(uint8_t)count;ff_udp_send(n->socket,packet,HEADER+count*20,n->peers[id].addr);
}
static void unpack_impacts(const uint8_t *p,int count) {
  for(int i=0;i<count;i++,p+=20) {
    uint32_t normal=get(p+12),serial=get(p+16);if(!serial)continue;
    int nx=(int)(normal&255),ny=(int)((normal>>8)&255),nz=(int)((normal>>16)&255);
    if(nx>127)nx-=256;
    if(ny>127)ny-=256;
    if(nz>127)nz-=256;
    game.impacts[serial%IMPACTS]=(Impact){unfixed(p,1000),unfixed(p+4,1000),unfixed(p+8,1000),nx/127.f,ny/127.f,nz/127.f,serial,(normal>>24)*.1f};
    if(!game.impact_serial || newer(serial,game.impact_serial))game.impact_serial=serial;
  }
}
static void send_tracers(Net *n,int id) {
  Peer *peer=&n->peers[id];double time=now();if(time-peer->trace_sent<.08)return;peer->trace_sent=time;
  uint8_t packet[HEADER+TRACERS*36];header(packet,TRACER_STATE,id,++n->seq,peer->token);int count=0;
  for(int i=0;i<TRACERS;i++) {
    const Tracer *t=&game.tracers[i];if(!t->serial || t->age>2.4f)continue;
    uint8_t *p=packet+HEADER+count++*36;
    fixed(p,t->x,100);fixed(p+4,t->y,100);fixed(p+8,t->z,100);fixed(p+12,t->tx,100);fixed(p+16,t->ty,100);fixed(p+20,t->tz,100);
    put(p+24,(t->serial&0xffffffu)|((uint32_t)(t->age*100)<<24));
    put(p+28,(uint32_t)clampf(t->speed,0,65535)|((uint32_t)(clampf(t->duration,0,60)*1000)<<16));put(p+32,(uint32_t)t->kind);
  }
  if(count){packet[7]=(uint8_t)count;ff_udp_send(n->socket,packet,HEADER+count*36,peer->addr);}
}
static void unpack_tracers(const uint8_t *p,int count) {
  for(int i=0;i<count;i++,p+=36) {
    uint32_t packed=get(p+24),serial=packed&0xffffffu;if(!serial)continue;
    game.tracers[serial%TRACERS]=(Tracer){unfixed(p,100),unfixed(p+4,100),unfixed(p+8,100),unfixed(p+12,100),unfixed(p+16,100),unfixed(p+20,100),(packed>>24)*.01f,serial,(float)(get(p+28)&65535),(get(p+28)>>16)*.001f,(int)(get(p+32)%WEAPON_COUNT)};
  }
}
static void send_inventory(Net *n,int id) {
  uint8_t p[HEADER+20];header(p,INVENTORY_STATE,id,++n->seq,n->peers[id].token);const Actor *a=&game.actors[id];
  p[24]=a->primary;p[25]=a->secondary;p[26]=a->utility;p[27]=a->slot;
  for(int k=0;k<4;k++){unsigned loaded=k==a->slot?a->ammo:a->loaded[k],reserve=a->reserve[k];p[28+k*2]=loaded>>8;p[29+k*2]=loaded;p[36+k*2]=reserve>>8;p[37+k*2]=reserve;}
  ff_udp_send(n->socket,p,sizeof p,n->peers[id].addr);
  uint8_t effects[HEADER+SMOKES*24];header(effects,BLAST_STATE,id,++n->seq,n->peers[id].token);int count=0;
  for(int k=0;k<SMOKES;k++){const Blast *b=&game.blasts[k];if(!b->serial || b->age>20)continue;uint8_t *q=effects+HEADER+count++*24;
    fixed(q,b->x,100);fixed(q+4,b->y,100);fixed(q+8,b->z,100);put(q+12,b->serial);put(q+16,(uint32_t)(b->age*1000));put(q+20,b->smoke);}
  if(count){effects[7]=(uint8_t)count;ff_udp_send(n->socket,effects,HEADER+count*24,n->peers[id].addr);}
}
void net_poll(Net *n, Input input) {
  if (!n)
    return;
  uint8_t p[1500];
  FFAddress from;
  int len;
  // Bound receive work even when a peer floods the socket.
  for (int packets = 0; packets < 128; packets++) {
    len = ff_udp_receive(n->socket, p, sizeof p, &from);
    if (len < 0)
      break;
    if (len < HEADER || memcmp(p, "FF12", 4) || p[4] != PROTOCOL)
      continue;
    int type = p[5], id = p[6];
    uint32_t token = get(p + 12), seq = get(p + 8);
    if (n->server) {
      if (type == LEAVE && len == HEADER && get(p + 16) == (map.hash ^ missions_hash())) {
        for (int i = 1; i < PLAYERS; i++) {
          Peer *peer = &n->peers[i];
          if (peer->used && peer->token == token && same(peer->addr, from)) {
            peer->used = 0;
            game.actors[i].active = 0;
          }
        }
        continue;
      }
      if (type == HELLO && len == HEADER) {
        int weapon = p[7] & 3, kit = (p[7] >> 2) & 3,face=p[7]>>4;
        if (weapon >= PRIMARY_COUNT || kit >= KIT_COUNT || face>=FACE_COUNT)
          continue;
        int slot = -1;
        for (int i = 1; i < PLAYERS; i++)
          if (n->peers[i].used && same(n->peers[i].addr, from) &&
              n->peers[i].token == token) {
            slot = i;
            break;
          }
        if (slot < 0)
          for (int i = 1; i < PLAYERS; i++)
            if (!n->peers[i].used) {
              slot = i;
              break;
            }
        if (get(p + 16) != (map.hash ^ missions_hash()) || slot < 0) {
          uint8_t r[HEADER];
          header(r, REJECT, 255, 0, token);
          put(r + 20, get(p + 16) != (map.hash ^ missions_hash()) ? 1 : 2);
          ff_udp_send(n->socket, r, (int)(sizeof r), from);
          continue;
        }
        Peer *peer = &n->peers[slot];
        if (!peer->used) {
          *peer =
              (Peer){.addr = from, .token = token, .seen = now(), .used = 1};
          game.actors[slot].weapon = weapon;
          game.actors[slot].kit = kit;game.actors[slot].face=face;
          game.actors[slot].secondary=get(p+20)&3;game.actors[slot].utility=(get(p+20)>>2)&3;
          if(game.actors[slot].secondary>2)game.actors[slot].secondary=0;
          if(game.actors[slot].utility>2)game.actors[slot].utility=0;
          actor_spawn(slot);
          printf("PLAYER JOIN %d\n", slot);
          fflush(stdout);
        }
        peer->seen = now();
        uint8_t reply[SNAP];
        header(reply, SNAPSHOT, slot, ++n->seq, token);
        pack_snapshot(reply + HEADER);
        ff_udp_send(n->socket, reply, (int)(sizeof reply), from);
        send_impacts(n,slot);send_scene(n,slot);
      } else if (type == COMMAND && len == HEADER + 20 && (int32_t)(get(p+20)-game.round_tick)>=0 && id > 0 &&
                 id < PLAYERS && get(p + 16) == (map.hash ^ missions_hash())) {
        Peer *peer = &n->peers[id];
        if (!peer->used || peer->token != token || !same(peer->addr, from) ||
            (peer->have_seq && !newer(seq, peer->seq)))
          continue;
        peer->seq = seq;
        peer->have_seq = 1;
        peer->seen = now();
        Actor *a = &game.actors[id];
        if(p[7]<FACE_COUNT)a->face=p[7];
        a->input = (Input){.yaw = remainderf(unfixed(p + 24, 10000), 2 * PI),
                           .pitch = clampf(unfixed(p + 28, 10000), -.9f, .9f),
                           .forward = clampf(unfixed(p + 32, 1000), -1, 1),
                           .strafe = clampf(unfixed(p + 36, 1000), -1, 1),
                           .buttons = get(p + 40) & 1023};
      }
    } else {
      if (!same(from, n->remote) || token != n->token)
        continue;
      if (type == LEAVE && len == HEADER && get(p + 16) == (map.hash ^ missions_hash())) {
        n->ended = true;
        snprintf(n->status, sizeof n->status, "HOST HAT DEN EINSATZ BEENDET");
        continue;
      }
      if (type == REJECT && len == HEADER) {
        snprintf(n->status, sizeof n->status, "ABGELEHNT: %s",
                 get(p + 20) == 1 ? "ANDERE KARTE" : "SERVER VOLL");
        continue;
      }
      if((type==GOAL_STATE || type==OBJECT_STATE || type==INVENTORY_STATE || type==BLAST_STATE || type==TRACER_STATE || type==IMPACT_STATE) &&
         (int32_t)(get(p+20)-game.round_tick)<0)continue;
      if(type==GOAL_STATE && n->have_snapshot && p[7]==game.goal_count && len==28+p[7]*16 && get(p+24)==game.round &&
         get(p+16)==(map.hash^missions_hash()) && (!n->last_goals || newer(seq,n->last_goals))){
        n->last_goals=seq;
        for(int i=0;i<game.goal_count;i++){const uint8_t*q=p+28+i*16;game.objectives[i]=(Objective){unfixed(q,100),unfixed(q+4,100),unfixed(q+8,1000),get(q+12)!=0};}continue;
      }
      if(type==OBJECT_STATE && n->have_snapshot && p[7]>0 && p[7]<=16 && len==32+p[7]*32 && get(p+24)==game.round && get(p+16)==(map.hash^missions_hash())){
        uint32_t first=get(p+28);if(first%16 || first+p[7]>(unsigned)game.object_count || first/16>=(MISSION_OBJECTS+15)/16)continue;
        if(n->last_objects[first/16] && !newer(seq,n->last_objects[first/16]))continue;
        n->last_objects[first/16]=seq;
        for(int i=0;i<p[7];i++){const uint8_t*q=p+32+i*32;ObjectState*o=&game.objects[first+i];uint32_t flags=get(q+24);
          *o=(ObjectState){unfixed(q,100),unfixed(q+4,100),unfixed(q+8,100),unfixed(q+12,10000),unfixed(q+16,100),unfixed(q+20,1000),(int)(flags&15),(int)((flags>>4)&31),(int)((flags>>9)&31)-1,(int)((flags>>14)&7)};
        }mission_scene_sync();continue;
      }
      if(type==INVENTORY_STATE && id==n->id && id>=1 && id<PLAYERS && n->have_snapshot && len==HEADER+20 && get(p+16)==(map.hash ^ missions_hash()) && (!n->last_inventory || newer(seq,n->last_inventory))) {
        n->last_inventory=seq;Actor *a=&game.actors[id];a->primary=p[24]%PRIMARY_COUNT;a->secondary=p[25]%3;a->utility=p[26]%3;a->slot=p[27]%4;a->inventory_ready=true;
        for(int k=0;k<4;k++){a->loaded[k]=(p[28+k*2]<<8)|p[29+k*2];a->reserve[k]=(p[36+k*2]<<8)|p[37+k*2];}continue;
      }
      if(type==BLAST_STATE && n->have_snapshot && p[7]<=SMOKES && len==HEADER+p[7]*24 && get(p+16)==(map.hash ^ missions_hash()) && (!n->last_blast || newer(seq,n->last_blast))) {
        n->last_blast=seq;for(int k=0;k<p[7];k++){const uint8_t *q=p+HEADER+k*24;uint32_t serial=get(q+12);if(newer(serial,game.blast_serial))game.blast_serial=serial;game.blasts[serial%SMOKES]=(Blast){unfixed(q,100),unfixed(q+4,100),unfixed(q+8,100),get(q+16)*.001f,serial,get(q+20)!=0};}continue;
      }
      if(type==TRACER_STATE && n->have_snapshot && p[7]<=TRACERS && len==HEADER+p[7]*36 && get(p+16)==(map.hash ^ missions_hash()) && (!n->last_trace || newer(seq,n->last_trace))) {
        n->last_trace=seq;unpack_tracers(p+HEADER,p[7]);continue;
      }
      if(type==IMPACT_STATE && n->have_snapshot && p[7]<=IMPACTS &&
         len==HEADER+p[7]*20 && get(p+16)==(map.hash ^ missions_hash()) && (!n->last_impact || newer(seq,n->last_impact))) {
        n->last_impact=seq;unpack_impacts(p+HEADER,p[7]);continue;
      }
      if (type != SNAPSHOT || len != SNAP || p[7] >= MISSION_COUNT || id < 1 ||
          id >= PLAYERS || get(p + 16) != (map.hash ^ missions_hash()) ||
          (n->have_snapshot && !newer(seq, n->last_snapshot)))
        continue;
      if((get(p+HEADER+ACTORS*44+8)&255)!=(uint32_t)missions[p[7]].goal_count)continue;
      if (!n->have_snapshot || game.mission != p[7] || game.round!=get(p+HEADER+ACTORS*44)) {
        game.mission=p[7];game.goal_count=missions[p[7]].goal_count;
        for(int i=0;i<game.goal_count;i++)game.objectives[i]=(Objective){missions[p[7]].goals[i].x,missions[p[7]].goals[i].z,0,0};
        mission_scene_begin();
        game.spawn_x = missions[p[7]].spawn_x;
        game.spawn_z = missions[p[7]].spawn_z;
        free_spot(&game.spawn_x, &game.spawn_z);
      }
      if (n->id < 0) {
        printf("CLIENT CONNECTED id=%d\n", id);
        fflush(stdout);
      }
      n->id = id;
      n->last_snapshot = seq;
      n->have_snapshot = true;
      n->received = now();
      unpack_snapshot(p + HEADER);
      game.tick = get(p + 20);game.time=(game.tick-game.round_tick)*STEP;
      game.mission = p[7];
      snprintf(n->status, sizeof n->status, "LAN / SPIELER %02d", id + 1);
    }
  }
  if (n->server) {
    for (int i = 1; i < PLAYERS; i++) {
      Peer *peer = &n->peers[i];
      if (!peer->used)
        continue;
      double age = now() - peer->seen;
      if (age > .3)
        game.actors[i].input =
            (Input){.yaw = game.actors[i].yaw, .pitch = game.actors[i].pitch};
      if (age > 12) {
        peer->used = 0;
        game.actors[i].active = 0;
        printf("PLAYER TIMEOUT %d\n", i);
        fflush(stdout);
      }
    }
  } else if (!n->ended && now() - n->sent > 1. / 30) {
    n->sent = now();
    uint8_t command[HEADER + 20];
    header(command, n->id < 0 ? HELLO : COMMAND, n->id < 0 ? 255 : n->id,
           ++n->seq, n->token);
    if (n->id < 0)
      command[7] = (uint8_t)n->loadout;
    if(n->id<0)put(command+20,(unsigned)n->loadout>>8);
    int size = HEADER;
    if (n->id >= 0) {
      command[7]=(uint8_t)((n->loadout>>4)&15);
      fixed(command + 24, input.yaw, 10000);
      fixed(command + 28, input.pitch, 10000);
      fixed(command + 32, input.forward, 1000);
      fixed(command + 36, input.strafe, 1000);
      put(command + 40, input.buttons);
      size += 20;
    }
    ff_udp_send(n->socket, command, (int)((size_t)size), n->remote);
    if (now() - n->received > 5) {
      n->id = -1;
      n->have_snapshot = false;
      snprintf(n->status, sizeof n->status, "KEINE ANTWORT / VERBINDE ERNEUT");
    }
  }
}
void net_tick(Net *n, float dt) {
  if (!n || !n->server)
    return;
  n->accumulator += dt;
  if (n->accumulator < .05f)
    return;
  n->accumulator = fmodf(n->accumulator, .05f);
  uint8_t p[SNAP];
  for (int i = 1; i < PLAYERS; i++) {
    Peer *peer = &n->peers[i];
    if (!peer->used)
      continue;
    header(p, SNAPSHOT, i, ++n->seq, peer->token);
    pack_snapshot(p + HEADER);
    ff_udp_send(n->socket, p, (int)(sizeof p), peer->addr);
    send_impacts(n,i);send_tracers(n,i);send_inventory(n,i);send_scene(n,i);
  }
}
int net_self_test(void) {
  uint8_t p[SNAP];
  memset(p, 0, sizeof p);
  put(p, 0xdeadbeef);
  if (get(p) != 0xdeadbeef || !newer(0, UINT32_MAX) || newer(UINT32_MAX, 0))
    return 1;
  fixed(p, -1.234f, 1000);
  if (fabsf(unfixed(p, 1000) + 1.234f) > .001f)
    return 1;
  Game before = game;
  game.ferry_position=.42f;game.ferry_target=1;game.round=7;game.round_tick=123;
  game.actors[PLAYERS].stance=LIE;game.actors[PLAYERS].water_state=WATER_SWIM;game.actors[PLAYERS].death_time=.73f;game.actors[PLAYERS].hit=.23f;game.actors[PLAYERS].face=15;
  game.actors[PLAYERS].voice=7;game.actors[PLAYERS].voice_serial=65535;
  game.actors[PLAYERS].alert_state=SEARCHING;
  game.actors[PLAYERS].speed = 1.6f;
  game.actors[PLAYERS].aiming = true;
  game.actors[PLAYERS].aim = .75f;
  game.actors[PLAYERS].stride = .43f;
  game.actors[PLAYERS].shot_anim = .2f;
  game.actors[PLAYERS + 1].speed = 0;
  pack_snapshot(p);
  memset(&game, 0, sizeof game);
  unpack_snapshot(p);
  int fail = game.round!=7 || game.round_tick!=123 || fabsf(game.ferry_position-.42f)>.0001f || game.ferry_target!=1 || game.actors[PLAYERS].stance!=LIE || game.actors[PLAYERS].water_state!=WATER_SWIM || fabsf(game.actors[PLAYERS].death_time-.73f)>.002f ||
             fabsf(game.actors[PLAYERS].hit-.23f)>.002f || game.actors[PLAYERS].face!=15 ||
             game.actors[PLAYERS].voice!=7 ||
             game.actors[PLAYERS].voice_serial!=65535 ||
             game.actors[PLAYERS].alert_state!=SEARCHING || fabsf(game.actors[PLAYERS].x - before.actors[PLAYERS].x) > .011f ||
             game.actors[PLAYERS].ammo != before.actors[PLAYERS].ammo ||
             game.actors[PLAYERS].weapon != before.actors[PLAYERS].weapon ||
             game.actors[PLAYERS].kit != before.actors[PLAYERS].kit ||
             game.actors[PLAYERS].speed < .15f ||
             game.actors[PLAYERS + 1].speed != 0 ||
             !game.actors[PLAYERS].aiming || game.actors[PLAYERS].shot_anim <= 0 ||
             fabsf(game.actors[PLAYERS].aim-.75f) > .02f ||
             fabsf(game.actors[PLAYERS].stride-.43f) > .01f;
  game = before;ferry_place(game.ferry_position);
  return fail;
}

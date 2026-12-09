#include "licenses.h"
#include "platform.h"
#include <stdio.h>
#include <string.h>

/* One document is cached; opening credits never requires a network connection. */
static const struct { const char *title, *path; } documents[] = {
  {"QUELLEN UND AENDERUNGEN", "NOTICE"},
  {"SPIELCODE / MIT", "LICENSE"},
  {"KARTENDATENBANK / ODBL 1.0", "LICENSES/ODbL-1.0.txt"},
  {"GEODATEN / CC BY 4.0", "LICENSES/CC-BY-4.0.txt"},
  {"SOLDATENSTIMMEN / CC BY 3.0", "LICENSES/CC-BY-3.0.txt"},
  {"SCHRITTGERAEUSCHE / CC0 1.0", "LICENSES/CC0-1.0.txt"},
  {"SDL / LGPL 2.1", "LICENSES/LGPL-2.1.txt"},
  {"ZLIB", "LICENSES/zlib.txt"},
  {"LUA 4.0.1", "LICENSES/Lua-4.0.txt"},
  {"LIZENZZUORDNUNG UND DATENANGEBOT", "LICENSING.md"},
  {"BIBLIOTHEKEN UND LAUFZEIT", "THIRD_PARTY.md"},
  {"AUDIOQUELLEN", "assets/audio/README.md"},
  {"GRAFIKHERKUNFT", "assets/art/PROMPTS.md"}
};
enum { COLUMNS=90, MAX_LINES=1536 };
static char lines[MAX_LINES][COLUMNS+1];
static int cached=-1, count;
int license_count(void) { return (int)(sizeof documents/sizeof documents[0]); }
const char *license_title(int document) {
  return document>=0 && document<license_count()?documents[document].title:"";
}
static void append_char(char c, int *column) {
  if(count>=MAX_LINES)return;
  if(c=='\r')return;
  if(c=='\n' || *column==COLUMNS) {
    lines[count++][*column]=0;*column=0;
    if(c=='\n' || count==MAX_LINES)return;
  }
  lines[count][(*column)++]=c=='\t'?' ':c;
}
static void load(int document) {
  if(document==cached)return;
  cached=document;count=0;
  char path[256];
  if(document<0 || document>=license_count())return;
  ff_native_path(path,sizeof path,documents[document].path);
  FILE *f=fopen(path,"rb");
  if(!f) { snprintf(lines[count++],sizeof lines[0],"DATEI FEHLT: %s",documents[document].path);return; }
  int c,column=0;
  while((c=fgetc(f))!=EOF && count<MAX_LINES) {
    if(c<128) {append_char((char)c,&column);continue;}
    /* Decode UTF-8 punctuation and German names for the game's bitmap font. */
    unsigned cp=(unsigned)c;int remaining=0;
    if((c&0xe0)==0xc0){cp=c&31;remaining=1;}
    else if((c&0xf0)==0xe0){cp=c&15;remaining=2;}
    else if((c&0xf8)==0xf0){cp=c&7;remaining=3;}
    else {append_char('?',&column);continue;}
    while(remaining--) {int next=fgetc(f);if(next==EOF || (next&0xc0)!=0x80){cp='?';break;}cp=(cp<<6)|(next&63);}
    const char *replacement=cp==0xa9?"(C)":cp==0xe4?"ae":cp==0xf6?"oe":cp==0xfc?"ue":cp==0xc4?"Ae":cp==0xd6?"Oe":cp==0xdc?"Ue":cp==0xdf?"ss":cp==0xa0?" ":cp==0x2013 || cp==0x2014?"-":cp==0x2018 || cp==0x2019?"'":cp==0x201c || cp==0x201d || cp==0x201e?"\"":cp==0x2026?"...":"?";
    while(*replacement)append_char(*replacement++,&column);
  }
  if(column && count<MAX_LINES)lines[count++][column]=0;
  if(!feof(f) && count==MAX_LINES)snprintf(lines[MAX_LINES-1],sizeof lines[0],"DOKUMENT ZU LANG / ORIGINALDATEI: %s",documents[document].path);
  fclose(f);
}
int license_lines(int document) {load(document);return count;}
const char *license_line(int document,int line) {
  load(document);return line>=0 && line<count?lines[line]:"";
}

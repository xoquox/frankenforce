#include "platform.h"
#include "video.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(FF_CLASSIC_MAC)
#include <Files.h>
#include <Processes.h>
#elif defined(_WIN32)
#include <direct.h>
#include <process.h>
#include <windows.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

void ff_native_path(char *out, size_t size, const char *path) {
#if defined(FF_CLASSIC_MAC)
  size_t offset = path[0] == ':' || strchr(path, ':') ? 0 : 1;
  if (!size)
    return;
  if (offset)
    out[0] = ':';
  size_t i = 0;
  while (path[i] && i + offset + 1 < size) {
    out[i + offset] = path[i] == '/' ? ':' : path[i];
    i++;
  }
  out[i + offset] = 0;
#else
  if (size)
    snprintf(out, size, "%s", path);
#endif
}
bool ff_config_path(char *out, size_t size) {
  const char *explicit_path = getenv("FRANKENFORCE_CONFIG");
  int n;
  if (explicit_path && *explicit_path) {
    if (strlen(explicit_path) + 2 > size)
      return false;
    ff_native_path(out, size, explicit_path);
    return true;
  }
#if defined(FF_CLASSIC_MAC)
  /* A file beside the application needs neither a Unix HOME nor directories. */
  n = snprintf(out, size, ":Frankenforce.cfg");
#elif defined(_WIN32)
  const char *base = getenv("APPDATA");
  n = base && *base ? snprintf(out, size, "%s/Frankenforce/settings.cfg", base)
                    : snprintf(out, size, "Frankenforce.cfg");
#elif defined(__APPLE__)
  const char *base = getenv("HOME");
  if (!base || !*base)
    return false;
  n = snprintf(out, size,
               "%s/Library/Application Support/Frankenforce/settings.cfg",
               base);
#else
  const char *base = getenv("XDG_CONFIG_HOME");
  if (base && *base)
    n = snprintf(out, size, "%s/frankenforce/settings.cfg", base);
  else {
    base = getenv("HOME");
    if (!base || !*base)
      return false;
    n = snprintf(out, size, "%s/.config/frankenforce/settings.cfg", base);
  }
#endif
  return n > 0 && (size_t)n < size;
}
unsigned long ff_process_id(void) {
#if defined(FF_CLASSIC_MAC)
  ProcessSerialNumber p;
  return GetCurrentProcess(&p) == noErr ? p.lowLongOfPSN : 1;
#elif defined(_WIN32)
  return (unsigned long)_getpid();
#else
  return (unsigned long)getpid();
#endif
}
bool ff_config_parents(const char *path) {
  char parent[1024];
  if (strlen(path) >= sizeof parent)
    return false;
  strcpy(parent, path);
  for (char *p = parent + 1; *p; p++) {
#if defined(FF_CLASSIC_MAC)
    bool separator = *p == ':';
#else
    bool separator = *p == '/' || *p == '\\';
#endif
    if (!separator)
      continue;
    char sep = *p;
    *p = 0;
#if defined(FF_CLASSIC_MAC)
    unsigned char hfs[256];
    size_t len = strlen(parent);
    if (len > 255)
      return false;
    hfs[0] = (unsigned char)len;
    memcpy(hfs + 1, parent, len);
    long directory;
    OSErr error = DirCreate(0, 0, hfs, &directory);
    bool ok = error == noErr || error == dupFNErr;
#elif defined(_WIN32)
    /* The drive prefix is not a directory to create. */
    bool ok = (p == parent + 2 && parent[1] == ':') || _mkdir(parent) == 0 ||
              errno == EEXIST;
#else
    bool ok = mkdir(parent, 0700) == 0 || errno == EEXIST;
#endif
    *p = sep;
    if (!ok)
      return false;
  }
  return true;
}
bool ff_replace_file(const char *source, const char *destination) {
#if defined(_WIN32)
  return MoveFileExA(source, destination,
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#elif defined(FF_CLASSIC_MAC)
  /* Keep the previous settings if a rename fails. */
  char backup[1100];
  if (snprintf(backup, sizeof backup, "%s.bak", destination) >=
      (int)sizeof backup)
    return false;
  remove(backup);
  bool existed = rename(destination, backup) == 0;
  if (rename(source, destination) == 0) {
    if (existed)
      remove(backup);
    return true;
  }
  if (existed)
    rename(backup, destination);
  return false;
#else
  return rename(source, destination) == 0;
#endif
}
uint32_t ff_session_token(void) {
  uint32_t token = 0;
#if !defined(_WIN32) && !defined(FF_CLASSIC_MAC)
  FILE *f = fopen("/dev/urandom", "rb");
  if (f) {
    if (fread(&token, sizeof token, 1, f) != 1)
      token = 0;
    fclose(f);
  }
#endif
  /* Connection discriminator, not a cryptographic authentication credential. */
  if (!token)
    token = (uint32_t)ff_perf_counter() ^ (uint32_t)ff_process_id() ^
            (uint32_t)(uintptr_t)&token;
  return token ? token : 1;
}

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

#if defined(FF_X11) || defined(_WIN32)
#include <SDL_syswm.h>
#endif
int ff_desktop_fullscreen(bool enabled) {
#if defined(_WIN32)
  SDL_SysWMinfo info;memset(&info,0,sizeof info);SDL_VERSION(&info.version);
  if(SDL_GetWMInfo(&info)<=0)return -1;
  static RECT saved;static LONG style,extended;static bool active;
  HWND window=info.window;
  if(enabled && !active) {
    MONITORINFO monitor;memset(&monitor,0,sizeof monitor);monitor.cbSize=sizeof monitor;
    if(!GetMonitorInfo(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&monitor) || !GetWindowRect(window,&saved))return -1;
    style=GetWindowLong(window,GWL_STYLE);extended=GetWindowLong(window,GWL_EXSTYLE);
    SetWindowLong(window,GWL_STYLE,style&~(WS_CAPTION|WS_THICKFRAME));
    SetWindowLong(window,GWL_EXSTYLE,extended&~(WS_EX_CLIENTEDGE|WS_EX_WINDOWEDGE));
    SetWindowPos(window,NULL,monitor.rcMonitor.left,monitor.rcMonitor.top,
      monitor.rcMonitor.right-monitor.rcMonitor.left,monitor.rcMonitor.bottom-monitor.rcMonitor.top,SWP_NOZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED);
    active=true;
  } else if(!enabled && active) {
    SetWindowLong(window,GWL_STYLE,style);SetWindowLong(window,GWL_EXSTYLE,extended);
    SetWindowPos(window,NULL,saved.left,saved.top,saved.right-saved.left,saved.bottom-saved.top,SWP_NOZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED);active=false;
  }
  return 0;
#elif defined(FF_X11) && defined(SDL_VIDEO_DRIVER_X11)
  SDL_SysWMinfo info;memset(&info,0,sizeof info);SDL_VERSION(&info.version);
  if(SDL_GetWMInfo(&info)<=0 || info.subsystem!=SDL_SYSWM_X11)return -1;
  Display *display=info.info.x11.display;Window root=DefaultRootWindow(display);
  info.info.x11.lock_func();
  Atom state=XInternAtom(display,"_NET_WM_STATE",False),fullscreen=XInternAtom(display,"_NET_WM_STATE_FULLSCREEN",False);
  Atom supported=XInternAtom(display,"_NET_SUPPORTED",False),type;int format;unsigned long count,left;unsigned char *data=NULL;bool found=false;
  if(XGetWindowProperty(display,root,supported,0,4096,False,XA_ATOM,&type,&format,&count,&left,&data)==Success && type==XA_ATOM && format==32)
    for(unsigned long i=0;i<count;i++)if(((Atom *)data)[i]==fullscreen)found=true;
  if(data)XFree(data);
  if(!found){info.info.x11.unlock_func();SDL_SetError("Window manager does not support desktop fullscreen");return -1;}
  XEvent event;memset(&event,0,sizeof event);event.type=ClientMessage;
  event.xclient.window=info.info.x11.wmwindow?info.info.x11.wmwindow:info.info.x11.window;
  event.xclient.message_type=state;event.xclient.format=32;event.xclient.data.l[0]=enabled?1:0;
  event.xclient.data.l[1]=(long)fullscreen;event.xclient.data.l[3]=1;
  int result=XSendEvent(display,root,False,SubstructureRedirectMask|SubstructureNotifyMask,&event);
  XFlush(display);info.info.x11.unlock_func();return result?0:-1;
#else
  (void)enabled;SDL_SetError("Desktop fullscreen is unavailable on this video backend");return -1;
#endif
}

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

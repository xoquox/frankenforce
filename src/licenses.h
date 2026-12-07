#ifndef FF_LICENSES_H
#define FF_LICENSES_H
int license_count(void);
const char *license_title(int document);
int license_lines(int document);
const char *license_line(int document, int line);
#endif

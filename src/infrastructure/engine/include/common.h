#ifndef _COMMON_H_INCLUDED
#define _COMMON_H_INCLUDED
#include <sys/_types/_size_t.h>

typedef unsigned UINT;

int common_string_setter(void *self, char *dest, const char *src, size_t size);
#endif

#include "common.h"
#include <stdio.h>
#include <string.h>

int common_string_setter(void *self, char *dest, const char *src, size_t size) {
  /*#region*/
  if (!self || !dest)
    return 1;
  if (!src){
    memset(dest, 0, size);
    return 0;
  }
  snprintf(dest, size, "%s", src);
  return 0;
  /*#endregion*/
}

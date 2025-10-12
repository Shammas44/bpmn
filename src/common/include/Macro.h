#ifndef MACRO_H
#define MACRO_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DOUBLE_TO_STRING(value, size)                                          \
  ({                                                                           \
    char *buffer = malloc(size);                                               \
    sprintf(buffer, "%.10f", value);                                           \
    buffer;                                                                    \
  })

#define INT_TO_STRING(value, size)                                             \
  ({                                                                           \
    char *buffer = malloc(size);                                               \
    sprintf(buffer, "%d", value);                                              \
    buffer;                                                                    \
  })

#define TIME_T_TO_STRING(value, size)                                          \
  ({                                                                           \
    char *buffer = malloc(size);                                               \
    if (buffer != NULL) {                                                      \
      struct tm *time_info = localtime(&value);                                \
      strftime(buffer, size, "%Y-%m-%d %H:%M:%S", time_info);                  \
    }                                                                          \
    buffer;                                                                    \
  })

#define TIME_T_TO_TIMESTAMP(value, size)                                       \
  ({                                                                           \
    char *buffer = malloc(size);                                               \
    sprintf(buffer, "%ld", value);                                             \
    buffer;                                                                    \
  })

#endif

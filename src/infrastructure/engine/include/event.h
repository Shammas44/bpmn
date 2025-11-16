#ifndef _EVENT_H_INCLUDED
#define _EVENT_H_INCLUDED
#include "proins.h"
#include <time.h>

typedef enum {
  Event_mode_default,
  Event_mode_silent,
} Event_mode;

typedef enum {
  Event_code_null = 0,
  Event_code_error = 1,
  Event_code_success = 2,
  Event_code_warning = 3,
  Event_code_info = 4,
} Event_code;

extern Event_mode event_mode;

int event_log(Event_code p, const char *f, int l, const char *format, ...);

typedef struct {
  time_t timestamp;
  int code;
  const char *message;
  const char *file;
  int line;
} Event;

void event_reset(void);
Event event_get_last_log(void);

// Helper macro to wrap the function call, inserting __FILE__ and __LINE__
// (The `##__VA_ARGS__` handles the case where no variable arguments are passed)
#define EVENT_LOG_HELPER(code, format, ...)                                    \
  event_log(code, __FILE__, __LINE__, format, ##__VA_ARGS__)

// Specific macros for ease of use
// They take the format string and optional variadic arguments
#define EVENT_ERROR(format, ...)                                               \
  EVENT_LOG_HELPER(Event_code_error, format, ##__VA_ARGS__)
#define EVENT_WARNING(format, ...)                                             \
  EVENT_LOG_HELPER(Event_code_warning, format, ##__VA_ARGS__)
#define EVENT_INFO(format, ...)                                                \
  EVENT_LOG_HELPER(Event_code_info, format, ##__VA_ARGS__)
#define EVENT_SUCCESS(format, ...)                                             \
  EVENT_LOG_HELPER(Event_code_success, format, ##__VA_ARGS__)

/* --- EXAMPLE USAGE ---
void example_function(int count) {
    EVENT_INFO("Starting processing, item count: %d", count);

    if (count == 0) {
        EVENT_ERROR("Critical failure: Count cannot be zero.");
        return;
    }

    if (count > 100) {
        EVENT_WARNING("High volume detected (%d). Performance may degrade.",
count); } else { EVENT_SUCCESS("Processing complete for %d items.", count);
    }
}
*/
#endif

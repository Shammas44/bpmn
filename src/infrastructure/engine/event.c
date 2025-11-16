#include "event.h"
#include "proins.h"
#include <stdarg.h>
#include <stdio.h>
#include <time.h>

#define LOG_MSG_MAX_LEN 512

static char *colors[] = {
    "\x1b[30m", "\x1b[31m", "\x1b[32m", "\x1b[33m", "\x1b[34m",
    "\x1b[35m", "\x1b[36m", "\x1b[37m", "\x1b[0m",
};

typedef enum {
  Black,
  Red,
  Green,
  Yellow,
  Blue,
  Magenta,
  Cyan,
  White,
  Reset,
} Keys;

// Background Color:
// \x1b[40m - Black
// \x1b[42m - Green
// \x1b[43m - Yellow
// \x1b[44m - Blue
// \x1b[45m - Magenta
// \x1b[46m - Cyan
// \x1b[47m - White

// Text Attributes:
// \x1b[1m - Bold
// \x1b[4m - Underline
// \x1b[5m - Blink
// \x1b[7m - Invert colors (swap foreground and background)

static char *_$timestamp_to_string(time_t timestamp);

#define KEY(index)                                                             \
  ({                                                                           \
    char *_key = colors[index];                                                \
    _key;                                                                      \
  })

char *filename = "log.txt";
static Event log = (Event){
    .timestamp = 0, .message = "No error", .code = 0, .file = 0, .line = 0};
Event_mode event_mode = Event_mode_default;

void LOG_runtimeLogger_reset(void) {
  log = (Event){
      .timestamp = 0, .message = "no log...", .code = 0, .file = 0, .line = 0};
}

Event event_get_last_log(void) { return log; }

/**
 * @brief Logs an event with a variadic, printf-style message.
 * * @param p The event code.
 * @param f The file where the event occurred.
 * @param l The line number where the event occurred.
 * @param format The format string (like printf).
 * @param ... Variable arguments for the format string.
 * @return int The event code.
 */
int event_log(Event_code p, const char *f, int l, const char *format, ...) {
  time_t t;
  time(&t);

  // --- Message Buffers ---
  // This buffer holds the formatted user message (e.g., "User %s logged in").
  static char message_buffer[LOG_MSG_MAX_LEN + 128];

  // --- 1. Format the Variadic Message ---
  va_list args;
  va_start(args, format);
  // Vsnprintf safely writes the formatted string to message_buffer, preventing
  // overflow.
  vsnprintf(message_buffer, sizeof(message_buffer), format, args);
  va_end(args);

  // --- 2. Assemble Final Log Line ---
  char *start = KEY(p);
  char *end = KEY(Reset);
  char *date = _$timestamp_to_string(t);

  // --- 3. Output to Console ---
  if (event_mode == Event_mode_default) {
    printf("[%s%s%s] %s%s%s\n", KEY(Magenta), date, KEY(Reset), start,
           message_buffer, end);
  }

  // --- 4. Update Global Log Struct ---
  // WARNING: This assumes 'log.message' is a transient pointer or that
  // 'message_buffer' remains valid long enough for use. For persistence,
  // 'message_buffer' should be strdup'd.
  log = (Event){.timestamp = t,
                .message = message_buffer,
                .code = p,
                .file = f,
                .line = l};

  // --- 5. Write to File ---
  FILE *file = fopen(filename, "a");
  if (file == NULL) {
    perror("Failed to open log file");
    return p;
  }
  fprintf(file, "[%s] %s\n", date, message_buffer);
  fclose(file);

  return p;
}

static char *_$timestamp_to_string(time_t timestamp) {
  struct tm *local_time;
  static char str[20]; // "YYYY-MM-DD HH:MM:SS" + '\0'
  local_time = localtime(&timestamp);
  // Format it as: "YYYY-MM-DD HH:MM:SS"
  strftime(str, sizeof(str), "%H:%M:%S", local_time);
  return str;
}

#ifndef _ROUTING_H_INCLUDED
#define _ROUTING_H_INCLUDED
#include <microhttpd.h>
#include <json/json.h>
#include "records.h"
#include <stdbool.h>

#define MAX_PARAMS 5
#define MAX_SEGMENT_LEN 64

typedef struct {
  char name[MAX_SEGMENT_LEN];
  char value[MAX_SEGMENT_LEN];
} PathParam;

typedef struct {
  PathParam params[MAX_PARAMS];
  int count;
} PathParams;

// Structure used to maintain state across multiple handler calls (especially
// for POST body)
typedef struct {
  char *data; // Dynamically allocated buffer for the request body
  size_t size;
  JSON_Map *query_params;
} ConnectionInfo;

bool routing_match_route_pattern(const char *url_path,
                                 const char *route_pattern,
                                 PathParams *extracted_params);

typedef enum MHD_Result (*RouteHandler)(struct MHD_Connection *conn,
                                        PathParams *params, ConnectionInfo* info);
typedef struct {
  const char *method;
  const char *pattern;
  RouteHandler handler;
} Route;

char *routing_get_path_from_url(const char *url);

enum MHD_Result routing_queue_api_response(struct MHD_Connection *connection,
                                           const char *content,
                                           unsigned int status_code);

enum MHD_Result routing_queue_error_response(struct MHD_Connection *connection,
                                             const char *message,
                                             unsigned int status_code);


enum MHD_Result routing_handle_records(void *connection, Records *records,
                                      bool is_array);


extern Route routing_table[];
extern const int NUM_ROUTES;
#endif

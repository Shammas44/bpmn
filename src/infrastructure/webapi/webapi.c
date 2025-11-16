#include "event.h"
#include "routing.h"
#include <curl/curl.h>
#include <microhttpd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PORT 8080

static enum MHD_Result query_iterator_callback(void *cls,
                                               enum MHD_ValueKind kind,
                                               const char *key,
                                               const char *value) {
  /*#region*/
  (void)(kind);
  ConnectionInfo *info = (ConnectionInfo *)cls;

  if (!info || !info->query_params)
    return MHD_YES;
  JSON_MAP_PUSH(info->query_params, .key = (char *)key, .value = strdup(value),
                .type = JSON_t_string);
  return MHD_YES;
  /*#endregion*/
}

/* * Callback executed by MHD_OPTION_NOTIFY_COMPLETED.
 * Used to free the dynamically allocated memory for the request body and the
 * info struct itself.
 */
static void free_connection_info(void *cls, struct MHD_Connection *connection,
                                 void **req_cls,
                                 enum MHD_RequestTerminationCode toe) {
  /*#region*/
  (void)cls;
  (void)connection;
  (void)toe;

  // Check if the connection context was allocated
  ConnectionInfo *info = (ConnectionInfo *)*req_cls;
  if (info != NULL) {
    // Free the request body data
    if (info->data != NULL) {
      free(info->data);
    }

    if (info->query_params != NULL) {
      info->query_params->destructor(info->query_params);
    }
    // Free the connection info structure
    free(info);
    *req_cls = NULL;
  }
  /*#endregion*/
}

static enum MHD_Result
answer_to_connection(void *cls, struct MHD_Connection *connection,
                     const char *url, const char *method, const char *version,
                     const char *upload_data, size_t *upload_data_size,
                     void **req_cls // Using the parameter name you provided
) {
  /*#region*/
  (void)cls;
  (void)version;
  (void)upload_data;
  (void)upload_data_size;
  (void)req_cls;

  // --- State Initialization (First Call) ---
  if (*req_cls == NULL) {
    // First call for this connection: initialize state
    ConnectionInfo *info = (ConnectionInfo *)calloc(1, sizeof(ConnectionInfo));
    if (info == NULL) {
      fprintf(stderr, "Controller: Failed to allocate connection info.\n");
      return MHD_NO; // Reject connection
    }
    info->query_params = JSON_map_constructor(5);
    *req_cls = (void *)info;
    return MHD_YES; // Continue processing
  }

  ConnectionInfo *info = (ConnectionInfo *)*req_cls;

  if (upload_data != NULL && *upload_data_size > 0) {
    // This is a data chunk from a POST request
    size_t new_size = info->size + *upload_data_size;

    // Reallocate buffer to fit old data + new chunk + null terminator
    char *ptr = (char *)realloc(info->data, new_size + 1);
    if (ptr == NULL) {
      fprintf(stderr,
              "Controller: Failed to reallocate memory for POST body.\n");
      return MHD_NO;
    }

    // Append the new chunk and update state
    info->data = ptr;
    memcpy(&(info->data[info->size]), upload_data, *upload_data_size);
    info->size = new_size;
    info->data[info->size] = '\0'; // Null-terminate

    *upload_data_size = 0; // Tell Libmicrohttpd we consumed the data
    return MHD_YES;        // Continue processing
  }

  char full_url[100] = {0};
  strcat(full_url, "http://localhost");
  strcat(full_url, url);
  char *parsed_path = routing_get_path_from_url(full_url);

  if (!parsed_path) {
    return routing_queue_api_response(connection,
                                      "{\"error\": \"Internal Path Error\"}",
                                      MHD_HTTP_INTERNAL_SERVER_ERROR);
  }

  // --- STEP 2: Iterate through the routing table ---
  enum MHD_Result result;
  for (int i = 0; i < NUM_ROUTES; i++) {

    if (strcmp(method, routing_table[i].method) != 0) {
      continue;
    }
    PathParams params = {0};
    // Match the PATH component from libcurl against the pattern
    if (routing_match_route_pattern(parsed_path, routing_table[i].pattern,
                                    &params)) {
      // Found a match! Dispatch.
      if (routing_table[i].handler) {

        EVENT_INFO("✉️ %s %s", routing_table[i].method,
                   routing_table[i].pattern);

        // Extract query parameters
        MHD_get_connection_values(connection, MHD_GET_ARGUMENT_KIND,
                                  query_iterator_callback, info);

        result = routing_table[i].handler(connection, &params, info);
      } else {
        result = routing_queue_api_response(connection,
                                            "{\"error\": \"Not Implemented\"}",
                                            MHD_HTTP_NOT_IMPLEMENTED);
      }
      goto cleanup; // Exit the function cleanly
    }
  }

  // If the loop finishes without a match
  result = routing_queue_api_response(connection, "{\"error\": \"Not Found\"}",
                                      MHD_HTTP_NOT_FOUND);

cleanup:
  // --- STEP 3: Cleanup the memory allocated by get_path_from_url ---
  //
  if (info)
    free_connection_info(cls, connection, req_cls,
                         MHD_REQUEST_TERMINATED_COMPLETED_OK);

  free(parsed_path);
  return result;
  /*#endregion*/
}

int webapi_start(void) {
  /*#region*/
  struct MHD_Daemon *daemon;

  // Correct MHD_start_daemon call structure
  daemon = MHD_start_daemon(
      MHD_USE_INTERNAL_POLLING_THREAD, // 1. flags
      PORT,                            // 2. port
      NULL, NULL, // 3. apc, 4. apc_cls (Accept Policy Callback, none used)
      &answer_to_connection, // 5. dh (Default Handler Callback)
      NULL,                  // 6. dh_cls (Closure for handler, none used)
      MHD_OPTION_END         // 7. Variadic argument list terminator
  );

  if (NULL == daemon) {
    fprintf(stderr, "Error starting Libmicrohttpd daemon.\n");
    return 1;
  }

  printf("Simple REST API running on http://127.0.0.1:%d\n", PORT);
  printf("Press enter to quit...\n");

  // Block until the user presses Enter (keeps the daemon running)
  (void)getchar();

  // Stop the HTTP daemon
  MHD_stop_daemon(daemon);
  printf("Server stopped.\n");

  return 0;
  /*#endregion*/
}

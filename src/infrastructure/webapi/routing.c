#include "routing.h"
#include "controllers.h"
#include "records.h"
#include <curl/curl.h>
#include <microhttpd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  const char *content;
  unsigned int status_code;
} api_response;

static void init_path_params(PathParams *p) { p->count = 0; }

// Route table definition
Route routing_table[] = {
    // TOKEN
    {"GET", "/token", token_controller_retrieve_all},
    {"GET", "/token/:id", token_controller_retrieve_single},
    // PROCESS
    {"GET", "/process", process_controller_retrieve_all},
    {"GET", "/process/:id", process_controller_retrieve_single},
    {"POST", "/process", process_controller_create},
    {"DELETE", "/process/:id", process_controller_delete},
    {"GET", "/process/:id/next", process_controller_next},
    // DEFINITION
    {"POST", "/definition", definition_controller_create},
    {"GET", "/definition", definition_controller_retrieve_all},
    {"GET", "/definition/:id", definition_controller_retrieve_single},
    {"DELETE", "/definition/:id", definition_controller_delete},
    {"PUT", "/definition/:id", definition_controller_update},
    // VERSIONS
    {"POST", "/version", version_controller_create},
    {"GET", "/version", version_controller_retrieve_all},
    {"GET", "/version/:id", version_controller_retrieve_single},
    {"DELETE", "/version/:id", version_controller_delete},
    {"PUT", "/version/:id", version_controller_update},
};

const int NUM_ROUTES = sizeof(routing_table) / sizeof(Route);

/*
 * Uses CURLU to safely extract the path part of a URL (e.g., "/users/123").
 * The returned string must be freed by the caller using free().
 */
char *routing_get_path_from_url(const char *url) {
  /*#region*/
  CURLUcode uc;
  char *path = NULL;
  char *query = NULL;

  CURLU *url_handle = curl_url();
  if (!url_handle) {
    return NULL;
  }

  uc = curl_url_set(url_handle, CURLUPART_URL, url, CURLU_GUESS_SCHEME);
  if (uc != CURLUE_OK) {
    curl_url_cleanup(url_handle);
    return NULL;
  }

  // Extract PATH
  uc = curl_url_get(url_handle, CURLUPART_PATH, &path, 0);
  if (uc != CURLUE_OK) {
    curl_url_cleanup(url_handle);
    return NULL;
  }

  // Extract QUERY (optional)
  uc = curl_url_get(url_handle, CURLUPART_QUERY, &query, 0);
  if (uc == CURLUE_OK && query != NULL) {
    free(query);
  }

  curl_url_cleanup(url_handle);
  return path; // Caller must free(path)
  /*#endregion*/
}

bool routing_match_route_pattern(const char *url_path,
                                 const char *route_pattern,
                                 PathParams *extracted_params) {
  /*#region*/
  // ... (Implementation remains the same: tokenizing url_path and
  // route_pattern) ... Note: Ensure to use strtok_r() and make mutable copies
  // of the paths.

  char url_copy[256], pattern_copy[256];
  strncpy(url_copy, url_path, sizeof(url_copy) - 1);
  strncpy(pattern_copy, route_pattern, sizeof(pattern_copy) - 1);
  url_copy[sizeof(url_copy) - 1] = '\0';
  pattern_copy[sizeof(pattern_copy) - 1] = '\0';

  init_path_params(extracted_params);

  char *url_token, *pattern_token;
  char *url_saveptr, *pattern_saveptr;

  // Get the first token (skips the initial '/')
  url_token = strtok_r(url_copy, "/", &url_saveptr);
  pattern_token = strtok_r(pattern_copy, "/", &pattern_saveptr);

  while (url_token != NULL || pattern_token != NULL) {
    if (url_token == NULL || pattern_token == NULL) {
      return false; // Mismatch in segment count
    }

    // Check for a Path Parameter (e.g., ":id")
    if (pattern_token[0] == ':') {
      if (extracted_params->count >= MAX_PARAMS) {
        fprintf(stderr, "Error: Exceeded max path parameters.\n");
        return false;
      }

      // Extract parameter name (skip ':') and value
      strncpy(extracted_params->params[extracted_params->count].name,
              pattern_token + 1, MAX_SEGMENT_LEN - 1);

      strncpy(extracted_params->params[extracted_params->count].value,
              url_token, MAX_SEGMENT_LEN - 1);

      extracted_params->count++;

    }
    // Check for a Static Segment Match
    else if (strcmp(url_token, pattern_token) != 0) {
      return false; // Static segments don't match
    }

    // Move to the next segments
    url_token = strtok_r(NULL, "/", &url_saveptr);
    pattern_token = strtok_r(NULL, "/", &pattern_saveptr);
  }

  return true; // Paths match
  /*#endregion*/
}

enum MHD_Result routing_queue_api_response(struct MHD_Connection *connection,
                                           const char *content,
                                           unsigned int status_code) {
  /*#region*/
  struct MHD_Response *response = MHD_create_response_from_buffer(
      strlen(content), (void *)content, MHD_RESPMEM_MUST_COPY);
  if (NULL == response)
    return MHD_NO;
  MHD_add_response_header(response, "Content-Type", "application/json");
  enum MHD_Result ret = MHD_queue_response(connection, status_code, response);
  MHD_destroy_response(response);
  return ret;
  /*#endregion*/
}

enum MHD_Result routing_queue_error_response(struct MHD_Connection *connection,
                                             const char *message,
                                             unsigned int status_code) {
  /*#region*/
  if (!connection || !message) {
    return MHD_NO;
  }

  // Allocate a small buffer for JSON error payload
  char buffer[512];
  int written =
      snprintf(buffer, sizeof(buffer), "{ \"error\": \"%s\" }", message);

  // Safety: Ensure it’s null-terminated and valid JSON
  if (written < 0 || written >= (int)sizeof(buffer)) {
    // Fallback message in case of truncation or snprintf error
    const char *fallback = "{ \"error\": \"Internal error\" }";
    struct MHD_Response *response = MHD_create_response_from_buffer(
        strlen(fallback), (void *)fallback, MHD_RESPMEM_PERSISTENT);
    if (!response)
      return MHD_NO;

    MHD_add_response_header(response, "Content-Type", "application/json");
    enum MHD_Result ret = MHD_queue_response(
        connection, MHD_HTTP_INTERNAL_SERVER_ERROR, response);
    MHD_destroy_response(response);
    return ret;
  }

  struct MHD_Response *response = MHD_create_response_from_buffer(
      strlen(buffer), (void *)buffer, MHD_RESPMEM_MUST_COPY);
  if (!response)
    return MHD_NO;

  MHD_add_response_header(response, "Content-Type", "application/json");

  enum MHD_Result ret = MHD_queue_response(connection, status_code, response);
  MHD_destroy_response(response);

  return ret;
  /*#endregion*/
}

enum MHD_Result routing_handle_records(void *connection, Records *records,
                                       bool is_array) {
  /*#region*/
  enum MHD_Result result = MHD_NO; // default failure
  char *response_buffer = NULL;

  if (records_get_status(records) == RECORDS_KO) {
    records_free(records);
    return routing_queue_error_response(connection,
                                        "Failed to perform task",
                                        MHD_HTTP_INTERNAL_SERVER_ERROR);
  }
  char *json = NULL;
  JSON_Array *array = records_get_value(records);
  if (is_array) {
    json = array->to_json(array);
  } else {
    if (array->length(array) == 0) {
      records_free(records);
      return routing_queue_error_response(connection, "Ressource not found",
                                          MHD_HTTP_NOT_FOUND);
    } else {
      JSON_Map *map = array->get(array, 0).value;
      json = map->to_json(map);
    }
  }
  if (!json) {
    records_free(records);
    return routing_queue_error_response(connection, "Failed to serialize JSON",
                                        MHD_HTTP_INTERNAL_SERVER_ERROR);
  }

  int json_len = strlen(json);

  response_buffer = is_array ? malloc(json_len + 20) : malloc(json_len + 1);
  if (!response_buffer) {
    records_free(records);
    free(json);
    return routing_queue_error_response(connection, "Memory allocation failed",
                                        MHD_HTTP_INTERNAL_SERVER_ERROR);
  }

  is_array ? snprintf(response_buffer, json_len + 20, "{\"data\": %s}", json)
           : snprintf(response_buffer, json_len + 1, "%s", json);
  result = routing_queue_api_response(connection, response_buffer, MHD_HTTP_OK);

  // Cleanup
  records_free(records);
  free(json);
  free(response_buffer);
  return result;
  /*#endregion*/
}

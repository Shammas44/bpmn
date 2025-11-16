#include "version.controller.h"
#include "db.h"
#include "verrepo.h"
#include <json/json.h>
#include <libpq-fe.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern PGconn *g_conn;

/**
 * POST /version
 * body: {
 *  name: string,
 *  definition_id: string
 *  content: string
 * }
 */
enum MHD_Result version_controller_create(struct MHD_Connection *connection,
                                          PathParams *params,
                                          ConnectionInfo *info) {
  /*#region*/
  (void)(params);

  if (!info || !info->data) {
    return routing_queue_error_response(connection, "Invalid request payload",
                                        MHD_HTTP_BAD_REQUEST);
  }

  JSON_Item parse_result = JSON_parse(info->data);
  JSON_Map *payload = parse_result.value;

  if (!payload) {
    return routing_queue_error_response(connection, "Malformed JSON",
                                        MHD_HTTP_BAD_REQUEST);
  }

  // Extract required fields safely
  JSON_Item name = payload->get(payload, "name");
  JSON_Item definition = payload->get(payload, "definition_id");
  JSON_Item content = payload->get(payload, "content");

  // Validate required fields
  if (!name.value || !definition.value || !content.value) {
    payload->destructor(payload);
    return routing_queue_error_response(connection, "Missing required fields",
                                        MHD_HTTP_BAD_REQUEST);
  }

  JSON_Map *param = JSON_map_constructor(3);
  JSON_MAP_PUSH(param, .key = "name", .value = strdup(name.value),
                .type = JSON_t_string);
  JSON_MAP_PUSH(param, .key = "definition_id",
                .value = strdup(definition.value), .type = JSON_t_string);
  JSON_MAP_PUSH(param, .key = "content", .value = strdup(content.value),
                .type = JSON_t_string);

  Records *records =
      db_handle_request(g_conn, verrepo_keys, verrepo_add, param);
  param->destructor(param);
  payload->destructor(payload);
  return routing_handle_records(connection, records, MAP);
  /*#endregion*/
}

/**
 * GET /version
 */
enum MHD_Result
version_controller_retrieve_all(struct MHD_Connection *connection,
                                PathParams *params, ConnectionInfo *info) {
  /*#region*/
  (void)(info);
  (void)(params);

  Records *records =
      db_handle_request(g_conn, verrepo_keys, verrepo_get_all, NULL);
  return routing_handle_records(connection, records, ARRAY);
  /*#endregion*/
}

/**
 * GET /version/:id
 */
enum MHD_Result
version_controller_retrieve_single(struct MHD_Connection *connection,
                                   PathParams *params, ConnectionInfo *info) {
  /*#region*/
  (void)(info);
  const char *id = NULL;

  for (int i = 0; i < params->count; i++) {
    if (strcmp(params->params[i].name, "id") == 0) {
      id = params->params[i].value;
      break;
    }
  }

  JSON_Map *param = JSON_map_constructor(1);
  JSON_MAP_PUSH(param, .key = "id", .value = strdup(id), .type = JSON_t_string);

  Records *records =
      db_handle_request(g_conn, verrepo_keys, verrepo_get, param);
  return routing_handle_records(connection, records, MAP);
  /*#endregion*/
}

/**
 * DELETE /version/:id
 */
enum MHD_Result version_controller_delete(struct MHD_Connection *connection,
                                          PathParams *params,
                                          ConnectionInfo *info) {
  /*#region*/
  (void)(info);
  const char *id = NULL;

  for (int i = 0; i < params->count; i++) {
    if (strcmp(params->params[i].name, "id") == 0) {
      id = params->params[i].value;
      break;
    }
  }

  JSON_Map *param = JSON_map_constructor(1);
  JSON_MAP_PUSH(param, .key = "id", .value = strdup(id), .type = JSON_t_string);

  Records *records =
      db_handle_request(g_conn, verrepo_keys, verrepo_delete, param);
  return routing_handle_records(connection, records, MAP);
  /*#endregion*/
}

/**
 * PUT /version/:id
 * body: {
 *  name: string,
 *  definition_id: string,
 *  content: string,
 * }
 */
enum MHD_Result version_controller_update(struct MHD_Connection *connection,
                                          PathParams *params,
                                          ConnectionInfo *info) {
  /*#region*/
  (void)(info);
  JSON_Item parse_result = JSON_parse(info->data);
  JSON_Map *payload = parse_result.value;
  char *id = NULL;

  for (int i = 0; i < params->count; i++) {
    if (strcmp(params->params[i].name, "id") == 0) {
      id = params->params[i].value;
      break;
    }
  }

  if (!info || !info->data) {
    return routing_queue_error_response(connection, "Invalid request payload",
                                        MHD_HTTP_BAD_REQUEST);
  }

  if (!payload) {
    return routing_queue_error_response(connection, "Malformed JSON",
                                        MHD_HTTP_BAD_REQUEST);
  }

  // Extract required fields safely
  JSON_Item name = payload->get(payload, "name");
  JSON_Item definition = payload->get(payload, "definition_id");
  JSON_Item content = payload->get(payload, "content");

  // Validate required fields
  if (!name.value || !definition.value || !content.value) {
    payload->destructor(payload);
    return routing_queue_error_response(connection, "Missing required fields",
                                        MHD_HTTP_BAD_REQUEST);
  }

  JSON_Map *param = JSON_map_constructor(4);
  JSON_MAP_PUSH(param, .key = "id", .value = strdup(id), .type = JSON_t_string);
  JSON_MAP_PUSH(param, .key = "name", .value = strdup(name.value),
                .type = JSON_t_string);
  JSON_MAP_PUSH(param, .key = "definition_id",
                .value = strdup(definition.value), .type = JSON_t_string);
  JSON_MAP_PUSH(param, .key = "content", .value = strdup(content.value),
                .type = JSON_t_string);

  Records *records =
      db_handle_request(g_conn, verrepo_keys, verrepo_update, param);
  param->destructor(param);
  payload->destructor(payload);
  return routing_handle_records(connection, records, MAP);
  /*#endregion*/
}

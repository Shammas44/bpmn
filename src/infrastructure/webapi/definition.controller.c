#include "definition.controller.h"
#include "db.h"
#include "defrepo.h"
#include <json/json.h>
#include <libpq-fe.h>
#include <memd/memd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern PGconn *g_conn;
/**
 * POST /definition
 * body: {
 *  content: string,
 *  name: string,
 *  description: string,
 *  status: string,
 * }
 */
enum MHD_Result definition_controller_create(struct MHD_Connection *connection,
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
  JSON_Item description = payload->get(payload, "description");
  JSON_Item status = payload->get(payload, "status");

  // Validate required fields
  if (!name.value || !status.value) {
    payload->destructor(payload);
    return routing_queue_error_response(connection, "Missing required fields",
                                        MHD_HTTP_BAD_REQUEST);
  }

  JSON_Map *param = JSON_map_constructor(4);
  JSON_MAP_PUSH(param, .key = "name", .value = strdup(name.value),
                .type = JSON_t_string);
  JSON_MAP_PUSH(param, .key = "description", .value = strdup(description.value),
                .type = JSON_t_string);
  JSON_MAP_PUSH(param, .key = "status", .value = strdup(status.value),
                .type = JSON_t_string);

  Records *records =
      db_handle_request(g_conn, defrepo_keys, defrepo_add, param);
  param->destructor(param);
  payload->destructor(payload);
  return routing_handle_records(connection, records, MAP);
  /*#endregion*/
}

/**
 * GET /definition
 */
enum MHD_Result
definition_controller_retrieve_all(struct MHD_Connection *connection,
                                   PathParams *params, ConnectionInfo *info) {
  /*#region*/
  (void)(info);
  (void)(params);
  Records *records =
      db_handle_request(g_conn, defrepo_keys, defrepo_get_all, NULL);
  return routing_handle_records(connection, records, ARRAY);
  /*#endregion*/
}

/**
 * GET /definition/:id
 */
enum MHD_Result
definition_controller_retrieve_single(struct MHD_Connection *connection,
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
      db_handle_request(g_conn, defrepo_keys, defrepo_get, param);
  return routing_handle_records(connection, records, MAP);
  /*#endregion*/
}

/**
 * DELETE /definition/:id
 */
enum MHD_Result definition_controller_delete(struct MHD_Connection *connection,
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
      db_handle_request(g_conn, defrepo_keys, defrepo_delete, param);
  return routing_handle_records(connection, records, MAP);
  /*#endregion*/
}

/**
 * PUT /definition/:id
 * body: {
 *  name: string,
 *  description: string,
 *  status: string,
 * }
 */
enum MHD_Result definition_controller_update(struct MHD_Connection *connection,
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
  JSON_Item description = payload->get(payload, "description");
  JSON_Item status = payload->get(payload, "status");

  // Validate required fields
  if (!name.value || !status.value) {
    payload->destructor(payload);
    return routing_queue_error_response(connection, "Missing required fields",
                                        MHD_HTTP_BAD_REQUEST);
  }

  // Add to repo
  JSON_Map *param = JSON_map_constructor(4);
  JSON_MAP_PUSH(param, .key = "id", .value = strdup(id), .type = JSON_t_string);
  JSON_MAP_PUSH(param, .key = "name", .value = strdup(name.value),
                .type = JSON_t_string);
  JSON_MAP_PUSH(param, .key = "description", .value = strdup(description.value),
                .type = JSON_t_string);
  JSON_MAP_PUSH(param, .key = "status", .value = strdup(status.value),
                .type = JSON_t_string);

  Records *records =
      db_handle_request(g_conn, defrepo_keys, defrepo_update, param);
  param->destructor(param);
  payload->destructor(payload);
  return routing_handle_records(connection, records, MAP);
  /*#endregion*/
}

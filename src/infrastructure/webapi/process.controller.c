#include "process.controller.h"
#include "db.h"
#include "event.h"
#include "engine.h"
#include "prodef.h"
#include "prorepo.h"
#include "tokrepo.h"
#include "verrepo.h"
#include "xdom.h"
#include <json/json.h>
#include <libpq-fe.h>
#include <memd/memd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern PGconn *g_conn;
/**
 * POST /process
 * body: {
 *  content: string,
 *  name: string,
 *  description: string,
 *  status: string,
 * }
 */
enum MHD_Result process_controller_create(struct MHD_Connection *connection,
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
  JSON_Item version = payload->get(payload, "version");
  JSON_Item status = payload->get(payload, "status");

  // Validate required fields
  if (!version.value || !status.value) {
    payload->destructor(payload);
    return routing_queue_error_response(connection, "Missing required fields",
                                        MHD_HTTP_BAD_REQUEST);
  }

  JSON_Map *param = JSON_map_constructor(2);
  JSON_MAP_PUSH(param, .key = "fk_version_id", .value = strdup(version.value),
                .type = JSON_t_string);
  JSON_MAP_PUSH(param, .key = "instance_status", .value = strdup(status.value),
                .type = JSON_t_string);

  Records *records =
      db_handle_request(g_conn, prorepo_keys, prorepo_add, param);
  param->destructor(param);
  payload->destructor(payload);
  return routing_handle_records(connection, records, MAP);
  /*#endregion*/
}

/**
 * GET /process
 */
enum MHD_Result
process_controller_retrieve_all(struct MHD_Connection *connection,
                                PathParams *params, ConnectionInfo *info) {
  /*#region*/
  (void)(info);
  (void)(params);
  Records *records =
      db_handle_request(g_conn, prorepo_keys, prorepo_get_all, NULL);
  return routing_handle_records(connection, records, ARRAY);
  /*#endregion*/
}

/**
 * GET /process/:id
 */
enum MHD_Result
process_controller_retrieve_single(struct MHD_Connection *connection,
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
      db_handle_request(g_conn, prorepo_keys, prorepo_get, param);
  return routing_handle_records(connection, records, MAP);
  /*#endregion*/
}

/**
 * DELETE /process/:id
 */
enum MHD_Result process_controller_delete(struct MHD_Connection *connection,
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
      db_handle_request(g_conn, prorepo_keys, prorepo_delete, param);
  return routing_handle_records(connection, records, MAP);
  /*#endregion*/
}

enum MHD_Result process_controller_next(struct MHD_Connection *connection,
                                        PathParams *params,
                                        ConnectionInfo *info) {
  /*#region*/
  (void)(info);
  const char *process_id = NULL;

  for (int i = 0; i < params->count; i++) {
    if (strcmp(params->params[i].name, "id") == 0) {
      process_id = params->params[i].value;
      break;
    }
  }

  JSON_Map *param = JSON_map_constructor(1);
  JSON_MAP_PUSH(param, .key = "id", .value = strdup(process_id),
                .type = JSON_t_string);

  Records *records =
      db_handle_request(g_conn, verrepo_keys, verrepo_get_by_process_id, param);
  bool is_array = false;
  enum MHD_Result result = MHD_NO; // default failure
  char *response_buffer = NULL;

  if (records_get_status(records) == RECORDS_KO) {
    records_free(records);
    return routing_queue_error_response(connection,
                                        "Failed to create ressource",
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
      char *content = map->get(map, "content").value;
      Prodef *process_definition = NULL;
      Xdom *dom = xdom_new(content);
      XmlElement *root_element = xdom_get_root(dom);
      if (root_element) {
        process_definition = prodef_new(root_element);

        if (process_definition) {
          EVENT_INFO("📝 Definition ID: %s | Nodes: %u | Flows: %u",
                 prodef_get_id(process_definition),
                 prodef_get_num_nodes(process_definition),
                 prodef_get_num_flows(process_definition));

          // 3. Engine Simulation
          Proins *order_instance =
              engine_start(process_definition, atoi(process_id));
          engine_advance(order_instance);
          proins_free(order_instance);
        } else {
          fprintf(stderr,
                  "Error: Failed to extract process definition from DOM.\n");
        }

        // Clean up memory
        xdom_free(dom);
        if (process_definition) {
          prodef_free(process_definition);
        }

      } else {
        printf("Failed to build DOM tree. Cannot proceed with execution.\n");
      }
    }
  }

  result = routing_queue_api_response(
      connection, "{\"message\": \"process advanced\"}", MHD_HTTP_OK);

  // Cleanup
  records_free(records);
  free(json);
  free(response_buffer);
  return result;
  /*#endregion*/
}

enum MHD_Result process_controller_update(struct MHD_Connection *connection,
                                          PathParams *params,
                                          ConnectionInfo *info) {
  /*#region*/
  (void)(info);
  char response_buffer[256];
  const char *user_id = "N/A";

  for (int i = 0; i < params->count; i++) {
    if (strcmp(params->params[i].name, "id") == 0) {
      user_id = params->params[i].value;
      break;
    }
  }

  snprintf(response_buffer, sizeof(response_buffer),
           "{\"message\": \"User retrieved\", \"id\": \"%s\"}", user_id);
  return routing_queue_api_response(connection, response_buffer, MHD_HTTP_OK);
  /*#endregion*/
}

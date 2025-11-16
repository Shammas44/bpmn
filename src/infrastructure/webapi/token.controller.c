#include "token.controller.h"
#include "db.h"
#include "tokrepo.h"
#include <json/json.h>
#include <libpq-fe.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern PGconn *g_conn;

/**
 * GET /token
 */
enum MHD_Result
token_controller_retrieve_all(struct MHD_Connection *connection,
                                PathParams *params, ConnectionInfo *info) {
  /*#region*/
  (void)(info);
  (void)(params);
  Records *records =
      db_handle_request(g_conn, tokrepo_keys, tokrepo_get_all, NULL);
  return routing_handle_records(connection, records, ARRAY);
  /*#endregion*/
}

/**
 * GET /token/:id
 */
enum MHD_Result
token_controller_retrieve_single(struct MHD_Connection *connection,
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
      db_handle_request(g_conn, tokrepo_keys, tokrepo_get, param);
  return routing_handle_records(connection, records, MAP);
  /*#endregion*/
}


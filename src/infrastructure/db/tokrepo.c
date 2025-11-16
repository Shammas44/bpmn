#include "tokrepo.h"
#include <json/json.h>
#include <libpq-fe.h>
#include <stdlib.h>
#include <string.h>

void *tokrepo_add(PGconn *conn, JSON_Map *param) {
  /*#region*/
  const char *sql = "INSERT INTO tokens (current_node, fk_process_id) "
                    "VALUES ($1, $2 ) "
                    "RETURNING *;"; // return the inserted row

  const char *paramValues[2] = {
      param->get(param, "current_node").value,  // $1
      param->get(param, "fk_process_id").value, // $2
  };

  return PQexecParams(conn, sql,
                      2,    // number of parameters
                      NULL, // param types
                      paramValues, NULL, NULL, 0);
  /*#endregion*/
}

void *tokrepo_update(PGconn *conn, JSON_Map *param) {
  /*#region*/
  const char *sql = "UPDATE tokens "
                    "SET current_node = $2 "
                    "WHERE id = $1 "
                    "RETURNING *;";

  const char *paramValues[2] = {
      param->get(param, "id").value,           // $1
      param->get(param, "current_node").value, // $2
  };

  return PQexecParams(conn, sql,
                      2,    // number of parameters
                      NULL, // param types
                      paramValues, NULL, NULL, 0);

  /*#endregion*/
}

void *tokrepo_delete(PGconn *conn, JSON_Map *param) {
  /*#region*/
  const char *sql = "DELETE FROM tokens  "
                    "WHERE id = $1 "
                    "RETURNING *;"; // return the inserted row

  const char *paramValues[1] = {
      param->get(param, "id").value, // $1
  };

  return PQexecParams(conn, sql,
                      1,    // number of parameters
                      NULL, // param types
                      paramValues, NULL, NULL, 0);
  /*#endregion*/
}

void *tokrepo_get_all(PGconn *conn, JSON_Map *param) {
  /*#region*/
  (void)(param);
  const char *sql = "SELECT * "
                    "FROM tokens "
                    "ORDER BY last_modification_date DESC";

  return PQexecParams(conn, sql,
                      0,    // number of parameters
                      NULL, // param types
                      NULL, NULL, NULL, 0);
  /*#endregion*/
}

void *tokrepo_get(PGconn *conn, JSON_Map *param) {
  /*#region*/
  const char *sql = "SELECT * "
                    "FROM tokens "
                    "WHERE id = $1;";

  const char *paramValues[1] = {
      param->get(param, "id").value, // $1
  };

  return PQexecParams(conn, sql,
                      1,    // number of parameters
                      NULL, // param types
                      paramValues, NULL, NULL, 0);
  /*#endregion*/
}

void *tokrepo_get_by_process_id(PGconn *conn, JSON_Map *param) {
  /*#region*/
  const char *sql = "SELECT * "
                    "FROM tokens "
                    "WHERE fk_process_id = $1;";

  const char *paramValues[1] = {
      param->get(param, "fk_process_id").value, // $1
  };

  return PQexecParams(conn, sql,
                      1,    // number of parameters
                      NULL, // param types
                      paramValues, NULL, NULL, 0);
  /*#endregion*/
}

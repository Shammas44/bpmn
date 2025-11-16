#include "defrepo.h"
#include <json/json.h>
#include <libpq-fe.h>
#include <stdlib.h>
#include <string.h>

void *defrepo_add(PGconn *conn, JSON_Map *param) {
  /*#region*/
  const char *sql = "INSERT INTO definitions (name, status, description) "
                    "VALUES ($1, $2, $3 ) "
                    "RETURNING *;"; // return the inserted row

  const char *paramValues[3] = {
      param->get(param, "name").value,       // $1
      param->get(param, "status").value,     // $2
      param->get(param, "description").value // $3
  };

  return PQexecParams(conn, sql,
                      3,    // number of parameters
                      NULL, // param types
                      paramValues, NULL, NULL, 0);
  /*#endregion*/
}

void *defrepo_update(PGconn *conn, JSON_Map *param) {
  /*#region*/
  const char *sql = "UPDATE definitions "
                    "SET name = $2, "
                    "    status = $3, "
                    "    description = $4, "
                    "    last_modification_date = NOW() "
                    "WHERE id = $1 "
                    "RETURNING *;";

  const char *paramValues[4] = {
      param->get(param, "id").value,          // $1
      param->get(param, "name").value,        // $2
      param->get(param, "status").value,      // $3
      param->get(param, "description").value, // $4
  };

  return PQexecParams(conn, sql,
                      4,    // number of parameters
                      NULL, // param types
                      paramValues, NULL, NULL, 0);

  /*#endregion*/
}

void *defrepo_delete(PGconn *conn, JSON_Map *param) {
  /*#region*/
  const char *sql = "DELETE FROM definitions  "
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

void *defrepo_get_all(PGconn *conn, JSON_Map *param) {
  /*#region*/
  (void)(param);
  const char *sql = "SELECT "
                    "    id, "
                    "    name, "
                    "    description, "
                    "    last_modified_by, "
                    "    created_by, "
                    "    status "
                    "FROM "
                    "    definitions "
                    "ORDER BY last_modification_date DESC";

  return PQexecParams(conn, sql,
                      0,    // number of parameters
                      NULL, // param types
                      NULL, NULL, NULL, 0);
  /*#endregion*/
}

void *defrepo_get(PGconn *conn, JSON_Map *param) {
  /*#region*/
  const char *sql = "SELECT "
                    "    id, "
                    "    name, "
                    "    description, "
                    "    status, "
                    "    last_modified_by, "
                    "    created_by "
                    "FROM "
                    "    definitions "
                    "WHERE id = $1";

  const char *paramValues[1] = {
      param->get(param, "id").value, // $1
  };

  return PQexecParams(conn, sql,
                      1,    // number of parameters
                      NULL, // param types
                      paramValues, NULL, NULL, 0);
  /*#endregion*/
}

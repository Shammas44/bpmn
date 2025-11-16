#include "verrepo.h"
#include <json/json.h>
#include <libpq-fe.h>
#include <stdlib.h>
#include <string.h>

void *verrepo_add(PGconn *conn, JSON_Map *param) {
  /*#region*/
  const char *sql =
      "INSERT INTO versions (name, fk_definition_id, number, content) "
      "SELECT "
      "  $1, "
      "  d.id, "
      "  COALESCE(MAX(v.number) + 1, 1), "
      "  $3 "
      "FROM definitions d "
      "LEFT JOIN versions v ON v.fk_definition_id = d.id "
      "WHERE d.id = $2 "
      "GROUP BY d.id "
      "RETURNING *;";

  const char *paramValues[3] = {
      param->get(param, "name").value,          // $1
      param->get(param, "definition_id").value, // $2
      param->get(param, "content").value,       // $3
  };

  return PQexecParams(conn, sql,
                      3,    // number of parameters
                      NULL, // param types
                      paramValues, NULL, NULL, 0);
  /*#endregion*/
}

void *verrepo_update(PGconn *conn, JSON_Map *param) {
  /*#region*/
  const char *sql = "UPDATE versions "
                    "SET name = $2, content = $3 "
                    "WHERE id = $1 "
                    "RETURNING *;";

  const char *paramValues[3] = {
      param->get(param, "id").value,      // $1
      param->get(param, "name").value,    // $2
      param->get(param, "content").value, // $3
  };

  return PQexecParams(conn, sql,
                      3,    // number of parameters
                      NULL, // param types
                      paramValues, NULL, NULL, 0);
  /*#endregion*/
}

void *verrepo_delete(PGconn *conn, JSON_Map *param) {
  /*#region*/
  const char *sql = "DELETE FROM versions  "
                    "WHERE id = $1 "
                    "RETURNING *;"; // return the inserted row

  const char *paramValues[1] = {
      param->get(param, "id").value,
  };

  return PQexecParams(conn, sql,
                      1,    // number of parameters
                      NULL, // param types
                      paramValues, NULL, NULL, 0);
  /*#endregion*/
}

void *verrepo_get_all(PGconn *conn, JSON_Map *param) {
  /*#region*/
  (void)(param);
  const char *sql = "SELECT "
                    "    id, "
                    "    name, "
                    "    number, "
                    "    content, "
                    "    fk_definition_id, "
                    "    last_modified_by, "
                    "    created_by "
                    "FROM "
                    "    versions "
                    "ORDER BY creation_date DESC";

  return PQexecParams(conn, sql,
                      0,    // number of parameters
                      NULL, // param types
                      NULL, NULL, NULL, 0);
  /*#endregion*/
}

void *verrepo_get(PGconn *conn, JSON_Map *param) {
  /*#region*/
  const char *sql = "SELECT "
                    "    id, "
                    "    name, "
                    "    number, "
                    "    content, "
                    "    fk_definition_id, "
                    "    last_modified_by, "
                    "    created_by "
                    "FROM "
                    "    versions "
                    "WHERE id = $1";

  const char *paramValues[1] = {
      param->get(param, "id").value,
  };

  return PQexecParams(conn, sql,
                      1,    // number of parameters
                      NULL, // param types
                      paramValues, NULL, NULL, 0);
  /*#endregion*/
}

void *verrepo_get_by_process_id(PGconn *conn, JSON_Map *param){
/*#region*/
  const char *sql = "SELECT * "
                    "FROM versions as v "
                    "JOIN processes as p ON v.id = p.fk_version_id "
                    "WHERE p.id = $1";

  const char *paramValues[1] = {
      param->get(param, "id").value,
  };

  return PQexecParams(conn, sql,
                      1,    // number of parameters
                      NULL, // param types
                      paramValues, NULL, NULL, 0);
/*#endregion*/
}

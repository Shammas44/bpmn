#include "prorepo.h"
#include <libpq-fe.h>
#include <stdlib.h>
#include <string.h>
/**
 * @brief Adds a new process to the 'processes' table and retrieves its
 * generated ID. Uses PQexecParams for safe parameter passing.
 * @param conn The database connection pointer.
 * @param process_name The name of the workflow process.
 * @return int The ID of the newly inserted process.
 */
void *prorepo_add(PGconn *conn, JSON_Map *param) {
  const char *sql = "INSERT INTO processes (fk_version_id, instance_status) "
                    "VALUES ($1, $2) RETURNING *;";

  const char *paramValues[2] = {
      param->get(param, "fk_version_id").value,   // $1
      param->get(param, "instance_status").value, // $2
  };

  return PQexecParams(conn, sql, 2, /* number of parameters */
                      NULL, /* parameter types (NULL lets backend deduce) */
                      paramValues, NULL, /* parameter lengths */
                      NULL,              /* parameter formats */
                      0                  /* result format (0=text) */
  );
}

void *prorepo_get(PGconn *conn, JSON_Map *param) {
  /*#region*/
  const char *sql = "SELECT * from processes "
                    "WHERE id = $1;";

  const char *paramValues[1] = {
      param->get(param, "id").value, // $1
  };

  return PQexecParams(conn, sql, 1, /* number of parameters */
                      NULL, /* parameter types (NULL lets backend deduce) */
                      paramValues, NULL, /* parameter lengths */
                      NULL,              /* parameter formats */
                      0                  /* result format (0=text) */
  );
  /*#endregion*/
}

void *prorepo_get_all(PGconn *conn, JSON_Map *param) {
  /*#region*/
  (void)(param);
  const char *sql = "SELECT * from processes;";

  return PQexecParams(conn, sql, 0, /* number of parameters */
                      NULL, /* parameter types (NULL lets backend deduce) */
                      NULL, NULL, /* parameter lengths */
                      NULL,       /* parameter formats */
                      0           /* result format (0=text) */
  );
  /*#endregion*/
}

void *prorepo_delete(PGconn *conn, JSON_Map *param) {
  /*#region*/
  const char *sql = "DELETE FROM processes "
                    "WHERE id = $1 "
                    "RETURNING *;";

  const char *paramValues[1] = {
      param->get(param, "id").value, // $1
  };

  return PQexecParams(conn, sql, 1, /* number of parameters */
                      NULL, /* parameter types (NULL lets backend deduce) */
                      paramValues, NULL, /* parameter lengths */
                      NULL,              /* parameter formats */
                      0                  /* result format (0=text) */
  );
  /*#endregion*/
}

/**
 * @brief Retrieves and prints the version history for a process ID.
 * @param conn The database connection pointer.
 * @param process_id The ID of the process to query.
 */
// void prorepo_get_history(PGconn *conn, int process_id) {
//   /*#region*/
//   const char *sql =
//       "SELECT "
//       "    p.instance_status, "
//       "    d.name AS name, "
//       "    d.version_name, "
//       "    d.version_number AS version, "
//       "    d.status AS status "
//       "FROM "
//       "    processes p "
//       "JOIN "
//       "    definitions d ON p.definition_name = d.name "
//       "WHERE "
//       "    p.id = $1"
//       "ORDER BY d.last_modification_date DESC";

//   char id_str[16];
//   snprintf(id_str, sizeof(id_str), "%d", process_id);
//   const char *paramValues[1] = {id_str};

//   printf("\n--- Version History for Process ID %d ---\n", process_id);

//   PGresult *res = PQexecParams(conn, sql, 1, NULL, paramValues, NULL, NULL,
//   0);

//   if (PQresultStatus(res) != PGRES_TUPLES_OK) {
//     fprintf(stderr, "Failed to retrieve history for process ID %d.\n",
//             process_id);
//     PQclear(res);
//     database_handle_error(conn, PQerrorMessage(conn));
//   }
//   database_print_query_result(res);
//   PQclear(res);
//   /*#endregion*/
// }

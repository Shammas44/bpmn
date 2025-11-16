#ifndef _DATABASE_H_INCLUDED
#define _DATABASE_H_INCLUDED
#include "records.h"
#include "repo.h"
#include <json/json.h>
#include <libpq-fe.h>

#define ARRAY true
#define MAP false

/**
 * @brief Executes a simple SQL command and checks for errors.
 * @param conn The database connection pointer.
 * @param sql_command The SQL command string.
 * @return PGresult* The result object. Caller must free with PQclear().
 */
PGresult *db_execute_command(PGconn *conn, const char *sql_command);

/**
 * @brief Sets up the database schema: 'processes' and 'versions' tables.
 * @param conn The database connection pointer.
 */
void db_setup(PGconn *conn);

void db_cleanup(PGconn *conn);

void db_print_query_result(PGresult *res);

bool db_has_error(PGconn *conn, PGresult *res);

Records *db_handle_request(PGconn *conn, Repo_key *keys, Repo_handler handler, JSON_Map*param);

extern JSON_Map *g_database_errors;
#endif

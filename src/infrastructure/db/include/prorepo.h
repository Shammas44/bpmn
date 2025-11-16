#ifndef _PROCESS_REPOSITORY_H_INCLUDED
#define _PROCESS_REPOSITORY_H_INCLUDED
#include <libpq-fe.h>
#include <json/json.h>
#include <repo.h>

static Repo_key prorepo_keys[] = {
    {.name = "id", .type = JSON_t_int},
    {.name = "fk_version_id", .type = JSON_t_int},
    {.name = "instance_status", .type = JSON_t_string},
    {.name = "last_modified_by", .type = JSON_t_string},
    {.name = "created_by", .type = JSON_t_string},
    {.name = NULL},
};

/**
 * @brief Adds a new process to the 'processes' table and retrieves its
 * generated ID. Uses PQexecParams for safe parameter passing.
 * @param conn The database connection pointer.
 * @param process_name The name of the workflow process.
 * @return int The ID of the newly inserted process.
 */
void* prorepo_add(PGconn *conn, JSON_Map*param);

void* prorepo_get(PGconn *conn, JSON_Map*param);

void* prorepo_get_all(PGconn *conn, JSON_Map*param);

void* prorepo_delete(PGconn *conn, JSON_Map*param);

/**
 * @brief Retrieves and prints the version history for a process ID.
 * @param conn The database connection pointer.
 * @param process_id The ID of the process to query.
 */
// void* prorepo_get_history(PGconn *conn, JSON_Map*param);
#endif

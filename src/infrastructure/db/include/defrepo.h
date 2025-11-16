#ifndef _DEFINITION_REPOSITORY_H_INCLUDED
#define _DEFINITION_REPOSITORY_H_INCLUDED
#include "repo.h"
#include <json/json.h>
#include <libpq-fe.h>

static Repo_key defrepo_keys[] = {
    {.name = "id", .type = JSON_t_int},
    {.name = "name", .type = JSON_t_string},
    {.name = "description", .type = JSON_t_string},
    {.name = "status", .type = JSON_t_string},
    {.name = "content", .type = JSON_t_string},
    {.name = "last_modified_by", .type = JSON_t_string},
    {.name = "created_by", .type = JSON_t_string},
    {.name = NULL},
};

/**
 * @brief Adds a new version record for a given process ID.
 * @param conn The database connection pointer.
 * @param param param
 */
void *defrepo_add(PGconn *conn, JSON_Map *param);

void *defrepo_update(PGconn *conn, JSON_Map *param);

void *defrepo_delete(PGconn *conn, JSON_Map *param);

void *defrepo_get_all(PGconn *conn, JSON_Map *param);

void *defrepo_get(PGconn *conn, JSON_Map *param);
#endif

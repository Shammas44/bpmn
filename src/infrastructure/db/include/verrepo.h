#ifndef _VERSION_REPOSITORY_H_INCLUDED
#define _VERSION_REPOSITORY_H_INCLUDED
#include "libpq-fe.h"
#include "repo.h"
#include <json/json.h>

static Repo_key verrepo_keys[] = {
    {.name = "id", .type = JSON_t_int},
    {.name = "name", .type = JSON_t_string},
    {.name = "definition_id", .type = JSON_t_string},
    {.name = "number", .type = JSON_t_int},
    {.name = "content", .type = JSON_t_string},
    {.name = "last_modified_by", .type = JSON_t_string},
    {.name = "created_by", .type = JSON_t_string},
    {.name = NULL},
};

/**
 * @brief Adds a new version record for a given definition ID
 * @param conn The database connection pointer
 * @param param param
 * @return Records object
 */
void *verrepo_add(PGconn *conn, JSON_Map *param);

/**
 * @brief Update a record for a given version ID
 * @param conn The database connection pointer
 * @param param param
 * @return Records object
 */
void *verrepo_update(PGconn *conn, JSON_Map *param);

/**
 * @brief Delete a record for a given version ID
 * @param conn The database connection pointer
 * @param param param
 * @return Records object
 */
void *verrepo_delete(PGconn *conn, JSON_Map *param);

/**
 * @brief Retrieve all versions
 * @param conn The database connection pointer
 * @param param param
 * @return Records object
 */
void *verrepo_get_all(PGconn *conn, JSON_Map *param);

/**
 * @brief Retrieve a single record for a given version ID
 * @param conn The database connection pointer
 * @param param param
 * @return Records object
 */
void *verrepo_get(PGconn *conn, JSON_Map *param);

void *verrepo_get_by_process_id(PGconn *conn, JSON_Map *param);

#endif

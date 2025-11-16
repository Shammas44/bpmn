#ifndef _REPOSITORY_H_INCLUDED
#define _REPOSITORY_H_INCLUDED
#include <libpq-fe.h>
#include <json/json.h>

typedef struct {
  char *name;
  JSON_t type;
} Repo_key;

JSON_Map *repo_to_json(PGresult *res, int row, Repo_key *keys, size_t keys_len);

#endif

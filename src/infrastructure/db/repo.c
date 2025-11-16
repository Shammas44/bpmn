#include "repo.h"
#include <stdlib.h>
#include <string.h>

static void *int_malloc(int value);
// static void *bool_malloc(bool value);
// static void *double_malloc(double value);

JSON_Map *repo_to_json(PGresult *res, int row, Repo_key *keys,
                       size_t keys_len) {
  /*#region*/
  int num_cols = PQnfields(res);
  JSON_Map *m = JSON_map_constructor(10);
  for (int j = 0; j < num_cols; j++) {
    const char *header = PQfname(res, j);
    const char *val = PQgetvalue(res, row, j);
    for (size_t k = 0; k < keys_len; k++) {
      JSON_t type = keys[k].type;
      char *name = keys[k].name;
      if (strcmp(name, header) == 0) {
        switch (type) {
        case JSON_t_string:
          JSON_MAP_PUSH(m, .type = type, .key = (char *)header,
                        .value = strdup(val));
          break;
        case JSON_t_int:
          JSON_MAP_PUSH(m, .type = type, .key = (char *)header,
                        .value = int_malloc(atoi(val)));
          break;
        default:
          break;
        }
        break;
      }
    }
  }
  return m;
  /*#endregion*/
}

static void *int_malloc(int value) {
  int *p = malloc(sizeof(int));
  *p = value;
  return p;
}

// static void *double_malloc(double value) {
//   double *p = malloc(sizeof(double));
//   *p = value;
//   return p;
// }

// static void *bool_malloc(bool value) {
//   bool *p = malloc(sizeof(bool));
//   *p = value;
//   return p;
// }

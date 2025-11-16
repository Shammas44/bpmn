#include "records.h"
#include <json/json.h>
#include <libpq-fe.h>
#include <stdlib.h>
#include <string.h>
#define T Records

typedef struct T {
  PGresult *res;
  Records_Status status;
  JSON_Array* value;
  size_t count;
} T;

T *records_new(PGresult *res) {
  /*#region*/
  T *out = malloc(sizeof(T));
  memset(out, 0, sizeof(T));
  out->res = res;
  // 1. Handle NULL result (a pre-execution or connection error)
  if (!res) {
    out->status = RECORDS_KO;
    return out;
  }
  ExecStatusType type = PQresultStatus(res);
  if (type == PGRES_COMMAND_OK || type == PGRES_TUPLES_OK) {
    out->status = RECORDS_OK;
    out->count = PQntuples(res);
    return out;
  }
  out->status = RECORDS_KO;
  return out;
  /*#endregion*/
}

Records_Status records_get_status(T *res) {
  /*#region*/
  return res->status;
  /*#endregion*/
}

void records_set_value(T *self, JSON_Array* value) {
  /*#region*/
  self->value = value;
  self->count = value->length(value);
  /*#endregion*/
}

JSON_Array* records_get_value(T *self) {
  /*#region*/
  return self->value;
  /*#endregion*/
}

void records_free(T *self) {
  if (!self)
    return;
  JSON_Array *item = self->value;
  if (item)
    item->destructor(item);
  PQclear(self->res);
}

size_t records_get_count(T*self){
/*#region*/
  return self->count;
/*#endregion*/
}

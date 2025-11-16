#ifndef _RECORDS_H_INCLUDED
#define _RECORDS_H_INCLUDED
#include <json/json.h>
#include <libpq-fe.h>
#include <sys/_types/_size_t.h>

#define T Records

typedef struct Records Records;

typedef enum { RECORDS_OK, RECORDS_KO } Records_Status;

typedef void * (*Repo_handler)(PGconn *conn, JSON_Map*param);

T *records_new(PGresult *res);

Records_Status records_get_status(T *self);

JSON_Array* records_get_value(T *self);

void records_set_value(T *self, JSON_Array *value);

void records_free(T *self);

size_t records_sizeof(void);

size_t records_get_count(T *self);

#undef T
#endif

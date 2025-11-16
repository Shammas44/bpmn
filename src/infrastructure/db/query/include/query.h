#ifndef _QUERY_H_INCLUDED
#define _QUERY_H_INCLUDED
#include "records.h"

void *handle_get_all_definition(PGconn *conn);
void *handle_get_one_definition(PGconn *conn);
#endif

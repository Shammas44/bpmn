#ifndef _TOKEN_CONTROLLER_H_INCLUDED
#define _TOKEN_CONTROLLER_H_INCLUDED
#include "routing.h"
#include <libpq-fe.h>

enum MHD_Result token_controller_retrieve_all(struct MHD_Connection *connection,
                                              PathParams *params,
                                              ConnectionInfo *info);

enum MHD_Result
token_controller_retrieve_single(struct MHD_Connection *connection,
                                 PathParams *params, ConnectionInfo *info);
#endif

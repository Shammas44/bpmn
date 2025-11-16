#ifndef _PROCESS_CONTROLLER_H_INCLUDED
#define _PROCESS_CONTROLLER_H_INCLUDED
#include "routing.h"
#include <libpq-fe.h>

enum MHD_Result process_controller_create(struct MHD_Connection *connection,
                                          PathParams *params, ConnectionInfo*info);

enum MHD_Result
process_controller_retrieve_all(struct MHD_Connection *connection,
                                PathParams *params, ConnectionInfo*info);

enum MHD_Result
process_controller_retrieve_single(struct MHD_Connection *connection,
                                   PathParams *params, ConnectionInfo*info);

enum MHD_Result process_controller_delete(struct MHD_Connection *connection,
                                          PathParams *params, ConnectionInfo*info);

enum MHD_Result process_controller_next(struct MHD_Connection *connection,
                                          PathParams *params, ConnectionInfo*info);

enum MHD_Result process_controller_update(struct MHD_Connection *connection,
                                          PathParams *params, ConnectionInfo*info);
#endif

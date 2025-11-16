#ifndef _DEFINITION_CONTROLLER_H_INCLUDED
#define _DEFINITION_CONTROLLER_H_INCLUDED
#include "routing.h"
#include <libpq-fe.h>

/**
 * POST /definition
 */
enum MHD_Result definition_controller_create(struct MHD_Connection *connection,
                                             PathParams *params, ConnectionInfo*info);

/**
 * GET /definition
 */
enum MHD_Result
definition_controller_retrieve_all(struct MHD_Connection *connection,
                                   PathParams *params, ConnectionInfo*info);

/**
 * GET /definition/:id
 */
enum MHD_Result
definition_controller_retrieve_single(struct MHD_Connection *connection,
                                      PathParams *params, ConnectionInfo*info);

/**
 * DELETE /definition/:id
 */
enum MHD_Result definition_controller_delete(struct MHD_Connection *connection,
                                             PathParams *params, ConnectionInfo*info);

/**
 * PUT /definition/:id
 */
enum MHD_Result definition_controller_update(struct MHD_Connection *connection,
                                             PathParams *params, ConnectionInfo*info);

#endif

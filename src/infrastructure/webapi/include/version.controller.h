#ifndef _VERSION_CONTROLLER_H_INCLUDED
#define _VERSION_CONTROLLER_H_INCLUDED
#include "routing.h"
#include <libpq-fe.h>

/**
 * POST /version
 * body: {
 *  content: string,
 *  name: string,
 *  description: string,
 *  status: string,
 * }
 */
enum MHD_Result version_controller_create(struct MHD_Connection *connection,
                                          PathParams *params,
                                          ConnectionInfo *info);

/**
 * GET /version
 */
enum MHD_Result
version_controller_retrieve_all(struct MHD_Connection *connection,
                                PathParams *params, ConnectionInfo *info);

/**
 * GET /version/:id
 */
enum MHD_Result
version_controller_retrieve_single(struct MHD_Connection *connection,
                                   PathParams *params, ConnectionInfo *info);

/**
 * DELETE /version/:id
 */
enum MHD_Result version_controller_delete(struct MHD_Connection *connection,
                                          PathParams *params,
                                          ConnectionInfo *info);

/**
 * PUT /version/:id
 * body: {
 *  content: string,
 *  name: string,
 *  description: string,
 *  status: string,
 * }
 */
enum MHD_Result version_controller_update(struct MHD_Connection *connection,
                                          PathParams *params,
                                          ConnectionInfo *info);

#endif

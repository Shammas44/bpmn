#ifndef _PROCESS_DEFINITION_H_INCLUDED
#define _PROCESS_DEFINITION_H_INCLUDED
#include "xdom.h"
#include "execnode.h"

#define PRODEF_ID_LENGTH 64
#define PRODEF_START_NODE_ID_LENGTH 64
#define T Prodef

typedef struct T T;

T *prodef_new(XmlElement *root);
void prodef_free(T *self);
//getter
char *prodef_get_id(T *self);
char* prodef_get_start_node_id(T*self);
UINT prodef_get_num_nodes(T *self);
UINT prodef_get_num_flows(T *self);
//behaviour
Execnode *prodef_find_node_by_id(T *self, const char *node_id);
Seqflow *prodef_find_flow_by_target(T *self, const char *target_ref);
UINT prodef_count_incoming_flows(T *self, const char *node_id);

#undef T
#endif

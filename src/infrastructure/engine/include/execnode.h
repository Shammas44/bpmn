#ifndef _EXEC_NODE_H_INCLUDED
#define _EXEC_NODE_H_INCLUDED
#include "seqflow.h"
#include "common.h"
#include <sys/_types/_size_t.h>
#define T Execnode
#define EXECNODE_ID_LENGTH 64
#define EXECNODE_NAME_LENGTH 64

typedef struct T T;

typedef enum {
  NODE_START_EVENT,
  NODE_TASK,
  NODE_EXCLUSIVE_GATEWAY,
  NODE_PARALLEL_GATEWAY,
  NODE_END_EVENT,
  NODE_UNKNOWN
} Execnode_type;

T *execnode_new(Execnode_type type);
void execnode_free(T*self);
size_t execnode_sizeof(void);

//getter
char *execnode_get_id(T *self);
char *execnode_get_name(T *self);
Seqflow *execnode_get_num_outgoing_flow(T *self, UINT index);
Execnode_type execnode_get_type(T *self);
UINT execnode_get_num_outgoing(T *self);
//setter
int execnode_set_id(T *self, char *value);
int execnode_set_name(T *self, char *value);
//behaviour
UINT execnode_add_outgoing_flow(T *self, Seqflow *flow);

#undef T
#endif

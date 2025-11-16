#include "execnode.h"
#include "seqflow.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/_types/_size_t.h>

#define T Execnode
#define MAX_FLOWS_PER_NODE 4

typedef struct T {
  char id[EXECNODE_ID_LENGTH];
  Execnode_type type;
  char name[EXECNODE_NAME_LENGTH];
  Seqflow *outgoing_flows[MAX_FLOWS_PER_NODE];
  UINT num_outgoing;
} T;


T *execnode_new(Execnode_type type) {
  /*#region*/
  T *node = (T *)calloc(1, sizeof(T));
  if (!node) {
    perror("calloc");
    return NULL;
  }
  // TODO: check type is valid value
  node->type = type;
  return node;
  /*#endregion*/
}

char *execnode_get_id(T *self) {
  /*#region*/
  if (!self)
    return NULL;
  return self->id;
  /*#endregion*/
}

int execnode_set_id(T *self, char *value) {
  /*#region*/
  return common_string_setter(self, self->id, value, EXECNODE_ID_LENGTH);
  /*#endregion*/
}

char *execnode_get_name(T *self) {
  /*#region*/
  if (!self)
    return NULL;
  return self->name;
  /*#endregion*/
}

int execnode_set_name(T *self, char *value) {
  /*#region*/
  return common_string_setter(self, self->name, value, EXECNODE_NAME_LENGTH);
  /*#endregion*/
}

Execnode_type execnode_get_type(T *self) {
  /*#region*/
  if (!self)
    return NODE_UNKNOWN;
  return self->type;
  /*#endregion*/
}

void execnode_free(T *self) {
  /*#region*/
  if (!self)
    return;
  free(self);
  /*#endregion*/
}

UINT execnode_get_num_outgoing(T *self) {
  /*#region*/
  if (!self)
    return 0;
  return self->num_outgoing;
  /*#endregion*/
}

UINT execnode_add_outgoing_flow(T *self, Seqflow *flow) {
  /*#region*/
  if (!self)
    return -1;
  self->outgoing_flows[self->num_outgoing++] = flow;
  return 0;
  /*#endregion*/
}

Seqflow *execnode_get_num_outgoing_flow(T *self, UINT index) {
  /*#region*/
  if (!self)
    return NULL;
  if (index >= self->num_outgoing || index < 0)
    return NULL;
  return self->outgoing_flows[index];
  /*#endregion*/
}

size_t execnode_sizeof(void) {
  /*#region*/
  return sizeof(T);
  /*#endregion*/
}

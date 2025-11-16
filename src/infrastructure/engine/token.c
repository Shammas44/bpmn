#include "token.h"
#include "dlist.h"
#include <stdlib.h>
#include <string.h>
#define T Token

typedef struct T {
  size_t id;
  char current_node[50];
  size_t process_id;
} T;

T *token_new(size_t process_id, char node_id[50]) {
  /*#region*/
  T *self = malloc(sizeof(T));
  memset(self, 0, sizeof(T));
  self->process_id = process_id;
  strncpy(self->current_node, node_id, 50);
  return self;
  /*#endregion*/
}

void token_free(T *self) {
  /*#region*/
  if (self)
    free(self);
  /*#endregion*/
}

int token_set_node_id(T *self, char node_id[50]) {
  /*#region*/
  if (!self)
    return 1;
  strncpy(self->current_node, node_id, 50);
  return 0;
  /*#endregion*/
}

int token_set_id(T *self, size_t id) {
  /*#region*/
  if (!self)
    return 1;
  self->id = id;
  return 0;
  /*#endregion*/
}

char *token_get_current_node(T *self) {
  /*#region*/
  (void)(self);
  if (!self)
    return 0;
  return self->current_node;
  /*#endregion*/
}

size_t token_get_process_id(T *self) {
  /*#region*/
  if (!self)
    return 0;
  return self->process_id;
  /*#endregion*/
}

size_t token_get_id(T *self) {
  /*#region*/
  if (!self)
    return 0;
  return self->id;
  /*#endregion*/
}

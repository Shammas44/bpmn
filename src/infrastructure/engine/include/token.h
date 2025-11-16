#ifndef _TOKEN_H_INCLUDED
#define _TOKEN_H_INCLUDED
#include "dlist.h"
#define T Token
typedef struct T T;

// behaviour
T* token_new(size_t process_id, char node_id[50]);
void token_free(T *self);
// setter
int token_set_node_id(T *self, char node_id[50]);
int token_set_id(T *self, size_t id);
// getter
char *token_get_current_node(T *self);
size_t token_get_process_id(T *self);
size_t token_get_id(T *self);

#undef T
#endif

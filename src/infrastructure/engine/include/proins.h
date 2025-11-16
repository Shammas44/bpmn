#ifndef _PROCESS_INSTANCE_H_INCLUDED
#define _PROCESS_INSTANCE_H_INCLUDED
#include "prodef.h"
#include "token.h"
#include <sys/_types/_size_t.h>

#define T Proins

typedef struct T T;

typedef enum {
  PROINS_STATUS_RUNNING,
  PROINS_STATUS_COMPLETED,
  PROINS_STATUS_CANCELLED,
  PROINS_STATUS_UNDEFINED,
} Proins_Status;

T *proins_new(Prodef *def, size_t id);
void proins_free(T *self);

// setter
void proins_set_variable(T *self, const char *key, const char *value);
int proins_set_status(T *self, Proins_Status value);
// getter
Token *proins_get_token_at(T *self, UINT index);
int proins_get_id(T *self);
char *proins_get_variable(T *self, const char *key);
size_t proins_sizeof(void);
Proins_Status proins_get_status(T *self);
UINT proins_get_tokens_num(T *self);
Prodef *proins_get_prodef(T *self);
// behaviour
int proins_evaluate_condition(T *self, const char *condition_expression);
void proins_add_token(T *self, Token*token);
UINT proins_count_tokens_at_node(T *self, const char *node_id);
void proins_remove_token(T *self, const char *node_id);
void proins_status_to_string(T*self, char out[24]);
#undef T
#endif

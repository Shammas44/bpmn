#include "seqflow.h"
#include "common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/_types/_size_t.h>

#define T Seqflow

typedef struct T {
  char id[SEQFLOW_ID_LENGTH];
  char source_ref[SEQFLOW_SOURCE_REF_LENGTH];
  char target_ref[SEQFLOW_TARGET_REF_LENGTH];
  // e.g., "payment.status == 'SUCCESS'"
  char condition_expression[SEQFLOW_CONDITION_EXPRESSION_LENGTH];
} T;


T *seqflow_new(void) {
  /*#region*/
  T *self = calloc(1, sizeof(T));
  if (!self) {
    perror("calloc");
    return NULL;
  }
  return self;
  /*#endregion*/
}

void seqflow_free(T *self) {
  /*#region*/
  if (!self)
    return;
  free(self);
  /*#endregion*/
}

size_t seqflow_sizeof(void) {
  /*#region*/
  return sizeof(T);
  /*#endregion*/
}

int seqflow_set_id(T *self, char *value) {
  /*#region*/
  return common_string_setter(self, self->id, value, SEQFLOW_ID_LENGTH);
  /*#endregion*/
}

char *seqflow_get_id(T *self) {
  /*#region*/
  if (!self)
    return NULL;
  return self->id;
  /*#endregion*/
}

char *seqflow_get_source_ref(T *self) {
  /*#region*/
  if (!self)
    return NULL;
  return self->source_ref;
  /*#endregion*/
}

int seqflow_set_source_ref(T *self, char *value) {
  /*#region*/
  return common_string_setter(self, self->source_ref, value, SEQFLOW_SOURCE_REF_LENGTH);
  /*#endregion*/
}

char *seqflow_get_target_ref(T *self) {
  /*#region*/
  if (!self)
    return NULL;
  return self->target_ref;
  /*#endregion*/
}

int seqflow_set_target_ref(T *self, char *value) {
  /*#region*/
  return common_string_setter(self, self->target_ref, value, SEQFLOW_TARGET_REF_LENGTH);
  /*#endregion*/
}

char *seqflow_get_condition_expression(T *self) {
  /*#region*/
  if (!self)
    return NULL;
  return self->condition_expression;
  /*#endregion*/
}

int seqflow_set_condition_expression(T *self, char *value) {
  /*#region*/
  return common_string_setter(self, self->condition_expression, value,
                SEQFLOW_CONDITION_EXPRESSION_LENGTH);
  /*#endregion*/
}

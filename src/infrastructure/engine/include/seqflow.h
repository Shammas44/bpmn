#ifndef _SEQ_FLOW_H_INCLUDED
#define _SEQ_FLOW_H_INCLUDED
#include <sys/_types/_size_t.h>

#define T Seqflow
#define SEQFLOW_ID_LENGTH 64
#define SEQFLOW_SOURCE_REF_LENGTH 64
#define SEQFLOW_TARGET_REF_LENGTH 64
#define SEQFLOW_CONDITION_EXPRESSION_LENGTH 128

typedef struct T T;

T*seqflow_new(void);

void seqflow_free(T*self);

size_t seqflow_sizeof(void);

int seqflow_set_id(T*self, char*value);

char* seqflow_get_id(T*self);

char* seqflow_get_source_ref(T*self);

int seqflow_set_source_ref(T*self, char*value);

char* seqflow_get_target_ref(T*self);

int seqflow_set_target_ref(T*self, char*value);

char* seqflow_get_condition_expression(T*self);

int seqflow_set_condition_expression(T*self, char*value);
#undef T
#endif

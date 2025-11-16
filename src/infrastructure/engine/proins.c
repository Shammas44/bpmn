#include "proins.h"
#include "db.h"
#include "dlist.h"
#include "prodef.h"
#include "records.h"
#include "token.h"
#include "tokrepo.h"
#include <libpq-fe.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define T Proins

extern PGconn *g_conn;

#define MAX_PROCESS_VARS 16
#define MAX_ACTIVE_TOKENS 16
// E. Process Variables (Case File Data)
typedef struct {
  char *key;
  char *value;
} ProcessVariable;

// F. Process Instance (The runtime state)
typedef struct T {
  size_t instance_id;
  Dlist *tokens;
  Proins_Status status;
  ProcessVariable variables[MAX_PROCESS_VARS];
  UINT num_vars;
  Prodef *definition;
} T;

static JSON_Array *get_old_tokens(size_t id) {
  /*#region*/
  char *id_buffer = malloc(sizeof(char[50]));
  snprintf(id_buffer, 50, "%zu", id);
  JSON_Map *param = JSON_map_constructor(1);
  JSON_MAP_PUSH(param, .key = "fk_process_id", .value = id_buffer,
                .type = JSON_t_string);
  Records *records =
      db_handle_request(g_conn, tokrepo_keys, tokrepo_get_by_process_id, param);
  return records_get_value(records);
  /*#endregion*/
}

T *proins_new(Prodef *def, size_t id) {
  /*#region*/
  T *self = (T *)calloc(1, sizeof(Proins));
  if (!self)
    return NULL;

  self->tokens = dlist_new((DlistFreeFunc)token_free);
  self->instance_id = id;
  self->definition = def;
  self->status = PROINS_STATUS_RUNNING;
  // Initial state: Start node is the first active token
  char *start_node_id = prodef_get_start_node_id(def);
  JSON_Array *array = get_old_tokens(id);
  int length = array->length(array);
  if (length > 0) {
    JSON_Item **items = array->values(array);
    for (int i = 0; i > length; i++) {
      JSON_Map *item = items[i]->value;
      char *node_id = item->get(item, "current_node").value;
      char *token_id = item->get(item, "id").value;
      Token *token = token_new(id, node_id);
      token_set_id(token, atoi(token_id));
      dlist_push_back(self->tokens, token);
    }
  } else {
    Token *token = token_new(id, start_node_id);
    proins_add_token(self, token);
  }

  return self;
  /*#endregion*/
}

/**
 * Helper: Sets a process variable in the instance's case file.
 */
void proins_set_variable(T *self, const char *key, const char *value) {
  /*#region*/
  // Attempt to find existing variable
  for (UINT i = 0; i < self->num_vars; i++) {
    if (strcmp(self->variables[i].key, key) == 0) {
      // Update existing value (free old value first)
      free(self->variables[i].value);
      self->variables[i].value = strdup(value);
      return;
    }
  }

  // Create new variable
  if (self->num_vars < MAX_PROCESS_VARS) {
    self->variables[self->num_vars].key = strdup(key);
    self->variables[self->num_vars].value = strdup(value);
    self->num_vars++;
  } else {
    fprintf(stderr, "Variable limit exceeded for instance %zu. Skipping %s.\n",
            self->instance_id, key);
  }
  /*#endregion*/
}

/**
 * Helper: Gets a process variable from the instance's case file.
 */
char *proins_get_variable(T *self, const char *key) {
  /*#region*/
  for (UINT i = 0; i < self->num_vars; i++) {
    if (strcmp(self->variables[i].key, key) == 0) {
      return self->variables[i].value;
    }
  }
  return NULL;
  /*#endregion*/
}

/**
 * Helper: Counts the number of active tokens currently sitting at a given node
 * ID.
 */
UINT proins_count_tokens_at_node(T *self, const char *node_id) {
  /*#region*/
  UINT count = 0;
  for (UINT i = 0; i < dlist_get_size(self->tokens); i++) {
    Token *token = dlist_get_data_at(self->tokens, i);
    if (strcmp(token_get_current_node(token), node_id) == 0) {
      count++;
    }
  }
  return count;
  /*#endregion*/
}

/**
 * NEW: Generic function to evaluate simple expressions like 'var.name ==
 * "value"' Note: Uses strtok, which modifies the string, so a copy is required.
 */
int proins_evaluate_condition(T *self, const char *condition_expression) {
  /*#region*/
  // Expected format: variable.name == 'value'
  char expr[256];
  strncpy(expr, condition_expression, sizeof(expr) - 1);
  expr[sizeof(expr) - 1] = '\0';

  // 1. Extract variable name
  char *var_name = strtok(expr, " "); // Gets 'variable.name'
  // 2. Extract operator (skip '==')
  char *op = strtok(NULL, " "); // Gets '=='
  // 3. Extract target value (gets the part after the opening single quote)
  char *value_part = strtok(NULL, "\"");

  if (!var_name || !op || !value_part || strcmp(op, "==") != 0) {
    fprintf(stderr, "Warning: Invalid or unsupported expression format: %s\n",
            condition_expression);
    return 0;
  }

  // target_value now contains the required value (e.g., "SUCCESS")
  char *target_value = value_part;

  // Look up the actual value from the instance variables
  char *actual_value = proins_get_variable(self, var_name);

  if (actual_value && strcmp(actual_value, target_value) == 0) {
    return 1; // Condition met: Actual value equals target value
  }

  return 0; // Condition not met or variable missing
  /*#endregion*/
}

size_t proins_sizeof(void) {
  /*#region*/
  return sizeof(Proins);
  /*#endregion*/
}

int proins_get_id(T *self) {
  /*#region*/
  if (!self)
    return 0;
  return self->instance_id;
  /*#endregion*/
}

Token *proins_get_token_at(T *self, UINT index) {
  /*#region*/
  if (!self)
    return NULL;
  if (index > dlist_get_size(self->tokens) - 1 || index < 0)
    return NULL;
  return dlist_get_data_at(self->tokens, index);
  /*#endregion*/
}

Proins_Status proins_get_status(T *self) {
  /*#region*/
  if (!self)
    return PROINS_STATUS_UNDEFINED;
  return self->status;
  /*#endregion*/
}

int proins_set_status(T *self, Proins_Status value) {
  /*#region*/
  if (!self)
    return 1;
  if (self->status)
    self->status = value;
  return 0;
  /*#endregion*/
}

Prodef *proins_get_prodef(T *self) {
  /*#region*/
  if (!self)
    return NULL;
  return self->definition;
  /*#endregion*/
}

UINT proins_get_tokens_num(T *self) {
  /*#region*/
  if (!self)
    return -1;
  return dlist_get_size(self->tokens);
  /*#endregion*/
}

/**
 * Helper: Adds a token to the list of active nodes.
 */
void proins_add_token(T *self, Token *token) {
  /*#region*/
  JSON_Map *param = JSON_map_constructor(2);
  JSON_MAP_PUSH(param, .key = "current_node",
                .value = strdup(token_get_current_node(token)),
                .type = JSON_t_string);
  char *process_id = malloc(sizeof(char[50]));
  snprintf(process_id, 50, "%zu", token_get_process_id(token));
  JSON_MAP_PUSH(param, .key = "fk_process_id", .value = process_id,
                .type = JSON_t_string);
  Records *records =
      db_handle_request(g_conn, tokrepo_keys, tokrepo_add, param);
  JSON_Array *array = records_get_value(records);
  JSON_Map *map = array->get(array, 0).value;
  int *token_id = map->get(map, "id").value;
  token_set_id(token, *token_id);
  dlist_push_back(self->tokens, token);
  /*#endregion*/
}

/**
 * Helper: Removes a token at a given index and cleans up memory.
 */
void proins_remove_token(T *self, const char *node_id) {
  /*#region*/
  UINT size = dlist_get_size(self->tokens);
  for (UINT i = 0; i < size; i++) {
    Token *token = dlist_get_data_at(self->tokens, i);
    char *current_node_id = token_get_current_node(token);
    if (strcmp(current_node_id, node_id) == 0) {
      size_t id = token_get_id(token);
      JSON_Map *param = JSON_map_constructor(1);
      char *id_buffer = malloc(sizeof(char[50]));
      snprintf(id_buffer, 50, "%zu", id);
      JSON_MAP_PUSH(param, .key = "id", .value = id_buffer,
                    .type = JSON_t_string);
      db_handle_request(g_conn, tokrepo_keys, tokrepo_delete, param);
      return dlist_remove_at(self->tokens, i);
    }
  }
  /*#endregion*/
}

void proins_free(T *self) {
  /*#region*/
  dlist_free(self->tokens);
  for (UINT i = 0; i < self->num_vars; i++) {
    // TODO: free this
    //  free(self->variables[i]);
  }
  /*#endregion*/
}

void proins_status_to_string(T *self, char out[24]) {
  /*#region*/
  switch (self->status) {
  case PROINS_STATUS_RUNNING:
    snprintf(out, 24, "%s", "RUNNING");
    break;
  case PROINS_STATUS_COMPLETED:
    snprintf(out, 24, "%s", "COMPLETED");
    break;
  case PROINS_STATUS_CANCELLED:
    snprintf(out, 24, "%s", "CANCELLED");
    break;
  case PROINS_STATUS_UNDEFINED:
    snprintf(out, 24, "%s", "UNDEFINED");
    break;
  }
  /*#endregion*/
}

#include "process.h"
#include "dom.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern ProcessDefinition *g_process_definition;
static int evaluate_condition(ProcessInstance *instance,
                              const char *condition_expression);
/**
 * Helper: Safely retrieves an attribute value from an XmlElement.
 */
char *get_attribute_value(XmlElement *elem, const char *name) {
  /*#region*/
  if (!elem)
    return NULL;
  for (UINT i = 0; i < elem->num_attributes; i++) {
    if (strcmp(elem->attributes[i].name, name) == 0) {
      return elem->attributes[i].value;
    }
  }
  return NULL;
  /*#endregion*/
}

/**
 * Helper: Adds a token to the list of active nodes.
 */
static void add_token(ProcessInstance *instance, const char *node_id) {
  /*#region*/
  if (instance->num_active_tokens < MAX_ACTIVE_TOKENS) {
    instance->active_node_ids[instance->num_active_tokens++] = strdup(node_id);
  } else {
    fprintf(stderr, "Concurrency limit reached! Cannot add token for %s.\n",
            node_id);
  }
  /*#endregion*/
}

/**
 * Helper: Removes a token at a given index and cleans up memory.
 */
static void remove_token(ProcessInstance *instance, UINT index) {
  /*#region*/
  if (index < instance->num_active_tokens) {
    free(instance->active_node_ids[index]);
    // Shift remaining tokens left to fill the gap
    for (UINT i = index; i < instance->num_active_tokens - 1; i++) {
      instance->active_node_ids[i] = instance->active_node_ids[i + 1];
    }
    instance->num_active_tokens--;
  }
  /*#endregion*/
}

/**
 * Helper: Finds node by ID in the definition.
 */
static ExecutableNode *find_node_by_id(ProcessDefinition *def,
                                       const char *node_id) {
  /*#region*/
  for (UINT i = 0; i < def->num_nodes; i++) {
    if (strcmp(def->nodes[i]->id, node_id) == 0) {
      return def->nodes[i];
    }
  }
  return NULL;
  /*#endregion*/
}

/**
 * Helper: Converts BPMN element name to internal NodeType enum.
 */
NodeType get_node_type(const char *name) {
  /*#region*/
  if (strcmp(name, "bpmn:startEvent") == 0)
    return NODE_START_EVENT;
  if (strcmp(name, "bpmn:task") == 0)
    return NODE_TASK;
  if (strcmp(name, "bpmn:exclusiveGateway") == 0)
    return NODE_EXCLUSIVE_GATEWAY;
  if (strcmp(name, "bpmn:parallelGateway") == 0)
    return NODE_PARALLEL_GATEWAY;
  if (strcmp(name, "bpmn:endEvent") == 0)
    return NODE_END_EVENT;
  return NODE_UNKNOWN;
  /*#endregion*/
}

/**
 * Helper: Finds a specific flow by its targetRef.
 */
SequenceFlow *find_flow_by_target(ProcessDefinition *def,
                                  const char *target_ref) {
  /*#region*/
  for (UINT i = 0; i < def->num_flows; i++) {
    if (strcmp(def->flows[i]->target_ref, target_ref) == 0) {
      return def->flows[i];
    }
  }
  return NULL;
  /*#endregion*/
}

/**
 * Main extraction function: Converts DOM to Executable Process Model.
 * This is the crucial step of "compilation."
 */
ProcessDefinition *extract_process_model(XmlElement *root_elem) {
  /*#region*/
  if (!root_elem)
    return NULL;

  XmlElement *process_elem = NULL;
  for (UINT i = 0; i < root_elem->num_children; i++) {
    if (strcmp(root_elem->children[i]->name, "bpmn:process") == 0) {
      process_elem = root_elem->children[i];
      break;
    }
  }

  if (!process_elem) {
    fprintf(stderr, "Error: BPMN Process element not found.\n");
    return NULL;
  }

  ProcessDefinition *def =
      (ProcessDefinition *)calloc(1, sizeof(ProcessDefinition));
  if (!def) {
    perror("malloc def");
    return NULL;
  }
  def->id = strdup(get_attribute_value(process_elem, "id"));

  // First Pass: Extract all Nodes (Tasks, Gateways, Events) and Flows
  // The total number of children should be 21 (11 Nodes + 10 Flows)
  for (UINT i = 0; i < process_elem->num_children; i++) {
    XmlElement *child = process_elem->children[i];
    const char *name = child->name;

    if (get_node_type(name) != NODE_UNKNOWN) {
      // It's a flow object (Node)
      ExecutableNode *node =
          (ExecutableNode *)calloc(1, sizeof(ExecutableNode));
      if (!node)
        continue;
      node->id = strdup(get_attribute_value(child, "id"));
      node->name = strdup(get_attribute_value(child, "name")
                              ? get_attribute_value(child, "name")
                              : node->id);
      node->type = get_node_type(name);

      if (node->type == NODE_START_EVENT) {
        // FIX: Create a distinct copy of the node->id to avoid double free
        def->start_node_id = strdup(node->id);
      }

      if (def->num_nodes < MAX_PROCESS_NODES) {
        def->nodes[def->num_nodes++] = node;
      } else {
        fprintf(stderr, "Node limit exceeded.\n");
        free(node->id);
        free(node->name);
        free(node);
      }
    } else if (strcmp(name, "bpmn:sequenceFlow") == 0) {
      // It's an Edge (Sequence Flow)
      SequenceFlow *flow = (SequenceFlow *)calloc(1, sizeof(SequenceFlow));
      if (!flow)
        continue;
      flow->id = strdup(get_attribute_value(child, "id"));
      flow->source_ref = strdup(get_attribute_value(child, "sourceRef"));
      flow->target_ref = strdup(get_attribute_value(child, "targetRef"));

      // Try to extract condition expression (nested element)
      if (child->num_children > 0 &&
          strcmp(child->children[0]->name, "bpmn:conditionExpression") == 0) {
        XmlElement *condition_elem = child->children[0];
        if (condition_elem->content) {
          flow->condition_expression = strdup(condition_elem->content);
        } else {
          flow->condition_expression = NULL;
        }
      } else {
        flow->condition_expression = NULL;
      }

      if (def->num_flows < MAX_PROCESS_FLOWS) {
        def->flows[def->num_flows++] = flow;
      } else {
        fprintf(stderr, "Flow limit exceeded.\n");
        free(flow->id);
        free(flow->source_ref);
        free(flow->target_ref);
        free(flow);
      }
    }
  }

  // Second Pass: Link Nodes to their Outgoing Flows (Build the Graph Adjacency
  // List)
  for (UINT i = 0; i < def->num_nodes; i++) {
    ExecutableNode *node = def->nodes[i];
    for (UINT j = 0; j < def->num_flows; j++) {
      SequenceFlow *flow = def->flows[j];
      if (strcmp(node->id, flow->source_ref) == 0) {
        if (node->num_outgoing < MAX_FLOWS_PER_NODE) {
          node->outgoing_flows[node->num_outgoing++] = flow;
        }
      }
    }
  }

  return def;
  /*#endregion*/
}

/**
 * Helper: Sets a process variable in the instance's case file.
 */
void set_process_variable(ProcessInstance *instance, const char *key,
                          const char *value) {
  /*#region*/
  // Attempt to find existing variable
  for (UINT i = 0; i < instance->num_vars; i++) {
    if (strcmp(instance->variables[i].key, key) == 0) {
      // Update existing value (free old value first)
      free(instance->variables[i].value);
      instance->variables[i].value = strdup(value);
      return;
    }
  }

  // Create new variable
  if (instance->num_vars < MAX_PROCESS_VARS) {
    instance->variables[instance->num_vars].key = strdup(key);
    instance->variables[instance->num_vars].value = strdup(value);
    instance->num_vars++;
  } else {
    fprintf(stderr, "Variable limit exceeded for instance %d. Skipping %s.\n",
            instance->instance_id, key);
  }
  /*#endregion*/
}

/**
 * Helper: Gets a process variable from the instance's case file.
 */
char *get_process_variable(ProcessInstance *instance, const char *key) {
  /*#region*/
  for (UINT i = 0; i < instance->num_vars; i++) {
    if (strcmp(instance->variables[i].key, key) == 0) {
      return instance->variables[i].value;
    }
  }
  return NULL;
  /*#endregion*/
}

/**
 * Starts a new process instance.
 */
ProcessInstance *Engine_Start(ProcessDefinition *def) {
  /*#region*/
  if (!def || !def->start_node_id) {
    fprintf(stderr, "Engine Error: Cannot start process. Definition or Start "
                    "Node missing.\n");
    return NULL;
  }

  ProcessInstance *instance =
      (ProcessInstance *)calloc(1, sizeof(ProcessInstance));
  if (!instance) {
    perror("malloc instance");
    return NULL;
  }

  instance->instance_id = rand() % 1000 + 100; // Generate a simple ID
  instance->definition = def;
  instance->status = strdup("RUNNING");
  // Initial state: Start node is the first active token
  add_token(instance, def->start_node_id);

  printf("--> Engine: Instance #%d started. Initial Token: %s.\n",
         instance->instance_id, instance->active_node_ids[0]);

  return instance;
  /*#endregion*/
}

/**
 * Advances the process instance by one step (token movement).
 * This function now iterates through ALL active tokens.
 * It returns the number of tokens successfully processed (0 means stuck or
 * finished).
 */
int Engine_Advance(ProcessInstance *instance) {
  /*#region*/
  if (strcmp(instance->status, "RUNNING") != 0) {
    printf("Instance #%d is %s. Cannot advance.\n", instance->instance_id,
           instance->status);
    return 0;
  }

  // If there are no tokens, the process is likely complete (Simple Join Logic
  // Check)
  if (instance->num_active_tokens == 0) {
    // This is where a complex JOIN check would go. For simplicity, we assume
    // no active tokens means the process is finished/waiting for a start.
    free(instance->status);
    instance->status = strdup("COMPLETED");
    printf("--> Engine: Process #%d finished successfully.\n",
           instance->instance_id);
    return 1;
  }

  int tokens_moved = 0;
  UINT i = 0; // Use manual index for safe token removal

  while (i < instance->num_active_tokens) {
    const char *current_node_id = instance->active_node_ids[i];
    ExecutableNode *current_node =
        find_node_by_id(instance->definition, current_node_id);

    if (!current_node) {
      fprintf(
          stderr,
          "Engine Error: Token points to unknown Node ID %s. Removing token.\n",
          current_node_id);
      remove_token(instance, i);
      continue; // Check the next token
    }

    printf("\n--> Executing Token at Node: %s (Type: %d)\n", current_node->name,
           current_node->type);

    if (current_node->type == NODE_END_EVENT) {
      // Token reached an end event. Consume the token.
      printf("  -> Token consumed at End Event.\n");
      remove_token(instance, i);
      tokens_moved++;
      continue; // Check the next token
    }

    // Determine the next node(s)
    SequenceFlow *next_flow = NULL;
    UINT flows_to_follow = 0;

    if (current_node->type == NODE_PARALLEL_GATEWAY) {
      // PARALLEL SPLIT (FORK)
      printf("  -> Gateway (Parallel Split): Forking execution.\n");
      flows_to_follow = current_node->num_outgoing;

    } else if (current_node->type == NODE_EXCLUSIVE_GATEWAY) {
      // EXCLUSIVE GATEWAY (Decision)
      for (UINT j = 0; j < current_node->num_outgoing; j++) {
        SequenceFlow *flow = current_node->outgoing_flows[j];

        if (flow->condition_expression &&
            evaluate_condition(instance, flow->condition_expression)) {
          next_flow = flow;
          flows_to_follow = 1;
          break;
        } else if (!flow->condition_expression) {
          // Default path (should only be one if others are conditional)
          next_flow = flow;
          flows_to_follow = 1;
          // Do not break yet, let it check other conditional paths first
          // (though this is simplified)
        }
      }
      if (flows_to_follow == 0 && next_flow)
        flows_to_follow = 1; // Pick the default if it was found

    } else {
      // Simple Task/Event (Sequential)
      if (current_node->num_outgoing == 1) {
        next_flow = current_node->outgoing_flows[0];
        flows_to_follow = 1;
      }
    }

    // --- Apply Transitions ---

    if (flows_to_follow > 0) {
      // 1. Consume the current token
      remove_token(instance, i);
      tokens_moved++;

      if (current_node->type == NODE_PARALLEL_GATEWAY) {
        // Add all outgoing tokens (Fork)
        for (UINT j = 0; j < current_node->num_outgoing; j++) {
          SequenceFlow *flow = current_node->outgoing_flows[j];
          printf("  -> Spawning Token %u into Node ID: %s.\n", j + 1,
                 flow->target_ref);
          add_token(instance, flow->target_ref);
        }
      } else if (next_flow) {
        // Add the single next token (Sequential or Exclusive)
        printf("  -> Transition to Node ID: %s.\n", next_flow->target_ref);
        add_token(instance, next_flow->target_ref);
      }

      // Do not increment i, as a token was removed and the list shifted.
      continue;

    } else {
      // Stuck or waiting (No valid outgoing flow from Gateway, or waiting on a
      // join)
      i++; // Move to the next token
    }
  }

  // After processing all tokens, check if we need to set status to COMPLETED
  if (instance->num_active_tokens == 0 && tokens_moved > 0) {
    free(instance->status);
    instance->status = strdup("COMPLETED");
    printf("\n--> Engine: Process #%d finished successfully.\n",
           instance->instance_id);
  }

  return tokens_moved;
  /*#endregion*/
}

/**
 * NEW: Generic function to evaluate simple expressions like 'var.name ==
 * "value"' Note: Uses strtok, which modifies the string, so a copy is required.
 */
int evaluate_condition(ProcessInstance *instance,
                       const char *condition_expression) {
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
  char *actual_value = get_process_variable(instance, var_name);

  if (actual_value && strcmp(actual_value, target_value) == 0) {
    return 1; // Condition met: Actual value equals target value
  }

  return 0; // Condition not met or variable missing
  /*#endregion*/
}

void free_process_definition(ProcessDefinition *def) {
  /*#region*/
  if (!def)
    return;

  free(def->id);
  free(def->start_node_id); // This is usually a pointer copy from node ID, so
                            // must be freed

  for (UINT i = 0; i < def->num_nodes; i++) {
    ExecutableNode *node = def->nodes[i];
    if (node) {
      free(node->id);
      free(node->name);
      free(node);
    }
  }

  for (UINT i = 0; i < def->num_flows; i++) {
    SequenceFlow *flow = def->flows[i];
    if (flow) {
      free(flow->id);
      free(flow->source_ref);
      free(flow->target_ref);
      free(flow->condition_expression);
      free(flow);
    }
  }

  free(def);
  /*#endregion*/
}

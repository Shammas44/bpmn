// #include "process.h"
// #include "xdom.h"
// #include <assert.h>
// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>

// extern ProcessDefinition *g_process_definition;

// int evaluate_condition(ProcessInstance *instance,
//                        const char *condition_expression);
// /**
//  * Helper: Safely retrieves an attribute value from an XmlElement.
//  */
// char *get_attribute_value(XmlElement *elem, const char *name) {
//   /*#region*/
//   if (!elem)
//     return NULL;
//   for (UINT i = 0; i < elem->num_attributes; i++) {
//     if (strcmp(elem->attributes[i].name, name) == 0) {
//       return elem->attributes[i].value;
//     }
//   }
//   return NULL;
//   /*#endregion*/
// }

// /**
//  * Helper: Finds node by ID in the definition.
//  */
// ExecutableNode *find_node_by_id(ProcessDefinition *def, const char *node_id) {
//   /*#region*/
//   for (UINT i = 0; i < def->num_nodes; i++) {
//     if (strcmp(def->nodes[i]->id, node_id) == 0) {
//       return def->nodes[i];
//     }
//   }
//   return NULL;
//   /*#endregion*/
// }

// /**
//  * Helper: Converts BPMN element name to internal NodeType enum.
//  */
// NodeType get_node_type(const char *name) {
//   /*#region*/
//   if (strcmp(name, "bpmn:startEvent") == 0)
//     return NODE_START_EVENT;
//   if (strcmp(name, "bpmn:task") == 0)
//     return NODE_TASK;
//   if (strcmp(name, "bpmn:exclusiveGateway") == 0)
//     return NODE_EXCLUSIVE_GATEWAY;
//   if (strcmp(name, "bpmn:parallelGateway") == 0)
//     return NODE_PARALLEL_GATEWAY;
//   if (strcmp(name, "bpmn:endEvent") == 0)
//     return NODE_END_EVENT;
//   return NODE_UNKNOWN;
//   /*#endregion*/
// }

// /**
//  * Helper: Finds a specific flow by its targetRef.
//  */
// SequenceFlow *find_flow_by_target(ProcessDefinition *def,
//                                   const char *target_ref) {
//   /*#region*/
//   for (UINT i = 0; i < def->num_flows; i++) {
//     if (strcmp(def->flows[i]->target_ref, target_ref) == 0) {
//       return def->flows[i];
//     }
//   }
//   return NULL;
//   /*#endregion*/
// }

// /**
//  * Main extraction function: Converts DOM to Executable Process Model.
//  * This is the crucial step of "compilation."
//  */
// ProcessDefinition *extract_process_model(XmlElement *root_elem) {
//   /*#region*/
//   if (!root_elem)
//     return NULL;

//   XmlElement *process_elem = NULL;
//   for (UINT i = 0; i < root_elem->num_children; i++) {
//     if (strcmp(root_elem->children[i]->name, "bpmn:process") == 0) {
//       process_elem = root_elem->children[i];
//       break;
//     }
//   }

//   if (!process_elem) {
//     fprintf(stderr, "Error: BPMN Process element not found.\n");
//     return NULL;
//   }

//   ProcessDefinition *def =
//       (ProcessDefinition *)calloc(1, sizeof(ProcessDefinition));
//   if (!def) {
//     perror("malloc def");
//     return NULL;
//   }
//   def->id = strdup(get_attribute_value(process_elem, "id"));

//   // First Pass: Extract all Nodes (Tasks, Gateways, Events) and Flows
//   // The total number of children should be 21 (11 Nodes + 10 Flows)
//   for (UINT i = 0; i < process_elem->num_children; i++) {
//     XmlElement *child = process_elem->children[i];
//     const char *name = child->name;

//     if (get_node_type(name) != NODE_UNKNOWN) {
//       // It's a flow object (Node)
//       ExecutableNode *node =
//           (ExecutableNode *)calloc(1, sizeof(ExecutableNode));
//       if (!node)
//         continue;
//       node->id = strdup(get_attribute_value(child, "id"));
//       node->name = strdup(get_attribute_value(child, "name")
//                               ? get_attribute_value(child, "name")
//                               : node->id);
//       node->type = get_node_type(name);

//       if (node->type == NODE_START_EVENT) {
//         // FIX: Create a distinct copy of the node->id to avoid double free
//         def->start_node_id = strdup(node->id);
//       }

//       if (def->num_nodes < MAX_PROCESS_NODES) {
//         def->nodes[def->num_nodes++] = node;
//       } else {
//         fprintf(stderr, "Node limit exceeded.\n");
//         free(node->id);
//         free(node->name);
//         free(node);
//       }
//     } else if (strcmp(name, "bpmn:sequenceFlow") == 0) {
//       // It's an Edge (Sequence Flow)
//       SequenceFlow *flow = (SequenceFlow *)calloc(1, sizeof(SequenceFlow));
//       if (!flow)
//         continue;
//       flow->id = strdup(get_attribute_value(child, "id"));
//       flow->source_ref = strdup(get_attribute_value(child, "sourceRef"));
//       flow->target_ref = strdup(get_attribute_value(child, "targetRef"));

//       // Try to extract condition expression (nested element)
//       if (child->num_children > 0 &&
//           strcmp(child->children[0]->name, "bpmn:conditionExpression") == 0) {
//         XmlElement *condition_elem = child->children[0];
//         if (condition_elem->content) {
//           flow->condition_expression = strdup(condition_elem->content);
//         } else {
//           flow->condition_expression = NULL;
//         }
//       } else {
//         flow->condition_expression = NULL;
//       }

//       if (def->num_flows < MAX_PROCESS_FLOWS) {
//         def->flows[def->num_flows++] = flow;
//       } else {
//         fprintf(stderr, "Flow limit exceeded.\n");
//         free(flow->id);
//         free(flow->source_ref);
//         free(flow->target_ref);
//         free(flow);
//       }
//     }
//   }

//   // Second Pass: Link Nodes to their Outgoing Flows (Build the Graph Adjacency
//   // List)
//   for (UINT i = 0; i < def->num_nodes; i++) {
//     ExecutableNode *node = def->nodes[i];
//     for (UINT j = 0; j < def->num_flows; j++) {
//       SequenceFlow *flow = def->flows[j];
//       if (strcmp(node->id, flow->source_ref) == 0) {
//         if (node->num_outgoing < MAX_FLOWS_PER_NODE) {
//           node->outgoing_flows[node->num_outgoing++] = flow;
//         }
//       }
//     }
//   }

//   return def;
//   /*#endregion*/
// }

// /**
//  * Helper: Sets a process variable in the instance's case file.
//  */
// void set_process_variable(ProcessInstance *instance, const char *key,
//                           const char *value) {
//   /*#region*/
//   // Attempt to find existing variable
//   for (UINT i = 0; i < instance->num_vars; i++) {
//     if (strcmp(instance->variables[i].key, key) == 0) {
//       // Update existing value (free old value first)
//       free(instance->variables[i].value);
//       instance->variables[i].value = strdup(value);
//       return;
//     }
//   }

//   // Create new variable
//   if (instance->num_vars < MAX_PROCESS_VARS) {
//     instance->variables[instance->num_vars].key = strdup(key);
//     instance->variables[instance->num_vars].value = strdup(value);
//     instance->num_vars++;
//   } else {
//     fprintf(stderr, "Variable limit exceeded for instance %d. Skipping %s.\n",
//             instance->instance_id, key);
//   }
//   /*#endregion*/
// }

// /**
//  * Helper: Gets a process variable from the instance's case file.
//  */
// char *get_process_variable(ProcessInstance *instance, const char *key) {
//   /*#region*/
//   for (UINT i = 0; i < instance->num_vars; i++) {
//     if (strcmp(instance->variables[i].key, key) == 0) {
//       return instance->variables[i].value;
//     }
//   }
//   return NULL;
//   /*#endregion*/
// }

// /**
//  * Helper: Counts the number of incoming flows for a given node ID.
//  */
// UINT count_incoming_flows(ProcessDefinition *def, const char *node_id) {
//   /*#region*/
//   UINT count = 0;
//   for (UINT i = 0; i < def->num_flows; i++) {
//     if (strcmp(def->flows[i]->target_ref, node_id) == 0) {
//       count++;
//     }
//   }
//   return count;
//   /*#endregion*/
// }

// /**
//  * Helper: Counts the number of active tokens currently sitting at a given node
//  * ID.
//  */
// UINT count_tokens_at_node(ProcessInstance *instance,
//                                  const char *node_id) {
//   /*#region*/
//   UINT count = 0;
//   for (UINT i = 0; i < instance->num_active_tokens; i++) {
//     if (strcmp(instance->active_node_ids[i], node_id) == 0) {
//       count++;
//     }
//   }
//   return count;
//   /*#endregion*/
// }

// /**
//  * NEW: Generic function to evaluate simple expressions like 'var.name ==
//  * "value"' Note: Uses strtok, which modifies the string, so a copy is required.
//  */
// int evaluate_condition(ProcessInstance *instance,
//                        const char *condition_expression) {
//   /*#region*/
//   // Expected format: variable.name == 'value'
//   char expr[256];
//   strncpy(expr, condition_expression, sizeof(expr) - 1);
//   expr[sizeof(expr) - 1] = '\0';

//   // 1. Extract variable name
//   char *var_name = strtok(expr, " "); // Gets 'variable.name'
//   // 2. Extract operator (skip '==')
//   char *op = strtok(NULL, " "); // Gets '=='
//   // 3. Extract target value (gets the part after the opening single quote)
//   char *value_part = strtok(NULL, "\"");

//   if (!var_name || !op || !value_part || strcmp(op, "==") != 0) {
//     fprintf(stderr, "Warning: Invalid or unsupported expression format: %s\n",
//             condition_expression);
//     return 0;
//   }

//   // target_value now contains the required value (e.g., "SUCCESS")
//   char *target_value = value_part;

//   // Look up the actual value from the instance variables
//   char *actual_value = get_process_variable(instance, var_name);

//   if (actual_value && strcmp(actual_value, target_value) == 0) {
//     return 1; // Condition met: Actual value equals target value
//   }

//   return 0; // Condition not met or variable missing
//   /*#endregion*/
// }

// void free_process_definition(ProcessDefinition *def) {
//   /*#region*/
//   if (!def)
//     return;

//   free(def->id);
//   free(def->start_node_id); // This is usually a pointer copy from node ID, so
//                             // must be freed

//   for (UINT i = 0; i < def->num_nodes; i++) {
//     ExecutableNode *node = def->nodes[i];
//     if (node) {
//       free(node->id);
//       free(node->name);
//       free(node);
//     }
//   }

//   for (UINT i = 0; i < def->num_flows; i++) {
//     SequenceFlow *flow = def->flows[i];
//     if (flow) {
//       free(flow->id);
//       free(flow->source_ref);
//       free(flow->target_ref);
//       free(flow->condition_expression);
//       free(flow);
//     }
//   }

//   free(def);
//   /*#endregion*/
// }

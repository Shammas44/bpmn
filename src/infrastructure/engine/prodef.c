#include "prodef.h"
#include "memd/print.h"
#include "execnode.h"
#include "seqflow.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define T Prodef
#define MAX_PROCESS_NODES 64
#define MAX_FLOWS_PER_NODE 4
#define MAX_PROCESS_FLOWS 64

typedef struct T {
  char id[PRODEF_ID_LENGTH];
  Execnode *nodes[MAX_PROCESS_NODES];
  UINT num_nodes;
  Seqflow *flows[MAX_PROCESS_FLOWS];
  UINT num_flows;
  char start_node_id[PRODEF_START_NODE_ID_LENGTH];
} T;

/**
 * Helper: Safely retrieves an attribute value from an XmlElement.
 */
static char *get_attribute_value(XmlElement *elem, const char *name) {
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
 * Helper: Converts BPMN element name to internal NodeType enum.
 */
static Execnode_type get_node_type(const char *name) {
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
 * Helper: Counts the number of incoming flows for a given node ID.
 */
UINT prodef_count_incoming_flows(T *self, const char *node_id) {
  /*#region*/
  UINT count = 0;
  for (UINT i = 0; i < self->num_flows; i++) {
    if (strcmp(seqflow_get_target_ref(self->flows[i]), node_id) == 0) {
      count++;
    }
  }
  return count;
  /*#endregion*/
}

/**
 * Main extraction function: Converts DOM to Executable Process Model.
 * This is the crucial step of "compilation."
 */
T *prodef_new(XmlElement *root) {
  /*#region*/
  if (!root)
    return NULL;

  XmlElement *process_elem = NULL;
  for (UINT i = 0; i < root->num_children; i++) {
    if (strcmp(root->children[i]->name, "bpmn:process") == 0) {
      process_elem = root->children[i];
      break;
    }
  }

  if (!process_elem) {
    fprintf(stderr, "Error: BPMN Process element not found.\n");
    return NULL;
  }

  T *def = (T *)calloc(1, sizeof(T));
  if (!def) {
    perror("malloc def");
    return NULL;
  }

  common_string_setter(def, def->id, get_attribute_value(process_elem, "id"),
                PRODEF_ID_LENGTH);

  // First Pass: Extract all Nodes (Tasks, Gateways, Events) and Flows
  // The total number of children should be 21 (11 Nodes + 10 Flows)
  for (UINT i = 0; i < process_elem->num_children; i++) {
    XmlElement *child = process_elem->children[i];
    const char *name = child->name;

    if (get_node_type(name) != NODE_UNKNOWN) {
      // It's a flow object (Node)
      Execnode *node = execnode_new(get_node_type(name));
      if (!node)
        continue;
      execnode_set_id(node, get_attribute_value(child, "id"));
      execnode_set_name(node, get_attribute_value(child, "name")
                                  ? get_attribute_value(child, "name")
                                  : execnode_get_id(node));

      if (execnode_get_type(node) == NODE_START_EVENT) {
        // FIX: Create a distinct copy of the node->id to avoid double free
        common_string_setter(def, def->start_node_id, execnode_get_id(node),
                      PRODEF_START_NODE_ID_LENGTH);
      }

      if (def->num_nodes < MAX_PROCESS_NODES) {
        def->nodes[def->num_nodes++] = node;
      } else {
        fprintf(stderr, "Node limit exceeded.\n");
        execnode_free(node);
      }
    } else if (strcmp(name, "bpmn:sequenceFlow") == 0) {
      // It's an Edge (Sequence Flow)
      Seqflow *flow = seqflow_new();
      if (!flow)
        continue;
      seqflow_set_id(flow, get_attribute_value(child, "id"));
      seqflow_set_source_ref(flow, get_attribute_value(child, "sourceRef"));
      seqflow_set_target_ref(flow, get_attribute_value(child, "targetRef"));

      // Try to extract condition expression (nested element)
      if (child->num_children > 0 &&
          strcmp(child->children[0]->name, "bpmn:conditionExpression") == 0) {
        XmlElement *condition_elem = child->children[0];
        if (condition_elem->content) {
          seqflow_set_condition_expression(flow, condition_elem->content);
        } else {
          seqflow_set_condition_expression(flow, NULL);
        }
      } else {
        seqflow_set_condition_expression(flow, NULL);
      }

      if (def->num_flows < MAX_PROCESS_FLOWS) {
        def->flows[def->num_flows++] = flow;
      } else {
        fprintf(stderr, "Flow limit exceeded.\n");
        seqflow_free(flow);
      }
    }
  }

  // Second Pass: Link Nodes to their Outgoing Flows (Build the Graph Adjacency
  // List)
  for (UINT i = 0; i < def->num_nodes; i++) {
    Execnode *node = def->nodes[i];
    for (UINT j = 0; j < def->num_flows; j++) {
      Seqflow *flow = def->flows[j];
      if (strcmp(execnode_get_id(node), seqflow_get_source_ref(flow)) == 0) {
        if (execnode_get_num_outgoing(node) < MAX_FLOWS_PER_NODE) {
          execnode_add_outgoing_flow(node, flow);
        }
      }
    }
  }

  return def;
  /*#endregion*/
}

void prodef_free(T *self) {
  /*#region*/
  if (!self)
    return;

  for (UINT i = 0; i < self->num_nodes; i++) {
    Execnode *node = self->nodes[i];
    if (node) {
      execnode_free(node);
    }
  }

  for (UINT i = 0; i < self->num_flows; i++) {
    Seqflow *flow = self->flows[i];
    if (flow) {
      seqflow_free(flow);
    }
  }

  free(self);
  /*#endregion*/
}

char *prodef_get_start_node_id(T *self) {
  /*#region*/
  if (!self)
    return NULL;
  return self->start_node_id;
  /*#endregion*/
}

/**
 * Helper: Finds node by ID in the definition.
 */
Execnode *prodef_find_node_by_id(T *self, const char *node_id) {
  /*#region*/
  for (UINT i = 0; i < self->num_nodes; i++) {
    if (strcmp(execnode_get_id(self->nodes[i]), node_id) == 0) {
      return self->nodes[i];
    }
  }
  return NULL;
  /*#endregion*/
}

char *prodef_get_id(T *self) {
  /*#region*/
  if (!self)
    return NULL;
  return self->id;
  /*#endregion*/
}

UINT prodef_get_num_nodes(T *self) {
  /*#region*/
  if (!self)
    return 0;
  return self->num_nodes;
  /*#endregion*/
}
UINT prodef_get_num_flows(T *self) {
  /*#region*/
  if (!self)
    return 0;
  return self->num_flows;
  /*#endregion*/
}

/**
 * Helper: Finds a specific flow by its targetRef.
 */
Seqflow *prodef_find_flow_by_target(T *self, const char *target_ref) {
  /*#region*/
  for (UINT i = 0; i < self->num_flows; i++) {
    if (strcmp(seqflow_get_target_ref(self->flows[i]), target_ref) == 0) {
      return self->flows[i];
    }
  }
  return NULL;
  /*#endregion*/
}

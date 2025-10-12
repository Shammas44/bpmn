#ifndef _PROCESS_H_INCLUDED
#define _PROCESS_H_INCLUDED
#include "dom.h"
#include <time.h>

#define MAX_PROCESS_NODES 64
#define MAX_FLOWS_PER_NODE 4
#define MAX_PROCESS_FLOWS 64
#define MAX_PROCESS_VARS 16
#define MAX_ACTIVE_TOKENS 16

// A. Executable Node Types
typedef enum {
  NODE_START_EVENT,
  NODE_TASK,
  NODE_EXCLUSIVE_GATEWAY,
  NODE_PARALLEL_GATEWAY,
  NODE_END_EVENT,
  NODE_UNKNOWN
} NodeType;

// B. Sequence Flow (Edge)
typedef struct {
  char *id;
  char *source_ref;
  char *target_ref;
  char *condition_expression; // e.g., "payment.status == 'SUCCESS'"
} SequenceFlow;

// C. Executable Node (Vertex)
typedef struct {
  char *id;
  NodeType type;
  char *name;
  SequenceFlow *outgoing_flows[MAX_FLOWS_PER_NODE]; // Pointers to flow objects
  UINT num_outgoing;
} ExecutableNode;

// D. Process Definition (The compiled model graph)
typedef struct {
  char *id;
  ExecutableNode *nodes[MAX_PROCESS_NODES];
  UINT num_nodes;
  SequenceFlow *flows[MAX_PROCESS_FLOWS];
  UINT num_flows;
  char *start_node_id;
} ProcessDefinition;

// E. Process Variables (Case File Data)
typedef struct {
  char *key;
  char *value;
} ProcessVariable;

// F. Process Instance (The runtime state)
typedef struct {
    int instance_id;
    char *active_node_ids[MAX_ACTIVE_TOKENS];
    UINT num_active_tokens; 
    char *status; // e.g., "RUNNING", "COMPLETED", "CANCELED"
    ProcessVariable variables[MAX_PROCESS_VARS];
    UINT num_vars;
    ProcessDefinition *definition;
} ProcessInstance;

ProcessInstance *Engine_Start(ProcessDefinition *def);
ProcessDefinition *extract_process_model(XmlElement *root_elem);
int Engine_Advance(ProcessInstance *instance);
void set_process_variable(ProcessInstance *instance, const char *key,
                          const char *value);
void free_process_definition(ProcessDefinition *def);
#endif

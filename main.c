#include "dom.h"
#include "process.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

ProcessDefinition *g_process_definition = NULL;

void Engine_Simulate(ProcessDefinition *def) {
  // 1. Start a New Instance
  ProcessInstance *order_instance = Engine_Start(def);
  if (!order_instance)
    return;

  // 2. Initial Setup: Set some variables
  set_process_variable(order_instance, "order.id", "XYZ-456");
  set_process_variable(order_instance, "payment.status",
                       "PENDING"); // Initial status
  set_process_variable(order_instance, "inventory.status", "READY");

  printf("\n--- Start Process Execution ---\n");

  // --- Step 1: Start Event -> Process Payment Task ---
  Engine_Advance(order_instance);

  // --- Step 2: Process Payment Task -> Exclusive Gateway ---
  Engine_Advance(order_instance);

  // --- Step 3: Exclusive Gateway Evaluation (Conditional Logic) ---
  printf("\n--- External Service Mock: Payment successful ---\n");
  set_process_variable(order_instance, "payment.status", "SUCCESS");

  Engine_Advance(order_instance);

  // --- Step 4: Ship Order Task -> PARALLEL SPLIT ---
  Engine_Advance(order_instance);

  // --- Step 5: Parallel Split forks execution (Two tokens active) ---
  Engine_Advance(order_instance);

  // --- Step 6: Execute parallel tasks (T1 and T2 run simultaneously) ---
  // T1: Update Status -> End
  // T2: Notify Customer -> End
  Engine_Advance(order_instance);

  // --- Process should now complete (End Event consumed the tokens) ---
  Engine_Advance(order_instance);

  printf("\n--- Final State ---\n");
  printf("Number of Active Tokens: %u\n", order_instance->num_active_tokens);
  printf("Instance Status: %s\n", order_instance->status);

  // Cleanup Instance
  for (UINT i = 0; i < order_instance->num_active_tokens; i++) {
    free(order_instance->active_node_ids[i]);
  }
  free(order_instance->status);
  for (UINT i = 0; i < order_instance->num_vars; i++) {
    free(order_instance->variables[i].key);
    free(order_instance->variables[i].value);
  }
  free(order_instance);
}

int main(int argc, const char *argv[]) {
  (void)(argc);
  XmlElement *root_element = xmlToDom((char *)argv[1]);
  if (root_element) {
    g_process_definition = extract_process_model(root_element);

    if (g_process_definition) {
      printf("--- Process Definition Extracted ---\n");
      printf("--- Definition ID: %s | Nodes: %u | Flows: %u\n",
             g_process_definition->id, g_process_definition->num_nodes,
             g_process_definition->num_flows);

      // 3. Engine Simulation
      Engine_Simulate(g_process_definition);
    } else {
      fprintf(stderr,
              "Error: Failed to extract process definition from DOM.\n");
    }

    // Clean up memory
    free_dom_tree(root_element);
    if (g_process_definition) {
      free_process_definition(g_process_definition);
    }

  } else {
    printf("Failed to build DOM tree. Cannot proceed with execution.\n");
  }
  return 0;
}

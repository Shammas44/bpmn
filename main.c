#include "xmlDomTree.h"
#include "process.h"
#include "engine.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define BUFFER_MAXLEN 10024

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

  printf("\n--- Start Process Execution ---\n");

  // --- Step 1: Start Event -> Process Payment Task ---
  // (Moves token to Activity_ProcessPayment)
  Engine_Advance(order_instance);

  // --- Step 2: Process Payment Task -> Exclusive Gateway ---
  // (Moves token to Gateway_PaymentSuccessful)
  Engine_Advance(order_instance);

  // --- Step 3 (Wait): Exclusive Gateway attempts to advance, fails, token
  // waits. NOTE: This call logs the first 'Payment Success?' execution attempt.
  Engine_Advance(order_instance);

  // --- Step 4 (Trigger): External Service Mock sets variable ---
  printf("\n--- External Service Mock: Payment successful ---\n");
  set_process_variable(order_instance, "payment.status", "SUCCESS");

  // --- Step 5 (Advance): Exclusive Gateway succeeds -> Ship Order Task ---
  Engine_Advance(order_instance);

  // --- Step 6: Ship Order Task -> PARALLEL SPLIT (Fork) ---
  Engine_Advance(order_instance);

  // --- Step 7: Parallel Split forks execution (Two tokens active:
  // A_UpdateStatus, B_NotifyCustomer) --- (Token moves to
  // Activity_A_UpdateStatus and Activity_B_NotifyCustomer)
  Engine_Advance(order_instance);

  // --- Step 8: Execute parallel tasks (T1 and T2 run) -> Tokens move to JOIN
  // Gateway --- (Both parallel tasks execute and move their respective tokens
  // to Gateway_Parallel_Join)
  Engine_Advance(order_instance);

  // --- Step 9: Parallel Join (Merge) ---
  // (Two tokens are merged into ONE token at Event_OrderComplete)
  Engine_Advance(order_instance);

  // --- Step 10: Final Step -> End Event consumed the single merged token ---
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
  FILE *stream = fopen((char*)argv[1], "r");
  char buffer[BUFFER_MAXLEN];
  fread(&buffer, sizeof(char), BUFFER_MAXLEN, stream);
  fclose(stream);
  buffer[BUFFER_MAXLEN - 1] = '\0'; // Ensure termination
  fclose(stream);

  XmlElement *root_element = xmlToDom(buffer);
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

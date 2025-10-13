#include "xml_dom.h"
#include "process.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
  if (strcmp(instance->status, "RUNNING") != 0) {
    printf("Instance #%d is %s. Cannot advance.\n", instance->instance_id,
           instance->status);
    return 0;
  }

  if (instance->num_active_tokens == 0) {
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
      printf("  -> Token consumed at End Event.\n");
      remove_token(instance, i);
      tokens_moved++;
      continue; // Check the next token
    }

    // Determine the next node(s)
    SequenceFlow *next_flow = NULL;
    UINT flows_to_follow = 0;

    if (current_node->type == NODE_PARALLEL_GATEWAY) {
      UINT incoming_count =
          count_incoming_flows(instance->definition, current_node_id);

      if (incoming_count <= 1) {
        // PARALLEL SPLIT (FORK)
        printf("  -> Gateway (Parallel Split): Forking execution.\n");
        flows_to_follow = current_node->num_outgoing;

      } else {
        // PARALLEL JOIN (MERGE) - Checks for synchronization

        // Count how many tokens are currently sitting at this join gateway
        // (including the current one at index 'i')
        UINT tokens_at_join = count_tokens_at_node(instance, current_node_id);

        printf("  -> Gateway (Parallel Join): Required tokens: %u, Current "
               "tokens: %u.\n",
               incoming_count, tokens_at_join);

        if (tokens_at_join >= incoming_count) {
          // Synchronization complete! Merge and advance one token.
          printf("  -> Synchronization successful. Consuming ALL %u tokens at "
                 "join and advancing ONE.\n",
                 incoming_count);

          // --- Safer removal loop for Parallel Join ---
          UINT tokens_to_consume = incoming_count;
          UINT k = 0;
          while (k < instance->num_active_tokens && tokens_to_consume > 0) {
            if (strcmp(instance->active_node_ids[k], current_node_id) == 0) {
              remove_token(instance,
                           k); // k is NOT incremented when token is removed
              tokens_moved++;
              tokens_to_consume--;
            } else {
              // Only advance the index if the token was NOT removed
              k++;
            }
          }
          // --------------------------------------------------

          // Now, add the single merged outgoing token (assuming a join always
          // has 1 outgoing flow)
          if (current_node->num_outgoing > 0) {
            add_token(instance, current_node->outgoing_flows[0]->target_ref);
          }

          // EXIT IMMEDIATELY to prevent further processing in this loop and
          // clean up token index state
          return 1;

        } else {
          // Not enough tokens arrived yet. Token must wait.
          i++;
          continue;
        }
      }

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
          next_flow = flow;
          flows_to_follow = 1;
        }
      }
      if (flows_to_follow == 0 && next_flow)
        flows_to_follow = 1;

    } else {
      // Simple Task/Event (Sequential)
      if (current_node->num_outgoing == 1) {
        next_flow = current_node->outgoing_flows[0];
        flows_to_follow = 1;
      }
    }

    // --- Apply Transitions (For Split, Task, Event, Exclusive) ---

    if (flows_to_follow > 0) {
      // 1. Consume the current token
      remove_token(instance, i);
      tokens_moved++;

      if (current_node->type == NODE_PARALLEL_GATEWAY) {
        // Fork logic: Add all outgoing tokens
        for (UINT j = 0; j < current_node->num_outgoing; j++) {
          SequenceFlow *flow = current_node->outgoing_flows[j];
          printf("  -> Spawning Token %u into Node ID: %s.\n", j + 1,
                 flow->target_ref);
          add_token(instance, flow->target_ref);
        }
      } else if (next_flow) {
        // Sequential/Exclusive logic: Add the single next token
        printf("  -> Transition to Node ID: %s.\n", next_flow->target_ref);
        add_token(instance, next_flow->target_ref);
      }

      // Do not increment i, as a token was removed and the list shifted.
      continue;

    } else {
      // Stuck or waiting (Token remains at index 'i')
      i++;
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
}

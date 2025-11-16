#include "event.h"
#include "engine.h"
#include "execnode.h"
#include "prodef.h"
#include "proins.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ACTIVE_TOKENS 16

/**
 * Starts a new process instance.
 */
Proins *engine_start(Prodef *def, size_t process_id) {
  /*#region*/
  int err = 0;
  Proins *instance = proins_new(def, process_id);
  // TODO handle error case
  if (err)
    return NULL;
  EVENT_INFO("Process started.");
  return instance;
  /*#endregion*/
}

/**
 * Advances the process instance by one step (token movement).
 * This function now iterates through ALL active tokens.
 * It returns the number of tokens successfully processed (0 means stuck or
 * finished).
 */
int engine_advance(Proins *instance) {
  /*#region*/
  Proins_Status status = proins_get_status(instance);
  char status_label[24] = {0};
  char *current_node_id = NULL;
  int process_id = proins_get_id(instance);
  proins_status_to_string(instance, status_label);

  if (status != PROINS_STATUS_RUNNING) {
    EVENT_ERROR("Process #%d is %s. Cannot advance.", process_id, status_label);
    return 0;
  }

  if (proins_get_tokens_num(instance) == 0) {
    proins_set_status(instance, PROINS_STATUS_COMPLETED);
    EVENT_INFO("Process finished successfully.");
    return 0;
  }

  int tokens_moved = 0;
  UINT i = 0; // Use manual index for safe token removal

  while (i < proins_get_tokens_num(instance)) {
    Token*token = proins_get_token_at(instance, i);
    current_node_id = strdup(token_get_current_node(token));
    Execnode *current_node =
        prodef_find_node_by_id(proins_get_prodef(instance), current_node_id);

    if (!current_node) {
      fprintf(
          stderr,
          "Engine Error: Token points to unknown Node ID %s. Removing token.\n",
          current_node_id);
      proins_remove_token(instance, current_node_id);
      continue; // Check the next token
    }

    EVENT_INFO("Executing Token at Node: %s (Type: %d)",
               execnode_get_name(current_node),
               execnode_get_type(current_node));

    if (execnode_get_type(current_node) == NODE_END_EVENT) {
      proins_remove_token(instance, current_node_id);
      tokens_moved++;
      continue; // Check the next token
    }

    // Determine the next node(s)
    Seqflow *next_flow = NULL;
    UINT flows_to_follow = 0;
    Execnode_type type = execnode_get_type(current_node);

    if (type == NODE_PARALLEL_GATEWAY) {
      UINT incoming_count = prodef_count_incoming_flows(
          proins_get_prodef(instance), current_node_id);

      if (incoming_count <= 1) {
        // PARALLEL SPLIT (FORK)
        EVENT_INFO("Gateway (Parallel Split): Forking execution.");
        flows_to_follow = execnode_get_num_outgoing(current_node);

      } else {
        // PARALLEL JOIN (MERGE) - Checks for synchronization

        // Count how many tokens are currently sitting at this join gateway
        // (including the current one at index 'i')
        UINT tokens_at_join =
            proins_count_tokens_at_node(instance, current_node_id);

        EVENT_INFO("Gateway (Parallel Join): Required tokens: %u, Current "
                   "tokens: %u.",
                   incoming_count, tokens_at_join);

        if (tokens_at_join >= incoming_count) {
          // Synchronization complete! Merge and advance one token.
          EVENT_INFO("• Synchronization successful. Consuming ALL %u tokens at "
                     "join and advancing ONE.",
                     incoming_count);

          // --- Safer removal loop for Parallel Join ---
          UINT tokens_to_consume = incoming_count;

          while (tokens_to_consume > 0) {
            int target_index = -1;
            // Search the whole list for the next token to consume
            // This loop is safer as it restarts the search after a shift.
            for (UINT k = 0; k < proins_get_tokens_num(instance); k++) {
              Token *token = proins_get_token_at(instance, k);
              if (strcmp(token_get_current_node(token),
                         current_node_id) == 0) {
                target_index = k;
                break;
              }
            }

            if (target_index != -1) {
              proins_remove_token(instance, current_node_id);
              tokens_moved++;
              tokens_to_consume--;
            } else {
              // Should theoretically not happen if tokens_at_join was correct
              break;
            }
          }
          // --------------------------------------------------

          // Now, add the single merged outgoing token (assuming a join always
          // has 1 outgoing flow)
          if (execnode_get_num_outgoing(current_node) > 0) {
            Seqflow *flow = execnode_get_num_outgoing_flow(current_node, 0);
            Token*token = token_new(process_id,seqflow_get_target_ref(flow));
            proins_add_token(instance, token);
          }

          // EXIT IMMEDIATELY to prevent further processing in this loop and
          // clean up token index state
          free(current_node_id);
          return 1;

        } else {
          // Not enough tokens arrived yet. Token must wait.
          i++;
          continue;
        }
      }

    } else if (type == NODE_EXCLUSIVE_GATEWAY) {
      // EXCLUSIVE GATEWAY (Decision)
      for (UINT j = 0; j < execnode_get_num_outgoing(current_node); j++) {
        Seqflow *flow = execnode_get_num_outgoing_flow(current_node, j);
        char *condition_expression = seqflow_get_condition_expression(flow);

        if (condition_expression &&
            proins_evaluate_condition(instance, condition_expression)) {
          next_flow = flow;
          break;
        }
      }
      if (next_flow) {
        flows_to_follow = 1;
      } else {
        EVENT_WARNING("• No condition match, stay iddle.");
      }

    } else {
      // Simple Task/Event (Sequential)
      if (execnode_get_num_outgoing(current_node) == 1) {
        next_flow = execnode_get_num_outgoing_flow(current_node, 0);
        flows_to_follow = 1;
      }
    }

    // --- Apply Transitions (For Split, Task, Event, Exclusive) ---

    if (flows_to_follow > 0) {
      // 1. Consume the current token
      proins_remove_token(instance, current_node_id);
      tokens_moved++;

      if (execnode_get_type(current_node) == NODE_PARALLEL_GATEWAY) {
        // Fork logic: Add all outgoing tokens
        for (UINT j = 0; j < execnode_get_num_outgoing(current_node); j++) {
          Seqflow *flow = execnode_get_num_outgoing_flow(current_node, j);
          EVENT_INFO("• Spawning Token %u into Node ID: %s.", j + 1,
                     seqflow_get_target_ref(flow));

          Token*token = token_new(process_id,seqflow_get_target_ref(flow));
          proins_add_token(instance, token);
        }
      } else if (next_flow) {
        // Sequential/Exclusive logic: Add the single next token
        EVENT_INFO("• Transition to Node ID: %s.",
                   seqflow_get_target_ref(next_flow));

          Token*token = token_new(process_id,seqflow_get_target_ref(next_flow));
        proins_add_token(instance, token);
        return tokens_moved;
      }

      // Do not increment i, as a token was removed and the list shifted.
      continue;

    } else {
      // Stuck or waiting (Token remains at index 'i')
      i++;
    }
  }

  // After processing all tokens, check if we need to set status to COMPLETED
  if (proins_get_tokens_num(instance) == 0 && tokens_moved > 0) {
    proins_set_status(instance, PROINS_STATUS_COMPLETED);
    EVENT_INFO("Process finished successfully.");
  }

  free(current_node_id);
  return tokens_moved;
  /*#endregion*/
}

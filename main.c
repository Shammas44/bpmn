#include "db.h"
#include "defrepo.h"
#include "engine.h"
#include "eventrepo.h"
#include "prodef.h"
#include "proins.h"
#include "prorepo.h"
#include "webapi.h"
#include "xdom.h"
#include <assert.h>
#include <libpq-fe.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define BUFFER_MAXLEN 10024

#define DB_NAME "bpm_test"
#define DB_USER "postgres"
#define DB_PASS "password"
#define DB_HOST "localhost"
#define DB_PORT "5432"

// --- Global Connection String (for PQconnectdb) ---
#define CONN_STRING                                                            \
  "dbname=" DB_NAME " user=" DB_USER " password=" DB_PASS " host=" DB_HOST     \
  " port=" DB_PORT

Prodef *process_definition = NULL;
extern PGconn *g_conn;

// void Engine_Simulate(Prodef *def) {
//   /*#region*/
//   // 1. Start a New Instance
//   Proins *order_instance = engine_start(def);
//   if (!order_instance)
//     return;

//   // 2. Initial Setup: Set some variables
//   proins_set_variable(order_instance, "order.id", "XYZ-456");
//   proins_set_variable(order_instance, "payment.status",
//                       "PENDING"); // Initial status

//   // --- Step 1: Start Event -> Process Payment Task ---
//   // (Moves token to Activity_ProcessPayment)
//   Engine_Advance(order_instance);

//   // --- Step 2: Process Payment Task -> Exclusive Gateway ---
//   // (Moves token to Gateway_PaymentSuccessful)
//   Engine_Advance(order_instance);

//   // --- Step 3 (Wait): Exclusive Gateway attempts to advance, fails, token
//   // waits. NOTE: This call logs the first 'Payment Success?' execution attempt.
//   Engine_Advance(order_instance);

//   // --- Step 4 (Trigger): External Service Mock sets variable ---
//   printf("--- External Service Mock: Payment successful ---\n");
//   proins_set_variable(order_instance, "payment.status", "SUCCESS");

//   // --- Step 5 (Advance): Exclusive Gateway succeeds -> Ship Order Task ---
//   Engine_Advance(order_instance);

//   // --- Step 6: Ship Order Task -> PARALLEL SPLIT (Fork) ---
//   Engine_Advance(order_instance);

//   // --- Step 7: Parallel Split forks execution (Two tokens active:
//   // A_UpdateStatus, B_NotifyCustomer) --- (Token moves to
//   // Activity_A_UpdateStatus and Activity_B_NotifyCustomer)
//   Engine_Advance(order_instance);

//   // --- Step 8: Execute parallel tasks (T1 and T2 run) -> Tokens move to JOIN
//   // Gateway --- (Both parallel tasks execute and move their respective tokens
//   // to Gateway_Parallel_Join)
//   Engine_Advance(order_instance);

//   // --- Step 9: Parallel Join (Merge) ---
//   // (Two tokens are merged into ONE token at Event_OrderComplete)
//   Engine_Advance(order_instance);

//   // --- Step 10: Final Step -> End Event consumed the single merged token ---
//   Engine_Advance(order_instance);

//   printf("\n--- Final State ---\n");
//   printf("Number of Active Tokens: %u\n",
//          proins_get_tokens_num(order_instance));
//   char status_label[24] = {0};
//   proins_status_to_string(order_instance, status_label);
//   printf("Instance Status: %s\n", status_label);

//   proins_free(order_instance);
//   /*#endregion*/
// }

int main(int argc, const char *argv[]) {
  /*#region*/
  (void)(argc);
  printf("Attempting to connect to PostgreSQL...\n");
  // PQconnectdb establishes a new connection to the database
  g_conn = PQconnectdb(CONN_STRING);
  // PQexec(g_conn, "SET client_min_messages TO fatal;");
  // Check connection status
  if (PQstatus(g_conn) != CONNECTION_OK) {
    fprintf(stderr, "Connection to database failed.");
    exit(1);
  }
  printf("Successfully connected to database '%s'.\n", DB_NAME);

  // 1. Setup the necessary tables
  // db_cleanup(g_conn);
  // db_setup(g_conn);
  const char *file = argv[1] ? argv[1] : "./process.xml";
  (void)(file);
  return webapi_start();
  // FILE *stream = fopen(file, "r");
  // char definition[BUFFER_MAXLEN];
  // fread(&definition, sizeof(char), BUFFER_MAXLEN, stream);
  // fclose(stream);
  // definition[BUFFER_MAXLEN - 1] = '\0'; // Ensure termination
  // fclose(stream);

  // Xdom *dom = xdom_new(definition);
  // XmlElement *root_element = xdom_get_root(dom);
  // if (root_element) {
  //   process_definition = prodef_new(root_element);

  //   if (process_definition) {
  //     printf("--- Definition ID: %s | Nodes: %u | Flows: %u\n",
  //            prodef_get_id(process_definition),
  //            prodef_get_num_nodes(process_definition),
  //            prodef_get_num_flows(process_definition));

  //     // 3. Engine Simulation
  //     Engine_Simulate(process_definition);
  //   } else {
  //     fprintf(stderr,
  //             "Error: Failed to extract process definition from DOM.\n");
  //   }

  //   // Clean up memory
  //   xdom_free(dom);
  //   if (process_definition) {
  //     prodef_free(process_definition);
  //   }

  // } else {
  //   printf("Failed to build DOM tree. Cannot proceed with execution.\n");
  // }
  // return 0;
  /*#endregion*/
}

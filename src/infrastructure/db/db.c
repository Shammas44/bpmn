#include "db.h"
#include <libpq-fe.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h> // Required for random ID generation

// --- Configuration ---
// !!! IMPORTANT: Update these values with your actual database credentials !!!
#define DB_NAME "my_workflow_db"
#define DB_USER "local_user"
#define DB_PASS "secure_password"
#define DB_HOST "localhost"
#define DB_PORT "5432"

// --- Global Connection String (for PQconnectdb) ---
#define CONN_STRING                                                            \
  "dbname=" DB_NAME " user=" DB_USER " password=" DB_PASS " host=" DB_HOST     \
  " port=" DB_PORT

typedef struct {
  char error[10];
  char message[100];
} PG_Error;

PG_Error sql_errors[] = {
    {.error = "XX000", .message = "Internal error: %s\n"},
    {.error = "23505", .message = "Unique constraint violation: %s\n"},
    {.error = "23503", .message = "Foreign key violation: %s\n"},
    {.error = "23502", .message = "Not-null constraint violation: %s\n"},
};

size_t errors_len = sizeof(sql_errors) / sizeof(sql_errors[0]);

static char *read_file(const char *path, size_t *out_len) {
  /*#region*/
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
  struct stat st;
  if (stat(path, &st) != 0) {
    fclose(f);
    return NULL;
  }
  size_t len = st.st_size;
  char *buf = malloc(len + 1);
  if (!buf) {
    fclose(f);
    return NULL;
  }
  if (fread(buf, 1, len, f) != len) {
    free(buf);
    fclose(f);
    return NULL;
  }
  buf[len] = '\0';
  if (out_len)
    *out_len = len;
  fclose(f);
  return buf;
  /*#endregion*/
}

/**
 * @brief Executes a simple SQL command and checks for errors.
 * @param conn The database connection pointer.
 * @param sql_command The SQL command string.
 * @return PGresult* The result object. Caller must free with PQclear().
 */
PGresult *db_execute_command(PGconn *conn, const char *sql_command) {
  /*#region*/
  // PQexec sends the command to the PostgreSQL server
  PGresult *res = PQexec(conn, sql_command);

  // Check if the command executed successfully (PGRES_COMMAND_OK for DDL/DML,
  // PGRES_TUPLES_OK for SELECT)
  if (PQresultStatus(res) != PGRES_COMMAND_OK &&
      PQresultStatus(res) != PGRES_TUPLES_OK) {
    fprintf(stderr, "SQL Command Failed: %s\n", sql_command);
    fprintf(stderr, "PG: %s\n", PQerrorMessage(conn));
  }
  return res;
  /*#endregion*/
}

/**
 * @brief Sets up the database schema: 'processes' and 'versions' tables.
 * @param conn The database connection pointer.
 */
void db_setup(PGconn *conn) {
  /*#region*/
  printf("Setting up database schema...\n");
  size_t length = 0;
  char *query = read_file("./migrations/init.up.sql", &length);
  PQclear(db_execute_command(conn, query));
  printf("Schema setup complete.\n");
  /*#endregion*/
}

void db_cleanup(PGconn *conn) {
  /*#region*/
  printf("Clean up database schema...\n");
  const char *query = "DROP table IF EXISTS events;"
                      "DROP table IF EXISTS processes;"
                      "DROP table IF EXISTS versions;"
                      "DROP table IF EXISTS tokens;"
                      "DROP table IF EXISTS definitions;";
  PQclear(db_execute_command(conn, query));
  printf("Schema clean up complete.\n");
  /*#endregion*/
}

/**
 * @brief Prints the separator line for the table based on dynamic widths.
 * @param widths Array of calculated column widths (including padding).
 * @param num_columns The number of columns.
 */
static void print_dynamic_separator(int *widths, int num_columns) {
  /*#region*/
  printf("+");
  for (int j = 0; j < num_columns; j++) {
    // Print the required number of hyphens for the column width
    for (int k = 0; k < widths[j]; k++) {
      printf("-");
    }
    printf("+");
  }
  printf("\n");
  /*#endregion*/
}

void db_print_query_result(PGresult *res) {
  /*#region*/
  int num_rows = PQntuples(res);
  int num_cols = PQnfields(res);

  if (num_rows == 0) {
    printf("No results found.\n");
    return;
  }

  int *widths = calloc(num_cols, sizeof(int));
  if (!widths) {
    fprintf(stderr, "Memory allocation failed for column widths.\n");
    return;
  }

  const int MAX_COL_LEN = 20; // Truncate after 20 characters

  // --- Calculate dynamic column widths ---
  for (int j = 0; j < num_cols; j++) {
    const char *header = PQfname(res, j);
    int header_len = (int)strlen(header);
    widths[j] = header_len + 2; // include 1 space padding each side
  }

  for (int i = 0; i < num_rows; i++) {
    for (int j = 0; j < num_cols; j++) {
      const char *val = PQgetvalue(res, i, j);
      int len = (int)strlen(val);
      if (len > MAX_COL_LEN)
        len = MAX_COL_LEN + 3; // include "..."
      if (len + 2 > widths[j])
        widths[j] = len + 2;
    }
  }

  // --- Print formatted table ---

  print_dynamic_separator(widths, num_cols);

  // Header
  printf("|");
  for (int j = 0; j < num_cols; j++)
    printf(" %-*s |", widths[j] - 2, PQfname(res, j));
  printf("\n");

  print_dynamic_separator(widths, num_cols);

  // Rows
  for (int i = 0; i < num_rows; i++) {
    printf("|");
    for (int j = 0; j < num_cols; j++) {
      const char *val = PQgetvalue(res, i, j);
      char display_val[MAX_COL_LEN + 4]; // +3 for "..." +1 for '\0'

      if ((int)strlen(val) > MAX_COL_LEN) {
        snprintf(display_val, sizeof(display_val), "%.20s...", val);
      } else {
        snprintf(display_val, sizeof(display_val), "%s", val);
      }

      printf(" %-*s |", widths[j] - 2, display_val);
    }
    printf("\n");
  }

  print_dynamic_separator(widths, num_cols);
  free(widths);
  /*#endregion*/
}

Records *db_handle_request(PGconn *conn, Repo_key *keys, Repo_handler handler,
                           JSON_Map *param) {
  /*#region*/
  PGresult *res = handler(conn, param);
  Records *records = records_new(res);
  if (records_get_status(records) == RECORDS_KO) {
    return records;
  }

  int num_rows = PQntuples(res);
  JSON_Array *array = JSON_array_constructor(num_rows == 0 ? 1: num_rows);
  size_t keys_len = 0;

  int i = 0;
  while (keys[i].name) {
    keys_len += 1;
    i++;
  }
  for (int i = 0; i < num_rows; i++) {
    JSON_Map *map = repo_to_json(res, i, keys, keys_len);
    JSON_ARRAY_PUSH(array, .type = JSON_t_map, .value = map);
  }
  records_set_value(records, array);
  return records;
  /*#endregion*/
}

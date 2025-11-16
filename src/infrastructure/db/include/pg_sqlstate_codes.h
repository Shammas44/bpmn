#ifndef PG_SQLSTATE_CODES_H
#define PG_SQLSTATE_CODES_H

/*
 * PostgreSQL SQLSTATE error code definitions
 * ------------------------------------------------
 * Portable subset for client-side use with libpq.
 * Compare with PQresultErrorField(res, PG_DIAG_SQLSTATE)
 *
 * Example:
 *   const char *sqlstate = PQresultErrorField(res, PG_DIAG_SQLSTATE);
 *   if (sqlstate && strcmp(sqlstate, PG_UNIQUE_VIOLATION) == 0) {
 *       fprintf(stderr, "Duplicate key error!\n");
 *   }
 */

/* --- Class 22 — Data Exception --- */
#define PG_DATA_EXCEPTION                   "22000"
#define PG_STRING_DATA_RIGHT_TRUNCATION      "22001"
#define PG_NUMERIC_VALUE_OUT_OF_RANGE        "22003"
#define PG_NULL_VALUE_NOT_ALLOWED            "22004"
#define PG_DIVISION_BY_ZERO                  "22012"

/* --- Class 23 — Integrity Constraint Violation --- */
#define PG_INTEGRITY_CONSTRAINT_VIOLATION    "23000"
#define PG_RESTRICT_VIOLATION                "23001"
#define PG_NOT_NULL_VIOLATION                "23502"
#define PG_FOREIGN_KEY_VIOLATION             "23503"
#define PG_UNIQUE_VIOLATION                  "23505"
#define PG_CHECK_VIOLATION                   "23514"
#define PG_EXCLUSION_VIOLATION               "23P01"

/* --- Class 28 — Invalid Authorization Specification --- */
#define PG_INVALID_AUTH_SPECIFICATION        "28000"

/* --- Class 3D — Invalid Catalog Name --- */
#define PG_INVALID_CATALOG_NAME              "3D000"

/* --- Class 3F — Invalid Schema Name --- */
#define PG_INVALID_SCHEMA_NAME               "3F000"

/* --- Class 42 — Syntax Error or Access Rule Violation --- */
#define PG_SYNTAX_ERROR_OR_ACCESS_RULE       "42000"
#define PG_SYNTAX_ERROR                      "42601"
#define PG_UNDEFINED_TABLE                   "42P01"
#define PG_UNDEFINED_COLUMN                  "42703"
#define PG_DUPLICATE_COLUMN                  "42701"
#define PG_DUPLICATE_TABLE                   "42P07"

/* --- Class 53 — Insufficient Resources --- */
#define PG_INSUFFICIENT_RESOURCES            "53000"
#define PG_DISK_FULL                         "53100"
#define PG_OUT_OF_MEMORY                     "53200"
#define PG_TOO_MANY_CONNECTIONS              "53300"

/* --- Class 57 — Operator Intervention --- */
#define PG_QUERY_CANCELED                    "57014"

/* --- Class 58 — System Error --- */
#define PG_IO_ERROR                          "58030"

/* --- Class F0 — Configuration File Error --- */
#define PG_CONFIG_FILE_ERROR                 "F0000"

/* --- Class XX — Internal Error --- */
#define PG_INTERNAL_ERROR                    "XX000"

#endif /* PG_SQLSTATE_CODES_H */

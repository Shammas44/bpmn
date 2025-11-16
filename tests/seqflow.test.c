#include "seqflow.h"
#include <criterion/criterion.h>

#define T Seqflow
T *g_adt;

static void assert_memory_layout(char *buffer, size_t size) {
  /*#region*/
  char expected_zeros[size];
  memset(expected_zeros, 0, size);
  cr_assert(
      memcmp(buffer, expected_zeros, size) == 0,
      "Buffer was not initialized to all zeros. First byte difference found.");
  /*#endregion*/
}

static void setup(void) {
  /*#region*/
  g_adt = seqflow_new();
  cr_expect_not_null(g_adt);
  /*#endregion*/
}

static void teardown(void) {
  /*#region*/
  seqflow_free(g_adt);
  /*#endregion*/
}

Test(T, new, .fini = teardown, .init = setup) {
  /*#region*/
  assert_memory_layout(seqflow_get_id(g_adt), SEQFLOW_ID_LENGTH);
  assert_memory_layout(seqflow_get_source_ref(g_adt),
                       SEQFLOW_SOURCE_REF_LENGTH);
  assert_memory_layout(seqflow_get_target_ref(g_adt),
                       SEQFLOW_TARGET_REF_LENGTH);
  assert_memory_layout(seqflow_get_condition_expression(g_adt),
                       SEQFLOW_CONDITION_EXPRESSION_LENGTH);
  /*#endregion*/
}

Test(T, set_id, .fini = teardown, .init = setup) {
  /*#region*/
  assert_memory_layout(seqflow_get_id(g_adt), SEQFLOW_ID_LENGTH);
  seqflow_set_id(g_adt, "test");
  cr_expect_eq(strcmp(seqflow_get_id(g_adt), "test"), 0);
  /*#endregion*/
}

Test(T, set_source_ref, .fini = teardown, .init = setup) {
  /*#region*/
  assert_memory_layout(seqflow_get_source_ref(g_adt),
                       SEQFLOW_SOURCE_REF_LENGTH);
  seqflow_set_source_ref(g_adt, "test");
  cr_expect_eq(strcmp(seqflow_get_source_ref(g_adt), "test"), 0);
  /*#endregion*/
}

Test(T, set_target_ref, .fini = teardown, .init = setup) {
  /*#region*/
  assert_memory_layout(seqflow_get_target_ref(g_adt),
                       SEQFLOW_TARGET_REF_LENGTH);
  seqflow_set_target_ref(g_adt, "test");
  cr_expect_eq(strcmp(seqflow_get_target_ref(g_adt), "test"), 0);
  /*#endregion*/
}

Test(T, set_condition_expression, .fini = teardown, .init = setup) {
  /*#region*/
  assert_memory_layout(seqflow_get_condition_expression(g_adt),
                       SEQFLOW_CONDITION_EXPRESSION_LENGTH);
  seqflow_set_condition_expression(g_adt, "test");
  cr_expect_eq(strcmp(seqflow_get_condition_expression(g_adt), "test"), 0);
  /*#endregion*/
}

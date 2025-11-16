#include "execnode.h"
#include <criterion/criterion.h>

#define T Execnode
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
  g_adt = execnode_new(0);
  cr_expect_not_null(g_adt);
  /*#endregion*/
}

static void teardown(void) {
  /*#region*/
  execnode_free(g_adt);
  /*#endregion*/
}

Test(T, new, .fini = teardown, .init = setup) {
  /*#region*/
  assert_memory_layout(execnode_get_id(g_adt), EXECNODE_ID_LENGTH);
  assert_memory_layout(execnode_get_name(g_adt), EXECNODE_NAME_LENGTH);
  cr_assert(execnode_get_num_outgoing(g_adt) == 0);
  cr_assert(execnode_get_type(g_adt) == 0);
  /*#endregion*/
}

Test(T, set_id, .fini = teardown, .init = setup) {
  /*#region*/
  assert_memory_layout(execnode_get_id(g_adt), EXECNODE_ID_LENGTH);
  execnode_set_id(g_adt, "test");
  cr_expect_eq(strcmp(execnode_get_id(g_adt), "test"), 0);
  /*#endregion*/
}

Test(T, set_name, .fini = teardown, .init = setup) {
  /*#region*/
  assert_memory_layout(execnode_get_name(g_adt), EXECNODE_NAME_LENGTH);
  execnode_set_name(g_adt, "test");
  cr_expect_eq(strcmp(execnode_get_name(g_adt), "test"), 0);
  /*#endregion*/
}

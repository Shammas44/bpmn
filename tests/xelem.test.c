// TESTS FOR CONSTRUCTOR AND INITIAL STATE
// - xelem_new_basic_allocation
// - xelem_new_name_initialization
// - xelem_new_name_truncation_safety
// TESTS FOR GETTER ROBUSTNESS (NULL CHECKS)
// - getter_robustness_on_null_self
// TESTS FOR CHILDREN LOGIC (ALREADY USE GETTERS)
// - add_child_success
// - get_children_index_bounds
// - add_child_overflow
// TESTS FOR ATTRIBUTE LOGIC (ALREADY USE GETTERS)
// - add_attribute_success
// - get_attribute_not_found
// - add_multiple_attributes
// - add_attribute_truncation_safety
// - get_attribute_null_checks

#include "xelem.h"
#include <criterion/criterion.h>


#define T Xelem
T *g_adt;

// static void assert_memory_layout(char *buffer, size_t size) {
//   /*#region*/
//   char expected_zeros[size];
//   memset(expected_zeros, 0, size);
//   cr_assert(
//       memcmp(buffer, expected_zeros, size) == 0,
//       "Buffer was not initialized to all zeros. First byte difference
//       found.");
//   /*#endregion*/
// }

static void setup(void) {
  /*#region*/
  g_adt = xelem_new("root");
  cr_expect_not_null(g_adt);
  /*#endregion*/
}

static void teardown(void) {
  /*#region*/
  xelem_free(g_adt);
  /*#endregion*/
}

TestSuite(Xelem, .init = setup, .fini = teardown);


/* -------------------------------------------------------------------------
   TESTS FOR CONSTRUCTOR AND INITIAL STATE
------------------------------------------------------------------------- */

Test(Xelem, xelem_new_basic_allocation) {
  /*#region*/

  cr_assert_not_null(g_adt, "xelem_new should not return NULL.");
  cr_assert_eq(xelem_get_num_attributes(g_adt), 0,
               "Initial attribute count should be 0.");
  cr_assert_eq(xelem_get_num_children(g_adt), 0,
               "Initial child count should be 0.");
  cr_assert_null(xelem_get_content(g_adt),
                 "Initial content pointer should be NULL (via calloc).");
  /*#endregion*/
}

Test(Xelem, xelem_new_name_initialization) {
  /*#region*/

  const char *name = "TaskElement";
  T *elem = xelem_new(name);
  // --- REFACTORED: Using getter instead of direct struct access ---
  cr_assert_str_eq(xelem_get_name(elem), name,
                   "Element name should match the constructor input.");
  // --- END REFACTORED ---
  xelem_free(elem);
  /*#endregion*/
}

Test(Xelem, xelem_new_name_truncation_safety) {
  /*#region*/

  // Create a string longer than the fixed buffer size (64 chars)
  char long_name[XELEM_NAME_LENGTH + 5];
  memset(long_name, 'A', XELEM_NAME_LENGTH + 4);
  long_name[XELEM_NAME_LENGTH + 4] = '\0';

  T *elem = xelem_new(long_name);

  // --- REFACTORED: Using getter pointer for string checks ---
  const char *name_ptr = xelem_get_name(elem);
  cr_assert_not_null(name_ptr, "Getter should return a pointer.");

  // Check that the resulting name is correctly terminated
  cr_assert_eq(name_ptr[XELEM_NAME_LENGTH - 1], '\0',
               "Name buffer must be null-terminated at max boundary.");

  // Check that the copied part is correct (first XELEM_NAME_LENGTH - 1
  // characters)
  char expected[XELEM_NAME_LENGTH];
  strncpy(expected, long_name, XELEM_NAME_LENGTH - 1);
  expected[XELEM_NAME_LENGTH - 1] = '\0';

  cr_assert_str_eq(name_ptr, expected,
                   "Name should be correctly truncated and copied.");
  // --- END REFACTORED ---

  xelem_free(elem);
  /*#endregion*/
}

/* -------------------------------------------------------------------------
   TESTS FOR GETTER ROBUSTNESS (NULL CHECKS)
------------------------------------------------------------------------- */

Test(Xelem, getter_robustness_on_null_self) {
  /*#region*/

  // Test getters with a NULL pointer (all already use getters)
  cr_assert_null(xelem_get_name(NULL),
                 "Get name must return NULL on NULL input.");
  cr_assert_null(xelem_get_content(NULL),
                 "Get content must return NULL on NULL input.");
  cr_assert_eq(xelem_get_num_attributes(NULL), 0,
               "Attribute count must be 0 on NULL input.");
  cr_assert_eq(xelem_get_num_children(NULL), 0,
               "Children count must be 0 on NULL input.");
  cr_assert_null(xelem_get_children(NULL, 0),
                 "Get children must return NULL on NULL input.");
  cr_assert_null(xelem_get_attribute(NULL, "a"),
                 "Get attribute must return NULL on NULL input.");
  /*#endregion*/
}

/* -------------------------------------------------------------------------
   TESTS FOR CHILDREN LOGIC (ALREADY USE GETTERS)
------------------------------------------------------------------------- */

Test(Xelem, add_child_success) {
  /*#region*/

  T *parent = xelem_new("Parent");
  T *child1 = xelem_new("Child1");
  T *child2 = xelem_new("Child2");

  xelem_add_child(parent, child1);
  cr_assert_eq(xelem_get_num_children(parent), 1,
               "Child count incorrect after adding one.");

  xelem_add_child(parent, child2);
  cr_assert_eq(xelem_get_num_children(parent), 2,
               "Child count incorrect after adding two.");

  // Check retrieval
  cr_assert_eq(xelem_get_children(parent, 0), child1,
               "First child retrieved incorrectly.");
  cr_assert_eq(xelem_get_children(parent, 1), child2,
               "Second child retrieved incorrectly.");

  xelem_free(parent); // Frees parent and children recursively
  /*#endregion*/
}

Test(Xelem, get_children_index_bounds) {
  /*#region*/

  T *parent = xelem_new("P");
  T *child = xelem_new("C");
  xelem_add_child(parent, child); // Index 0

  // Test valid index
  cr_assert_not_null(xelem_get_children(parent, 0),
                     "Should retrieve child at index 0.");

  // Test out-of-bounds indices
  cr_assert_null(xelem_get_children(parent, 1),
                 "Should return NULL for index 1 (out of bounds).");
  cr_assert_null(xelem_get_children(parent, XELEM_MAX_CHILDREN_PER_ELEMENT),
                 "Should return NULL for max boundary.");

  xelem_free(parent);
  /*#endregion*/
}

Test(Xelem, add_child_overflow) {
  /*#region*/

  T *parent = xelem_new("Parent");

  // Fill buffer up to MAX_CHILDREN_PER_ELEMENT - 1
  for (UINT i = 0; i < XELEM_MAX_CHILDREN_PER_ELEMENT - 1; i++) {
    xelem_add_child(parent, xelem_new("C"));
  }
  cr_assert_eq(xelem_get_num_children(parent),
               XELEM_MAX_CHILDREN_PER_ELEMENT - 1);

  // Add the final, allowed child
  xelem_add_child(parent, xelem_new("C"));
  cr_assert_eq(xelem_get_num_children(parent), XELEM_MAX_CHILDREN_PER_ELEMENT);

  // Attempt to overflow
  xelem_add_child(parent, xelem_new("C_Extra"));
  cr_assert_eq(xelem_get_num_children(parent), XELEM_MAX_CHILDREN_PER_ELEMENT,
               "Count should not increase on overflow.");

  xelem_free(parent);
  /*#endregion*/
}

/* -------------------------------------------------------------------------
   TESTS FOR ATTRIBUTE LOGIC (ALREADY USE GETTERS)
------------------------------------------------------------------------- */

Test(Xelem, add_attribute_success) {
  /*#region*/

  T *elem = xelem_new("Element");
  const char *attr_name = "key";
  const char *attr_value = "value";

  xelem_add_attribute(elem, attr_name, attr_value);
  cr_assert_eq(xelem_get_num_attributes(elem), 1,
               "Attribute count incorrect after adding one.");

  const Xattr *attr = xelem_get_attribute(elem, attr_name);
  cr_assert_not_null(attr, "Attribute retrieval failed.");

  // Check that the fixed-size strings were copied correctly
  cr_assert_str_eq(attr->name, attr_name,
                   "Attribute name not copied correctly.");
  cr_assert_str_eq(attr->value, attr_value,
                   "Attribute value not copied correctly.");

  xelem_free(elem);
  /*#endregion*/
}

Test(Xelem, get_attribute_not_found) {
  /*#region*/

  T *elem = xelem_new("Element");
  xelem_add_attribute(elem, "present", "1");

  const Xattr *attr = xelem_get_attribute(elem, "missing");
  cr_assert_null(attr, "Should return NULL for a non-existent attribute.");

  xelem_free(elem);
  /*#endregion*/
}

Test(Xelem, add_multiple_attributes) {
  /*#region*/

  T *elem = xelem_new("Element");
  xelem_add_attribute(elem, "A", "1");
  xelem_add_attribute(elem, "B", "2");
  xelem_add_attribute(elem, "C", "3");

  cr_assert_eq(xelem_get_num_attributes(elem), 3);
  cr_assert_not_null(xelem_get_attribute(elem, "B"),
                     "Should find attribute B.");
  cr_assert_str_eq(xelem_get_attribute(elem, "C")->value, "3",
                   "Should retrieve correct value for C.");

  xelem_free(elem);
  /*#endregion*/
}

Test(Xelem, add_attribute_truncation_safety) {
  /*#region*/

  T *elem = xelem_new("Element");
  // Create a string longer than the fixed buffer size (64 chars)
  char long_attr_name[XATTR_NAME_LENGTH + 5];
  memset(long_attr_name, 'Z', XATTR_NAME_LENGTH + 4);
  long_attr_name[XATTR_NAME_LENGTH + 4] = '\0';

  xelem_add_attribute(elem, long_attr_name, "dummy_value");

  // 1. Create expected truncated name
  char expected_name[XATTR_NAME_LENGTH];
  strncpy(expected_name, long_attr_name, XATTR_NAME_LENGTH - 1);
  expected_name[XATTR_NAME_LENGTH - 1] = '\0';

  // 2. Check retrieval using the truncated name
  const Xattr *retrieved_by_truncated_name =
      xelem_get_attribute(elem, expected_name);
  cr_assert_not_null(retrieved_by_truncated_name,
                     "Lookup must succeed using the truncated name.");

  // 3. Check that the stored name property itself is correctly truncated.
  cr_assert_str_eq(retrieved_by_truncated_name->name, expected_name,
                   "Attribute name should be correctly truncated.");

  xelem_free(elem);
  /*#endregion*/
}

Test(Xelem, get_attribute_null_checks) {
  /*#region*/

  T *elem = xelem_new("Element");
  xelem_add_attribute(elem, "test", "val");

  // Test NULL name
  cr_assert_null(xelem_get_attribute(elem, NULL),
                 "Should return NULL when name is NULL.");

  xelem_free(elem);
  /*#endregion*/
}

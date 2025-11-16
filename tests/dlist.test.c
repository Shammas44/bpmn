#include "dlist.h"
#include <criterion/criterion.h>
#define T Dlist

// Flag to check if the custom free function was called
static int free_call_count = 0;

typedef struct {
  int value;
  char label[10];
} TestData;

void testdata_free_func(void *data) {
  /*#region*/
  free_call_count++;
  free(data); // Free the TestData struct itself
  /*#endregion*/
}

TestData *testdata_new(int value) {
  /*#region*/
  TestData *t = (TestData *)malloc(sizeof(TestData));
  if (t) {
    t->value = value;
    snprintf(t->label, 10, "Item %d", value);
  }
  return t;
  /*#endregion*/
}

TestSuite(T, .init = NULL, .fini = NULL);

/* -------------------------------------------------------------------------
   TESTS FOR CONSTRUCTOR AND DESTRUCTOR
------------------------------------------------------------------------- */

Test(T, new_and_free_empty) {
  /*#region*/
  T *list = dlist_new(NULL);
  cr_assert_not_null(list, "dlist_new should not return NULL.");
  cr_assert_eq(dlist_get_size(list), 0, "New list size should be 0.");
  dlist_free(list); // Should free gracefully
  /*#endregion*/
}

Test(T, dlist_free_robustness) {
  /*#region*/
  // Should not crash when freeing a NULL list
  dlist_free(NULL);
  cr_assert(true, "dlist_free(NULL) should execute without crashing.");
  /*#endregion*/
}

Test(T, cleanup_callback_called) {
  /*#region*/
  T *list = dlist_new(testdata_free_func);

  TestData *data1 = testdata_new(1);
  TestData *data2 = testdata_new(2);

  dlist_push_back(list, data1);
  dlist_push_front(list, data2);

  // Reset counter before destruction
  free_call_count = 0;
  dlist_free(list);

  // Two items were added, so the free function should have been called twice.
  cr_assert_eq(free_call_count, 2,
               "DListFreeFunc was not called for the correct number of "
               "elements during dlist_free.");
  /*#endregion*/
}

/* -------------------------------------------------------------------------
   TESTS FOR SIZE AND NULL INPUTS
------------------------------------------------------------------------- */

Test(T, size_and_null_robustness) {
  /*#region*/
  cr_assert_eq(dlist_get_size(NULL), 0, "Size of NULL list should be 0.");
  cr_assert_null(dlist_pop_front(NULL),
                 "Pop front on NULL list should return NULL.");
  cr_assert_null(dlist_pop_back(NULL),
                 "Pop back on NULL list should return NULL.");
  // Push functions should not crash on NULL input
  dlist_push_front(NULL, (void *)0xDEADBEEF);
  dlist_push_back(NULL, (void *)0xDEADBEEF);
  cr_assert(true, "Mutators should not crash on NULL input.");
  dlist_free(NULL);
  /*#endregion*/
}

/* -------------------------------------------------------------------------
   TESTS FOR PUSH MUTATORS
------------------------------------------------------------------------- */

Test(T, push_front_and_order) {
  /*#region*/

  T *list = dlist_new(NULL);
  TestData *d1 = testdata_new(1);
  TestData *d2 = testdata_new(2);

  dlist_push_front(list, d1); // List: [d1]
  cr_assert_eq(dlist_get_size(list), 1);
  cr_assert_eq(dlist_get_data_at(list, 0), d1);

  dlist_push_front(list, d2); // List: [d2, d1]
  cr_assert_eq(dlist_get_size(list), 2);
  cr_assert_eq(dlist_get_data_at(list, 0), d2,
               "Order is incorrect after push_front.");
  cr_assert_eq(dlist_get_data_at(list, 1), d1,
               "Order is incorrect after push_front.");

  dlist_free(list);
  testdata_free_func(d1); // Manually free remaining data
  testdata_free_func(d2);
  /*#endregion*/
}

Test(T, push_back_and_order) {
  /*#region*/

  T *list = dlist_new(NULL);
  TestData *d1 = testdata_new(1);
  TestData *d2 = testdata_new(2);

  dlist_push_back(list, d1); // List: [d1]
  cr_assert_eq(dlist_get_size(list), 1);

  dlist_push_back(list, d2); // List: [d1, d2]
  cr_assert_eq(dlist_get_size(list), 2);
  cr_assert_eq(dlist_get_data_at(list, 0), d1,
               "Order is incorrect after push_back.");
  cr_assert_eq(dlist_get_data_at(list, 1), d2,
               "Order is incorrect after push_back.");

  dlist_free(list);
  testdata_free_func(d1);
  testdata_free_func(d2);
  /*#endregion*/
}

Test(T, mixed_push_order) {
  /*#region*/

  T *list = dlist_new(NULL);
  TestData *d1 = testdata_new(1);
  TestData *d2 = testdata_new(2);
  TestData *d3 = testdata_new(3);

  dlist_push_back(list, d1);  // List: [d1]
  dlist_push_front(list, d2); // List: [d2, d1]
  dlist_push_back(list, d3);  // List: [d2, d1, d3]

  cr_assert_eq(dlist_get_size(list), 3);
  cr_assert_eq(dlist_get_data_at(list, 0), d2);
  cr_assert_eq(dlist_get_data_at(list, 1), d1);
  cr_assert_eq(dlist_get_data_at(list, 2), d3);

  dlist_free(list);
  testdata_free_func(d1);
  testdata_free_func(d2);
  testdata_free_func(d3);
  /*#endregion*/
}

/* -------------------------------------------------------------------------
   TESTS FOR POP MUTATORS
------------------------------------------------------------------------- */

Test(T, pop_front_on_empty) {
  /*#region*/

  T *list = dlist_new(NULL);
  cr_assert_null(dlist_pop_front(list),
                 "Pop front on empty list should return NULL.");
  dlist_free(list);
  /*#endregion*/
}

Test(DListADT, pop_back_on_empty) {
  /*#region*/

  T *list = dlist_new(NULL);
  cr_assert_null(dlist_pop_back(list),
                 "Pop back on empty list should return NULL.");
  dlist_free(list);
  /*#endregion*/
}

Test(DListADT, pop_front_single_element) {
  /*#region*/

  T *list = dlist_new(NULL);
  TestData *d1 = testdata_new(1);

  dlist_push_front(list, d1);
  cr_assert_eq(dlist_get_size(list), 1);

  TestData *popped = dlist_pop_front(list);
  cr_assert_eq(popped, d1, "Incorrect element popped.");
  cr_assert_eq(dlist_get_size(list), 0, "Size should be 0 after pop.");

  // Check list state integrity
  cr_assert_null(dlist_get_data_at(list, 0), "List should be empty after pop.");

  dlist_free(list);
  testdata_free_func(d1); // Caller frees the returned data
  /*#endregion*/          //
}

Test(DListADT, pop_back_multi_element_order) {
  /*#region*/

  T *list = dlist_new(NULL);
  TestData *d1 = testdata_new(1);
  TestData *d2 = testdata_new(2);
  TestData *d3 = testdata_new(3);

  dlist_push_back(list, d1); // [d1, d2, d3]
  dlist_push_back(list, d2);
  dlist_push_back(list, d3);

  // Pop Back: d3
  cr_assert_eq(dlist_pop_back(list), d3);
  cr_assert_eq(dlist_get_size(list), 2);

  // Pop Front: d1
  cr_assert_eq(dlist_pop_front(list), d1);
  cr_assert_eq(dlist_get_size(list), 1);

  // Pop Back (remaining element): d2
  cr_assert_eq(dlist_pop_back(list), d2);
  cr_assert_eq(dlist_get_size(list), 0);

  // All popped data must be freed
  testdata_free_func(d1);
  testdata_free_func(d2);
  testdata_free_func(d3);
  dlist_free(list);
  /*#endregion*/
}

/* -------------------------------------------------------------------------
   TESTS FOR ACCESSORS
------------------------------------------------------------------------- */

Test(T, get_data_at_index_bounds) {
  /*#region*/

  T *list = dlist_new(NULL);
  TestData *d1 = testdata_new(1);
  TestData *d2 = testdata_new(2);

  dlist_push_back(list, d1); // [d1, d2]
  dlist_push_back(list, d2);

  // Test valid indices
  cr_assert_eq(dlist_get_data_at(list, 0), d1, "Index 0 incorrect.");
  cr_assert_eq(dlist_get_data_at(list, 1), d2, "Index 1 incorrect.");

  // Test invalid indices (out of bounds)
  cr_assert_null(dlist_get_data_at(list, 2),
                 "Index out of bounds should return NULL.");

  dlist_free(list);
  testdata_free_func(d1);
  testdata_free_func(d2);
  /*#endregion*/
}

Test(T, get_data_at_optimization_check) {
  /*#region*/

  T *list = dlist_new(NULL);

  // Create 4 elements: [d0, d1, d2, d3]
  for (int i = 0; i < 4; i++) {
    dlist_push_back(list, testdata_new(i));
  }

  // Index 0: Traverses from head (expected: d0)
  TestData *d0 = (TestData *)dlist_get_data_at(list, 0);
  cr_assert_eq(d0->value, 0);

  // Index 3: Traverses from tail (expected: d3)
  TestData *d3 = (TestData *)dlist_get_data_at(list, 3);
  cr_assert_eq(d3->value, 3);

  dlist_free(list);
  /*#endregion*/
}

/* -------------------------------------------------------------------------
   TESTS FOR REMOVE_AT MUTATOR
------------------------------------------------------------------------- */

Test(T, remove_at_calls_free_func) {
  /*#region*/
  T *list = dlist_new(testdata_free_func);
  dlist_push_back(list, testdata_new(1));
  dlist_push_back(list, testdata_new(2));
  dlist_push_back(list, testdata_new(3));

  free_call_count = 0;

  // Remove middle element (Index 1)
  dlist_remove_at(list, 1);
  cr_assert_eq(free_call_count, 1,
               "Remove at should call the free function once.");
  cr_assert_eq(dlist_get_size(list), 2, "Size should be reduced.");

  // Remove head (Index 0)
  dlist_remove_at(list, 0);
  cr_assert_eq(free_call_count, 2,
               "Remove at should call the free function twice.");

  dlist_free(
      list); // Frees the last remaining element (3rd call via dlist_free)
  cr_assert_eq(free_call_count, 3,
               "Total free calls should match initial size.");
  /*#endregion*/
}

Test(T, remove_at_robustness_and_bounds) {
  /*#region*/
  T *list = dlist_new(testdata_free_func);
  TestData *data = testdata_new(1);
  dlist_push_back(list, data); // Size 1

  // Test NULL list (should not crash)
  dlist_remove_at(NULL, 0);
  cr_assert(true, "Remove at on NULL list should not crash.");

  // Test out of bounds (should not crash, size remains 1)
  dlist_remove_at(list, 1);
  cr_assert_eq(dlist_get_size(list), 1,
               "Size should not change on out-of-bounds removal.");

  // Test removing the single element
  free_call_count = 0;
  dlist_remove_at(list, 0);
  cr_assert_eq(dlist_get_size(list), 0, "Size should be 0 after removal.");
  cr_assert_eq(free_call_count, 1,
               "Free function must be called for the removed element.");

  // Test empty list (should not crash)
  dlist_remove_at(list, 0);
  cr_assert_null(dlist_get_data_at(list, 0), "List should remain empty.");

  dlist_free(list); // Frees the list struct
  /*#endregion*/
}

Test(T, remove_at_middle_element) {
  /*#region*/
  T *list = dlist_new(testdata_free_func);
  TestData *d1 = testdata_new(1);
  TestData *d2 = testdata_new(2);
  TestData *d3 = testdata_new(3);

  dlist_push_back(list, d1); // [1]
  dlist_push_back(list, d2); // [1, 2]
  dlist_push_back(list, d3); // [1, 2, 3]

  // Remove d2 (Index 1). Internal freeing happens here.
  dlist_remove_at(list, 1);

  cr_assert_eq(dlist_get_size(list), 2,
               "Size should be 2 after middle removal.");

  // Verify list integrity: [1, 3]
  cr_assert_eq(dlist_get_data_at(list, 0), d1, "Head is incorrect.");
  cr_assert_eq(dlist_get_data_at(list, 1), d3, "Tail is incorrect.");
  cr_assert_null(dlist_get_data_at(list, 2),
                 "Index 2 should be out of bounds.");

  dlist_free(list); // Frees d1 and d3
  /*#endregion*/
}

Test(T, remove_at_head_and_tail) {
  /*#region*/
  T *list = dlist_new(testdata_free_func);
  TestData *d1 = testdata_new(1);
  TestData *d2 = testdata_new(2);
  TestData *d3 = testdata_new(3);

  dlist_push_back(list, d1); // [1, 2, 3]
  dlist_push_back(list, d2);
  dlist_push_back(list, d3);

  // Remove head (Index 0)
  dlist_remove_at(list, 0);
  cr_assert_eq(dlist_get_size(list), 2); // [2, 3]
  cr_assert_eq(dlist_get_data_at(list, 0), d2, "New head is incorrect.");

  // Remove tail (Index 1, which is the last element)
  dlist_remove_at(list, 1);
  cr_assert_eq(dlist_get_size(list), 1); // [2]
  cr_assert_eq(dlist_get_data_at(list, 0), d2, "Only d2 should remain.");

  // Remove single remaining element (Index 0)
  dlist_remove_at(list, 0);
  cr_assert_eq(dlist_get_size(list), 0);
  cr_assert_null(dlist_get_data_at(list, 0));

  // Cleanup: dlist_free will run on an empty list, which is safe.
  dlist_free(list);
  /*#endregion*/
}

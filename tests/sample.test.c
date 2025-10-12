#include <criterion/criterion.h>

#define T Sample

static void setup(void) {
  /*#region*/
  return;
  /*#endregion*/
}

static void teardown(void) {
  /*#region*/
  return;
  /*#endregion*/
}

Test(T, sample, .fini = teardown, .init = setup) {
  /*#region*/
  return;
  /*#endregion*/
}

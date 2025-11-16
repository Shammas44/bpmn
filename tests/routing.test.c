#include "routing.h"
#include <criterion/criterion.h>

#define T routing

static void setup(void) {
  /*#region*/
  /*#endregion*/
}

static void teardown(void) {
  /*#region*/
  /*#endregion*/
}

Test(T, match_single_part, .fini = teardown, .init = setup) {
  /*#region*/
  PathParams params = {0};
  char *pattern = "/aaa";
  cr_assert(routing_match_route_pattern("/aaa", pattern, &params) == 1);
  memset(&params, 0, sizeof(PathParams));
  cr_assert(routing_match_route_pattern("/bbb", pattern, &params) == 0);
  /*#endregion*/
}

Test(T, match_multi_parts, .fini = teardown, .init = setup) {
  /*#region*/
  PathParams params = {0};
  char *pattern = "/aaa/bbb/ccc";
  cr_assert(routing_match_route_pattern("/aaa/bbb/ccc", pattern, &params) == 1);
  memset(&params, 0, sizeof(PathParams));
  cr_assert(routing_match_route_pattern("/aaa/bbb/ddd", pattern, &params) == 0);
  /*#endregion*/
}

Test(T, match_with_params, .fini = teardown, .init = setup) {
  /*#region*/
  PathParams params = {0};
  char *pattern = "/aaa/:param1/:param2";
  cr_assert(routing_match_route_pattern("/aaa/bbb/ccc", pattern, &params) == 1);
  cr_expect(params.count == 2);
  cr_expect(strcmp(params.params[0].name, "param1") == 0);
  cr_expect(strcmp(params.params[0].value, "bbb") == 0);
  cr_expect(strcmp(params.params[1].name, "param2") == 0);
  cr_expect(strcmp(params.params[1].value, "ccc") == 0);
  memset(&params, 0, sizeof(PathParams));
  cr_assert(routing_match_route_pattern("/aaa/bbb", pattern, &params) == 0);
  cr_expect(params.count == 1);
  cr_expect(strcmp(params.params[0].name, "param1") == 0);
  cr_expect(strcmp(params.params[0].value, "bbb") == 0);
  /*#endregion*/
}

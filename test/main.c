#include "tests.h"

static void add_tests(TestData test, MunitTest* tests, size_t* pos) {
  for (size_t i = 0; i < test.len; ++i) {
    tests[*pos + i] = test.tests[i];
  }
  *pos += test.len;
}

int main(int argc, char* argv[]) {
  size_t len = 1;
  len += core_tests.len;
  len += image_tests.len;
  len += anim_tests.len;
  len += atlas_tests.len;
  len += sheet_tests.len;

  MunitTest* tests = malloc(len * sizeof(*tests));
  memset(tests, 0x00, len * sizeof(*tests));
  size_t pos = 0;

  add_tests(core_tests, tests, &pos);
  add_tests(image_tests, tests, &pos);
  add_tests(anim_tests, tests, &pos);
  add_tests(atlas_tests, tests, &pos);
  add_tests(sheet_tests, tests, &pos);

  const MunitSuite suite = {
    .prefix = "/chimatools-tests",
    .tests = tests,
    .suites = NULL,
    .iterations = 1,
    .options = MUNIT_SUITE_OPTION_NONE,
  };

  int ret = munit_suite_main(&suite, NULL, argc, argv);
  free(tests);
  return ret;
}

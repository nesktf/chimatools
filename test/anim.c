#include "tests.h"

static MunitResult test_load_anim_file(const MunitParameter params[], void* user_data_or_fixture) {
  UNUSED(params);
  UNUSED(user_data_or_fixture);

  const char* path = CHIMA_TEST_DATA_DIR "/keiki_hello.gif";
  chima_ImageAnim anim = chima_load_anim_file(path, CHIMA_DEPTH_8U, 0);
  munit_assert_int(CHIMA_CHECK(anim), ==, CHIMA_OK);

  const chima_AnimEntry* entries = NULL;
  size_t count = 0;
  chima_Status st = chima_anim_data(anim, &entries, &count);
  munit_assert_int(st, ==, CHIMA_OK);
  munit_assert_size(count, >, 1);
  munit_assert_ptr_not_null(entries);

  for (size_t i = 0; i < count; ++i) {
    munit_assert_uint32(entries[i].width, >, 0);
    munit_assert_uint32(entries[i].height, >, 0);
    munit_assert_uint32(entries[i].frametime, >, 0);
    munit_assert_int(entries[i].depth, ==, CHIMA_DEPTH_8U);
    munit_assert_ptr_not_null(entries[i].data);
  }

  chima_destroy_anim(anim);
  return MUNIT_OK;
}

static MunitResult test_load_anim_memory(const MunitParameter params[],
                                         void* user_data_or_fixture) {
  UNUSED(params);
  UNUSED(user_data_or_fixture);

  const char* path = CHIMA_TEST_DATA_DIR "/kogalick.gif";
  FILE* f = fopen(path, "rb");
  munit_assert_ptr_not_null(f);
  fseek(f, 0, SEEK_END);
  long sz = ftell(f);
  fseek(f, 0, SEEK_SET);

  uint8_t* buf = malloc((size_t)sz);
  munit_assert_ptr_not_null(buf);
  size_t rd = fread(buf, 1, (size_t)sz, f);
  fclose(f);
  munit_assert_size(rd, ==, (size_t)sz);

  chima_ImageAnim anim = chima_load_anim_memory(buf, (size_t)sz, CHIMA_DEPTH_8U, 0);
  free(buf);

  munit_assert_int(CHIMA_CHECK(anim), ==, CHIMA_OK);

  const chima_AnimEntry* entries = NULL;
  size_t count = 0;
  chima_Status st = chima_anim_data(anim, &entries, &count);
  munit_assert_int(st, ==, CHIMA_OK);
  munit_assert_size(count, >, 0);

  chima_destroy_anim(anim);
  return MUNIT_OK;
}

static MunitResult test_load_anim_invalid(const MunitParameter params[],
                                          void* user_data_or_fixture) {
  UNUSED(params);
  UNUSED(user_data_or_fixture);

  const char* path = CHIMA_TEST_DATA_DIR "/holycrackers.png";
  chima_ImageAnim anim = chima_load_anim_file(path, CHIMA_DEPTH_8U, 0);
  munit_assert_int(CHIMA_CHECK(anim), ==, CHIMA_ERROR_UNSUPPORTED);

  return MUNIT_OK;
}

static MunitTest tests[] = {
  {"/anim/load_file", test_load_anim_file, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
  {"/anim/load_memory", test_load_anim_memory, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
  {"/anim/invalid", test_load_anim_invalid, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
  {NULL, NULL, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
};

TestData anim_tests = {
  .tests = tests,
  .len = ARRSZ(tests) - 1,
};

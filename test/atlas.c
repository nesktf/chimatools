#include "tests.h"

static MunitResult test_atlas_lifecycle(const MunitParameter params[],
                                        void* user_data_or_fixture) {
  UNUSED(params);
  UNUSED(user_data_or_fixture);

  chima_AtlasBuff atlas = chima_create_atlas_buff();
  munit_assert_int(CHIMA_CHECK(atlas), ==, CHIMA_OK);

  uint8_t dummy[16 * 16 * 4] = {0};
  chima_Status st = chima_atlas_append_data(atlas, dummy, 16, 16, CHIMA_DEPTH_8U, 1, "dummy");
  munit_assert_int(st, ==, CHIMA_OK);

  chima_Image img = chima_blank_image(32, 32, CHIMA_DEPTH_8U, NULL);
  munit_assert_int(CHIMA_CHECK(img), ==, CHIMA_OK);
  st = chima_atlas_append(atlas, img, 2, "blank");
  munit_assert_int(st, ==, CHIMA_OK);

  chima_atlas_clear(atlas);

  const char* gif_path = CHIMA_TEST_DATA_DIR "/keiki_hello.gif";
  chima_ImageAnim anim = chima_load_anim_file(gif_path, CHIMA_DEPTH_8U, 0);
  munit_assert_int(CHIMA_CHECK(anim), ==, CHIMA_OK);

  st = chima_atlas_append_anim(atlas, anim, "keiki");
  munit_assert_int(st, ==, CHIMA_OK);

  chima_destroy_anim(anim);
  chima_destroy_image(img);
  chima_destroy_atlas_buff(atlas);

  return MUNIT_OK;
}

static MunitTest tests[] = {
  {"/atlas/lifecycle", test_atlas_lifecycle, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
  {NULL, NULL, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
};

TestData atlas_tests = {
  .tests = tests,
  .len = ARRSZ(tests) - 1,
};

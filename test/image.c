#include "tests.h"

static MunitResult test_blank_image(const MunitParameter params[], void* user_data_or_fixture) {
  UNUSED(params);
  UNUSED(user_data_or_fixture);

  const chima_Color4 col = {.r = 10, .g = 20, .b = 30, .a = 40};
  chima_Image img8 = chima_blank_image(32, 16, CHIMA_DEPTH_8U, &col);
  munit_assert_int(CHIMA_CHECK(img8), ==, CHIMA_OK);
  munit_assert_uint32(chima_image_width(img8), ==, 32);
  munit_assert_uint32(chima_image_height(img8), ==, 16);
  munit_assert_int(chima_image_depth(img8), ==, CHIMA_DEPTH_8U);
  munit_assert_int(chima_image_channels(img8), ==, 4);

  const uint8_t* p8 = chima_image_data(img8);
  munit_assert_uint8(p8[0], ==, 10);
  munit_assert_uint8(p8[1], ==, 20);
  munit_assert_uint8(p8[2], ==, 30);
  munit_assert_uint8(p8[3], ==, 40);
  chima_destroy_image(img8);

  chima_Image img16 = chima_blank_image(8, 8, CHIMA_DEPTH_16U, &col);
  munit_assert_int(CHIMA_CHECK(img16), ==, CHIMA_OK);
  munit_assert_int(chima_image_depth(img16), ==, CHIMA_DEPTH_16U);
  const uint16_t* p16 = chima_image_data(img16);
  munit_assert_uint16(p16[0], ==, (uint16_t)10 * 257);
  chima_destroy_image(img16);

  chima_Image img32 = chima_blank_image(4, 4, CHIMA_DEPTH_32F, &col);
  munit_assert_int(CHIMA_CHECK(img32), ==, CHIMA_OK);
  munit_assert_int(chima_image_depth(img32), ==, CHIMA_DEPTH_32F);
  const float* p32 = chima_image_data(img32);
  munit_assert_double_equal((double)p32[0], (double)10 / 255.0, 4);
  chima_destroy_image(img32);

  return MUNIT_OK;
}

static MunitResult test_load_image_file(const MunitParameter params[],
                                        void* user_data_or_fixture) {
  UNUSED(params);
  UNUSED(user_data_or_fixture);

  const char* path = CHIMA_TEST_DATA_DIR "/witchmacs_small.png";
  chima_Image img = chima_load_image_file(path, CHIMA_DEPTH_8U, 0);
  munit_assert_int(CHIMA_CHECK(img), ==, CHIMA_OK);
  munit_assert_uint32(chima_image_width(img), >, 0);
  munit_assert_uint32(chima_image_height(img), >, 0);
  munit_assert_int(chima_image_channels(img), ==, 4);
  munit_assert_ptr_not_null(chima_image_data(img));

  chima_Image img_flipped = chima_load_image_file(path, CHIMA_DEPTH_8U, CHIMA_IMAGE_FLIP_Y);
  munit_assert_int(CHIMA_CHECK(img_flipped), ==, CHIMA_OK);

  chima_destroy_image(img);
  chima_destroy_image(img_flipped);
  return MUNIT_OK;
}

static MunitResult test_load_image_memory(const MunitParameter params[],
                                          void* user_data_or_fixture) {
  UNUSED(params);
  UNUSED(user_data_or_fixture);

  const char* path = CHIMA_TEST_DATA_DIR "/holycrackers.png";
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

  chima_Image img = chima_load_image_memory(buf, (size_t)sz, CHIMA_DEPTH_8U, 0);
  free(buf);

  munit_assert_int(CHIMA_CHECK(img), ==, CHIMA_OK);
  munit_assert_uint32(chima_image_width(img), >, 0);
  munit_assert_uint32(chima_image_height(img), >, 0);
  chima_destroy_image(img);

  return MUNIT_OK;
}

static MunitResult test_load_image_invalid(const MunitParameter params[],
                                           void* user_data_or_fixture) {
  UNUSED(params);
  UNUSED(user_data_or_fixture);

  chima_Image img = chima_load_image_file("nonexistent.png", CHIMA_DEPTH_8U, 0);
  munit_assert_int(CHIMA_CHECK(img), ==, CHIMA_ERROR_IO);

  img = chima_load_image_memory("not_an_image", 12, CHIMA_DEPTH_8U, 0);
  munit_assert_int(CHIMA_CHECK(img), ==, CHIMA_ERROR_CORRUPT_DATA);

  return MUNIT_OK;
}

static MunitTest tests[] = {
  {"/image/blank", test_blank_image, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
  {"/image/load_file", test_load_image_file, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
  {"/image/load_memory", test_load_image_memory, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
  {"/image/invalid", test_load_image_invalid, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
  {NULL, NULL, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
};

TestData image_tests = {
  .tests = tests,
  .len = ARRSZ(tests) - 1,
};

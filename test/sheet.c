#include "tests.h"

static MunitResult test_create_sheet_methods(const MunitParameter params[],
                                             void* user_data_or_fixture) {
  UNUSED(params);
  UNUSED(user_data_or_fixture);

  chima_AtlasBuff atlas = chima_create_atlas_buff();
  chima_Image img1 = chima_blank_image(16, 32, CHIMA_DEPTH_8U, NULL);
  chima_Image img2 = chima_blank_image(24, 16, CHIMA_DEPTH_8U, NULL);
  chima_Image img3 = chima_blank_image(32, 20, CHIMA_DEPTH_8U, NULL);

  chima_atlas_append(atlas, img1, 1, "s1");
  chima_atlas_append(atlas, img2, 2, "s2");
  chima_atlas_append(atlas, img3, 3, "s3");

  chima_SpritesheetOpts opts_bf = {
    .padding = 2,
    .method = CHIMA_PACK_SKYLINE_BF,
    .flags = CHIMA_SHEET_BASE2_DIMS | CHIMA_SHEET_SQUARE_DIMS,
  };
  chima_Spritesheet sheet_bf = chima_create_sheet(atlas, CHIMA_DEPTH_8U, &opts_bf);
  munit_assert_int(CHIMA_CHECK(sheet_bf), ==, CHIMA_OK);
  munit_assert_uint32(chima_sheet_width(sheet_bf), ==, chima_sheet_height(sheet_bf));
  chima_destroy_sheet(sheet_bf);

  chima_SpritesheetOpts opts_rows = {
    .padding = 1,
    .method = CHIMA_PACK_ROWS,
    .flags = 0,
  };
  chima_Spritesheet sheet_rows = chima_create_sheet(atlas, CHIMA_DEPTH_8U, &opts_rows);
  munit_assert_int(CHIMA_CHECK(sheet_rows), ==, CHIMA_OK);
  const chima_Sprite* sprites = NULL;
  size_t count = 0;
  chima_sheet_sprites(sheet_rows, &sprites, &count);
  munit_assert_size(count, ==, 3);
  munit_assert_uint32(sprites[0].x, ==, 1);
  munit_assert_uint32(sprites[1].x, ==, 1);
  munit_assert_uint32(sprites[2].x, ==, 1);
  chima_destroy_sheet(sheet_rows);

  chima_SpritesheetOpts opts_cols = {
    .padding = 1,
    .method = CHIMA_PACK_COLS,
    .flags = 0,
  };
  chima_Spritesheet sheet_cols = chima_create_sheet(atlas, CHIMA_DEPTH_8U, &opts_cols);
  munit_assert_int(CHIMA_CHECK(sheet_cols), ==, CHIMA_OK);
  chima_sheet_sprites(sheet_cols, &sprites, &count);
  munit_assert_size(count, ==, 3);
  munit_assert_uint32(sprites[0].y, ==, 1);
  munit_assert_uint32(sprites[1].y, ==, 1);
  munit_assert_uint32(sprites[2].y, ==, 1);
  chima_destroy_sheet(sheet_cols);

  chima_destroy_image(img1);
  chima_destroy_image(img2);
  chima_destroy_image(img3);
  chima_destroy_atlas_buff(atlas);
  return MUNIT_OK;
}

static MunitResult test_write_and_load_sheet(const MunitParameter params[],
                                             void* user_data_or_fixture) {
  UNUSED(params);
  UNUSED(user_data_or_fixture);

  chima_AtlasBuff atlas = chima_create_atlas_buff();
  chima_Image img1 =
    chima_load_image_file(CHIMA_TEST_DATA_DIR "/witchmacs_small.png", CHIMA_DEPTH_8U, 0);
  chima_Image img2 =
    chima_load_image_file(CHIMA_TEST_DATA_DIR "/chimata_small.png", CHIMA_DEPTH_8U, 0);
  munit_assert_int(CHIMA_CHECK(img1), ==, CHIMA_OK);
  munit_assert_int(CHIMA_CHECK(img2), ==, CHIMA_OK);

  chima_atlas_append(atlas, img1, 5, "witchmacs");
  chima_atlas_append(atlas, img2, 10, "chimata");

  chima_SpritesheetOpts opts = {
    .padding = 4,
    .method = CHIMA_PACK_SKYLINE_BF,
    .flags = CHIMA_SHEET_BASE2_DIMS,
  };
  chima_Spritesheet sheet = chima_create_sheet(atlas, CHIMA_DEPTH_8U, &opts);
  munit_assert_int(CHIMA_CHECK(sheet), ==, CHIMA_OK);

  const char* path_raw = "test_sheet_raw.chima";
  chima_Status st = chima_write_sheet_file(sheet, CHIMA_IMAGE_FORMAT_RAW, path_raw);
  munit_assert_int(st, ==, CHIMA_OK);

  chima_Spritesheet loaded_raw = chima_load_sheet_file(path_raw);
  munit_assert_int(CHIMA_CHECK(loaded_raw), ==, CHIMA_OK);
  munit_assert_uint32(chima_sheet_width(loaded_raw), ==, chima_sheet_width(sheet));
  munit_assert_uint32(chima_sheet_height(loaded_raw), ==, chima_sheet_height(sheet));
  munit_assert_int(chima_sheet_channels(loaded_raw), ==, 4);

  const chima_Sprite* orig_sprites = NULL;
  const chima_Sprite* loaded_sprites = NULL;
  size_t orig_count = 0, loaded_count = 0;
  chima_sheet_sprites(sheet, &orig_sprites, &orig_count);
  chima_sheet_sprites(loaded_raw, &loaded_sprites, &loaded_count);
  munit_assert_size(orig_count, ==, loaded_count);

  for (size_t i = 0; i < orig_count; ++i) {
    munit_assert_string_equal(orig_sprites[i].name, loaded_sprites[i].name);
    munit_assert_uint32(orig_sprites[i].x, ==, loaded_sprites[i].x);
    munit_assert_uint32(orig_sprites[i].y, ==, loaded_sprites[i].y);
    munit_assert_uint32(orig_sprites[i].width, ==, loaded_sprites[i].width);
    munit_assert_uint32(orig_sprites[i].height, ==, loaded_sprites[i].height);
    munit_assert_uint32(orig_sprites[i].frametime, ==, loaded_sprites[i].frametime);
  }

  const char* path_png = "test_sheet_png.chima";
  st = chima_write_sheet_file(sheet, CHIMA_IMAGE_FORMAT_PNG, path_png);
  munit_assert_int(st, ==, CHIMA_OK);

  chima_Spritesheet loaded_png = chima_load_sheet_file(path_png);
  munit_assert_int(CHIMA_CHECK(loaded_png), ==, CHIMA_OK);
  munit_assert_uint32(chima_sheet_width(loaded_png), ==, chima_sheet_width(sheet));
  munit_assert_uint32(chima_sheet_height(loaded_png), ==, chima_sheet_height(sheet));

  chima_destroy_sheet(loaded_png);
  chima_destroy_sheet(loaded_raw);
  chima_destroy_sheet(sheet);
  chima_destroy_image(img1);
  chima_destroy_image(img2);
  chima_destroy_atlas_buff(atlas);

  remove(path_raw);
  remove(path_png);
  return MUNIT_OK;
}

static MunitTest tests[] = {
  {"/sheet/methods", test_create_sheet_methods, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
  {"/sheet/write_and_load", test_write_and_load_sheet, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
  {NULL, NULL, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
};

TestData sheet_tests = {
  .tests = tests,
  .len = ARRSZ(tests) - 1,
};

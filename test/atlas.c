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

static MunitResult test_atlas_subdata(const MunitParameter params[], void* user_data_or_fixture) {
  UNUSED(params);
  UNUSED(user_data_or_fixture);

  const uint32_t src_w = 16;
  const uint32_t src_h = 12;
  uint8_t pixels[16 * 12 * 4];
  for (uint32_t y = 0; y < src_h; ++y) {
    for (uint32_t x = 0; x < src_w; ++x) {
      const size_t idx = ((size_t)y * src_w + x) * 4;
      pixels[idx + 0] = (uint8_t)(x * 10);
      pixels[idx + 1] = (uint8_t)(y * 10);
      pixels[idx + 2] = (uint8_t)((x + y) * 5);
      pixels[idx + 3] = 255;
    }
  }

  chima_AtlasBuff atlas = chima_create_atlas_buff();
  munit_assert_int(CHIMA_CHECK(atlas), ==, CHIMA_OK);

  munit_assert_int(
    chima_atlas_append_subdata(atlas, pixels, 2, 3, 4, 5, src_w, CHIMA_DEPTH_8U, 10, "region_a"),
    ==, CHIMA_OK);
  munit_assert_int(
    chima_atlas_append_subdata(atlas, pixels, 10, 4, 6, 4, src_w, CHIMA_DEPTH_8U, 20, "region_b"),
    ==, CHIMA_OK);

  munit_assert_int(
    chima_atlas_append_subdata(atlas, pixels, 12, 0, 5, 4, src_w, CHIMA_DEPTH_8U, 0, "oob_x"), ==,
    CHIMA_ERROR_INVALID_ARGUMENT);
  munit_assert_int(
    chima_atlas_append_subdata(atlas, pixels, 0, 0, 0, 4, src_w, CHIMA_DEPTH_8U, 0, "zero_w"), ==,
    CHIMA_ERROR_INVALID_ARGUMENT);
  munit_assert_int(
    chima_atlas_append_subdata(atlas, NULL, 0, 0, 4, 4, src_w, CHIMA_DEPTH_8U, 0, "null_data"), ==,
    CHIMA_ERROR_INVALID_ARGUMENT);

  chima_SpritesheetOpts opts = {
    .padding = 1,
    .max_width = 256,
    .max_height = 256,
    .flags = CHIMA_SHEET_BASE2_DIMS,
    .background = {.r = 0, .g = 0, .b = 0, .a = 0},
    .method = CHIMA_PACK_SKYLINE_BF,
  };
  chima_Spritesheet sheet = chima_create_sheet(atlas, CHIMA_DEPTH_8U, &opts);
  munit_assert_int(CHIMA_CHECK(sheet), ==, CHIMA_OK);

  const chima_Sprite* sprites = NULL;
  size_t count = 0;
  munit_assert_int(chima_sheet_sprites(sheet, &sprites, &count), ==, CHIMA_OK);
  munit_assert_size(count, ==, 2);

  const uint8_t* sheet_px = chima_sheet_data(sheet);
  const uint32_t sheet_w = chima_sheet_width(sheet);

  const struct {
    uint32_t src_x, src_y, w, h, frametime;
    const char* name;
  } expected[2] = {
    {2, 3, 4, 5, 10, "region_a"},
    {10, 4, 6, 4, 20, "region_b"},
  };

  for (size_t i = 0; i < 2; ++i) {
    munit_assert_string_equal(sprites[i].name, expected[i].name);
    munit_assert_uint32(sprites[i].width, ==, expected[i].w);
    munit_assert_uint32(sprites[i].height, ==, expected[i].h);
    munit_assert_uint32(sprites[i].frametime, ==, expected[i].frametime);

    for (uint32_t dy = 0; dy < expected[i].h; ++dy) {
      for (uint32_t dx = 0; dx < expected[i].w; ++dx) {
        const size_t dst_idx = (((size_t)sprites[i].y + dy) * sheet_w + (sprites[i].x + dx)) * 4;
        const size_t src_idx =
          (((size_t)expected[i].src_y + dy) * src_w + (expected[i].src_x + dx)) * 4;
        munit_assert_uint8(sheet_px[dst_idx + 0], ==, pixels[src_idx + 0]);
        munit_assert_uint8(sheet_px[dst_idx + 1], ==, pixels[src_idx + 1]);
        munit_assert_uint8(sheet_px[dst_idx + 2], ==, pixels[src_idx + 2]);
        munit_assert_uint8(sheet_px[dst_idx + 3], ==, pixels[src_idx + 3]);
      }
    }
  }

  chima_destroy_sheet(sheet);
  chima_destroy_atlas_buff(atlas);
  return MUNIT_OK;
}

static MunitResult test_atlas_subimage(const MunitParameter params[], void* user_data_or_fixture) {
  UNUSED(params);
  UNUSED(user_data_or_fixture);

  chima_Image img = chima_blank_image(8, 8, CHIMA_DEPTH_8U, NULL);
  munit_assert_int(CHIMA_CHECK(img), ==, CHIMA_OK);

  uint8_t* data = chima_image_data(img);
  for (uint32_t y = 0; y < 8; ++y) {
    for (uint32_t x = 0; x < 8; ++x) {
      const size_t idx = ((size_t)y * 8 + x) * 4;
      data[idx + 0] = (x < 4) ? 200 : 50;
      data[idx + 1] = (y < 4) ? 180 : 30;
      data[idx + 2] = 90;
      data[idx + 3] = 255;
    }
  }

  chima_AtlasBuff atlas = chima_create_atlas_buff();
  munit_assert_int(CHIMA_CHECK(atlas), ==, CHIMA_OK);

  munit_assert_int(chima_atlas_append_subimage(atlas, img, 0, 0, 4, 4, 1, "tl"), ==, CHIMA_OK);
  munit_assert_int(chima_atlas_append_subimage(atlas, img, 4, 4, 4, 4, 2, "br"), ==, CHIMA_OK);

  munit_assert_int(chima_atlas_append_subimage(atlas, img, 5, 0, 4, 4, 0, "oob_x"), ==,
                   CHIMA_ERROR_INVALID_ARGUMENT);
  munit_assert_int(chima_atlas_append_subimage(atlas, img, 0, 5, 4, 4, 0, "oob_y"), ==,
                   CHIMA_ERROR_INVALID_ARGUMENT);

  chima_Spritesheet sheet = chima_create_sheet(atlas, CHIMA_DEPTH_8U, NULL);
  munit_assert_int(CHIMA_CHECK(sheet), ==, CHIMA_OK);

  const chima_Sprite* sprites = NULL;
  size_t count = 0;
  munit_assert_int(chima_sheet_sprites(sheet, &sprites, &count), ==, CHIMA_OK);
  munit_assert_size(count, ==, 2);

  const uint8_t* sheet_px = chima_sheet_data(sheet);
  const uint32_t sheet_w = chima_sheet_width(sheet);

  for (uint32_t dy = 0; dy < 4; ++dy) {
    for (uint32_t dx = 0; dx < 4; ++dx) {
      const size_t tl_idx = (((size_t)sprites[0].y + dy) * sheet_w + (sprites[0].x + dx)) * 4;
      munit_assert_uint8(sheet_px[tl_idx + 0], ==, 200);
      munit_assert_uint8(sheet_px[tl_idx + 1], ==, 180);
      munit_assert_uint8(sheet_px[tl_idx + 2], ==, 90);
      munit_assert_uint8(sheet_px[tl_idx + 3], ==, 255);

      const size_t br_idx = (((size_t)sprites[1].y + dy) * sheet_w + (sprites[1].x + dx)) * 4;
      munit_assert_uint8(sheet_px[br_idx + 0], ==, 50);
      munit_assert_uint8(sheet_px[br_idx + 1], ==, 30);
      munit_assert_uint8(sheet_px[br_idx + 2], ==, 90);
      munit_assert_uint8(sheet_px[br_idx + 3], ==, 255);
    }
  }

  chima_destroy_sheet(sheet);
  chima_destroy_atlas_buff(atlas);
  chima_destroy_image(img);
  return MUNIT_OK;
}

static MunitTest tests[] = {
  {"/atlas/lifecycle", test_atlas_lifecycle, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
  {"/atlas/subdata", test_atlas_subdata, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
  {"/atlas/subimage", test_atlas_subimage, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
  {NULL, NULL, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
};

TestData atlas_tests = {
  .tests = tests,
  .len = ARRSZ(tests) - 1,
};

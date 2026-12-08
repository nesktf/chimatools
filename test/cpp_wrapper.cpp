#ifndef CHIMA_INCLUDE_IOSTREAM
#define CHIMA_INCLUDE_IOSTREAM
#endif
#include <chimatools/chimatools.hpp>

#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

static void test_expected_monadic() {
  chima::Expected<int> ok(chima::in_place, 42);
  assert(ok.has_value());
  assert(!ok.has_error());
  assert(static_cast<bool>(ok));
  assert(*ok == 42);
  assert(ok.value() == 42);
  assert(ok.value_or(10) == 42);

  auto mapped = ok.transform([](int v) { return v * 2; });
  assert(mapped.has_value());
  assert(*mapped == 84);

  auto chained = ok.and_then([](int v) -> chima::Expected<std::string> {
    return chima::Expected<std::string>(chima::in_place, std::to_string(v));
  });
  assert(chained.has_value());
  assert(*chained == "42");

  chima::Expected<int> err(chima::unexpect, CHIMA_ERROR_IO);
  assert(!err.has_value());
  assert(err.has_error());
  assert(!static_cast<bool>(err));
  assert(err.code() == CHIMA_ERROR_IO);
  assert(err.value_or(99) == 99);

  bool threw = false;
  try {
    (void)err.value();
  } catch (const chima::Error& e) {
    threw = true;
    assert(e.code() == CHIMA_ERROR_IO);
  }
  assert(threw);

  auto err_mapped = err.transform([](int v) { return v * 2; });
  assert(err_mapped.has_error());
  assert(err_mapped.code() == CHIMA_ERROR_IO);

  int recovered = err.or_else([](const chima::Error&) { return 100; }).value();
  assert(recovered == 100);

  std::cout << "  [PASS] Expected monadic operations\n";
}

static void test_array_view() {
  int arr[] = {10, 20, 30, 40};
  chima::ArrayView<int> view(arr, 4);
  assert(!view.empty());
  assert(view.size() == 4);
  assert(view[0] == 10);
  assert(view[3] == 40);
  assert(view.front() == 10);
  assert(view.back() == 40);

  int sum = 0;
  for (int v : view) {
    sum += v;
  }
  assert(sum == 100);

  chima::ArrayView<const int> empty_view;
  assert(empty_view.empty());
  assert(empty_view.size() == 0);
  assert(empty_view.data() == nullptr);

  std::cout << "  [PASS] ArrayView\n";
}

static void test_image() {
  chima::Color4 col = {100, 150, 200, 255};
  chima::Image blank(32, 16, CHIMA_DEPTH_8U, &col);
  assert(blank.width() == 32);
  assert(blank.height() == 16);
  assert(blank.channels() == 4);
  assert(blank.depth() == CHIMA_DEPTH_8U);
  assert(blank.data() != nullptr);
  assert(blank.data_u8() != nullptr);
  assert(blank.data_u16() == nullptr);
  assert(blank.data_f32() == nullptr);
  assert(static_cast<bool>(blank));

  // Move constructor
  chima::Image moved_blank(std::move(blank));
  assert(!static_cast<bool>(blank));
  assert(moved_blank.width() == 32);

  // Load from file via Expected
  auto img_res = chima::Image::load(CHIMA_TEST_DATA_DIR "/witchmacs_small.png", CHIMA_DEPTH_8U);
  assert(img_res.has_value());
  assert(img_res->width() > 0);
  assert(img_res->height() > 0);
  assert(img_res->channels() == 4);

  // Load from std::ifstream stream wrapper
  std::ifstream f(CHIMA_TEST_DATA_DIR "/chimata_small.png", std::ios::binary);
  assert(f.is_open());
  chima::Image stream_img(f, CHIMA_DEPTH_8U, 0);
  assert(stream_img.width() > 0);
  assert(stream_img.height() > 0);

  // Invalid file throws on constructor
  bool threw = false;
  try {
    chima::Image bad("nonexistent_image_file.png", CHIMA_DEPTH_8U);
  } catch (const chima::Error& e) {
    threw = true;
    assert(e.code() == CHIMA_ERROR_IO);
  }
  assert(threw);

  std::cout << "  [PASS] Image\n";
}

static void test_anim() {
  std::ifstream f(CHIMA_TEST_DATA_DIR "/keiki_hello.gif", std::ios::binary);
  assert(f.is_open());
  chima::ImageAnim anim(f, CHIMA_DEPTH_8U, 0);

  chima::ArrayView<const chima::AnimEntry> entries = anim.entries();
  assert(!entries.empty());
  assert(entries.size() > 1);

  for (const auto& entry : entries) {
    assert(entry.width > 0);
    assert(entry.height > 0);
    assert(entry.frametime > 0);
    assert(entry.depth == CHIMA_DEPTH_8U);
    assert(entry.data != nullptr);
  }

  // Invalid anim load returns error
  auto bad_res = chima::ImageAnim::load(CHIMA_TEST_DATA_DIR "/holycrackers.png", CHIMA_DEPTH_8U);
  assert(bad_res.has_error());
  assert(bad_res.code() == CHIMA_ERROR_UNSUPPORTED);

  std::cout << "  [PASS] ImageAnim\n";
}

static void test_atlas_and_sheet() {
  chima::AtlasBuff atlas;
  assert(static_cast<bool>(atlas));

  chima::Image img1(CHIMA_TEST_DATA_DIR "/witchmacs_small.png", CHIMA_DEPTH_8U);
  chima::Image img2(CHIMA_TEST_DATA_DIR "/chimata_small.png", CHIMA_DEPTH_8U);
  chima::ImageAnim anim(CHIMA_TEST_DATA_DIR "/keiki_hello.gif", CHIMA_DEPTH_8U);

  assert(atlas.append(img1, 0, "witchmacs") == CHIMA_OK);
  assert(atlas.append(img2, 0, "chimata") == CHIMA_OK);
  assert(atlas.append(anim, "keiki") == CHIMA_OK);

  chima::SpritesheetOpts opts = {
    .padding = 2,
    .max_width = 4096,
    .max_height = 4096,
    .flags = CHIMA_SHEET_BASE2_DIMS,
    .background = {.r = 0, .g = 0, .b = 0, .a = 0},
    .method = CHIMA_PACK_SKYLINE_BF,
  };

  chima::Spritesheet sheet(atlas, CHIMA_DEPTH_8U, &opts);
  assert(sheet.width() > 0);
  assert(sheet.height() > 0);
  assert(sheet.channels() == 4);

  chima::ArrayView<const chima::Sprite> sprites = sheet.sprites();
  assert(sprites.size() == 4); // 2 images + 2 anim frames

  for (const auto& sp : sprites) {
    assert(sp.name != nullptr);
    assert(sp.name_len > 0);
    assert(sp.width > 0);
    assert(sp.height > 0);
  }

  const char* out_file = "test_cpp_sheet.chima";
  assert(sheet.write(out_file, CHIMA_IMAGE_FORMAT_PNG) == CHIMA_OK);

  // Load back via std::ifstream stream wrapper
  std::ifstream in(out_file, std::ios::binary);
  assert(in.is_open());
  chima::Spritesheet loaded(in);
  assert(loaded.width() == sheet.width());
  assert(loaded.height() == sheet.height());
  assert(loaded.channels() == 4);
  assert(loaded.sprites().size() == sheet.sprites().size());

  std::remove(out_file);
  std::cout << "  [PASS] AtlasBuff and Spritesheet\n";
}

static void test_atlas_subimage() {
  chima::Image img(8, 8, CHIMA_DEPTH_8U);
  uint8_t* px = img.data_u8();
  for (uint32_t y = 0; y < 8; ++y) {
    for (uint32_t x = 0; x < 8; ++x) {
      const size_t idx = ((size_t)y * 8 + x) * 4;
      px[idx + 0] = static_cast<uint8_t>(x * 20);
      px[idx + 1] = static_cast<uint8_t>(y * 20);
      px[idx + 2] = 42;
      px[idx + 3] = 255;
    }
  }

  chima::AtlasBuff atlas;
  assert(atlas.append_subimage(img, 1, 2, 3, 4, 5, "from_img") == CHIMA_OK);
  assert(atlas.append_subimage(px, 4, 1, 4, 3, 8, CHIMA_DEPTH_8U, 6, "from_raw") == CHIMA_OK);
  assert(atlas.append_subimage(img, 6, 0, 4, 4, 0, "oob") == CHIMA_ERROR_INVALID_ARGUMENT);
  assert(atlas.append_subimage(px, 6, 0, 4, 4, 8, CHIMA_DEPTH_8U, 0, "oob_raw") ==
         CHIMA_ERROR_INVALID_ARGUMENT);

  chima::Spritesheet sheet(atlas, CHIMA_DEPTH_8U);
  auto sprites = sheet.sprites();
  assert(sprites.size() == 2);

  const auto* sheet_px = static_cast<const uint8_t*>(sheet.data());
  const uint32_t sheet_w = sheet.width();

  assert(sprites[0].width == 3 && sprites[0].height == 4 && sprites[0].frametime == 5);
  for (uint32_t dy = 0; dy < 4; ++dy) {
    for (uint32_t dx = 0; dx < 3; ++dx) {
      const size_t dst = (((size_t)sprites[0].y + dy) * sheet_w + (sprites[0].x + dx)) * 4;
      assert(sheet_px[dst + 0] == static_cast<uint8_t>((1 + dx) * 20));
      assert(sheet_px[dst + 1] == static_cast<uint8_t>((2 + dy) * 20));
      assert(sheet_px[dst + 2] == 42);
      assert(sheet_px[dst + 3] == 255);
    }
  }

  assert(sprites[1].width == 4 && sprites[1].height == 3 && sprites[1].frametime == 6);
  for (uint32_t dy = 0; dy < 3; ++dy) {
    for (uint32_t dx = 0; dx < 4; ++dx) {
      const size_t dst = (((size_t)sprites[1].y + dy) * sheet_w + (sprites[1].x + dx)) * 4;
      assert(sheet_px[dst + 0] == static_cast<uint8_t>((4 + dx) * 20));
      assert(sheet_px[dst + 1] == static_cast<uint8_t>((1 + dy) * 20));
      assert(sheet_px[dst + 2] == 42);
      assert(sheet_px[dst + 3] == 255);
    }
  }

  std::cout << "  [PASS] AtlasBuff subimage\n";
}

int main() {
  std::cout << "Running C++ wrapper tests...\n";
  test_expected_monadic();
  test_array_view();
  test_image();
  test_anim();
  test_atlas_and_sheet();
  test_atlas_subimage();
  std::cout << "All C++ wrapper tests passed successfully!\n";
  return 0;
}

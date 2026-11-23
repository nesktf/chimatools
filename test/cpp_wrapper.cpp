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

int main() {
  std::cout << "Running C++ wrapper tests...\n";
  test_expected_monadic();
  test_array_view();
  test_image();
  test_anim();
  test_atlas_and_sheet();
  std::cout << "All C++ wrapper tests passed successfully!\n";
  return 0;
}

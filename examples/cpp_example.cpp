#define CHIMA_INCLUDE_IOSTREAM
#include <chimatools/chimatools.hpp>

#include <algorithm>
#include <fstream>
#include <iostream>

static void run_with_exceptions() {
  chima::Spritesheet presheet("./examples/data/sheet.chima");
  std::cout << "Loaded sheet.chima: " << presheet.width() << "x" << presheet.height()
            << " (channels: " << (int)presheet.channels() << ")\n";
  const auto pre_sprites = presheet.sprites();
  std::cout << "Total sprites: " << pre_sprites.size() << ". Sample of sprites:\n";
  for (size_t i = 0; i < std::min(size_t{5}, pre_sprites.size()); ++i) {
    const auto& sp = pre_sprites[i];
    std::cout << "  [" << i << "] " << std::string_view(sp.name, sp.name_len) << " at (" << sp.x
              << ", " << sp.y << ") " << sp.width << "x" << sp.height
              << " frametime=" << sp.frametime << "\n";
  }
  if (pre_sprites.size() > 5) {
    std::cout << "  ... and " << (pre_sprites.size() - 5) << " more sprites\n";
  }

  chima::Image mari("./examples/data/witchmacs_small.png", CHIMA_DEPTH_8U);
  std::cout << "Loaded mari: " << mari.width() << "x" << mari.height()
            << " channels: " << (int)mari.channels() << "\n";

  chima::Image chimata("./examples/data/chimata_small.png", CHIMA_DEPTH_8U);
  std::cout << "Loaded chimata: " << chimata.width() << "x" << chimata.height() << "\n";

  std::ifstream gif_file("./examples/data/keiki_hello.gif", std::ios::binary);
  if (!gif_file) {
    throw std::runtime_error("Could not open keiki_hello.gif stream");
  }
  chima::ImageAnim keiki(gif_file, CHIMA_DEPTH_8U);

  const auto entries = keiki.entries();
  std::cout << "Loaded keiki anim entries count: " << entries.size() << "\n";
  for (size_t i = 0; i < entries.size(); ++i) {
    std::cout << "  Frame " << i << ": " << entries[i].width << "x" << entries[i].height
              << " frametime=" << entries[i].frametime << "\n";
  }

  chima::AtlasBuff atlas;
  atlas.append(mari, 0, "witchmacs");
  atlas.append(chimata, 0, "chimata");
  atlas.append(keiki, "keiki");

  const chima::SpritesheetOpts opts = {
    .padding = 2,
    .max_width = 4096,
    .max_height = 4096,
    .flags = CHIMA_SHEET_BASE2_DIMS,
    .background = {.r = 0, .g = 0, .b = 0, .a = 0},
    .method = CHIMA_PACK_SKYLINE_BF,
  };

  chima::Spritesheet sheet(atlas, CHIMA_DEPTH_8U, &opts);
  std::cout << "Created spritesheet: " << sheet.width() << "x" << sheet.height()
            << " channels=" << (int)sheet.channels() << "\n";

  const auto sprites = sheet.sprites();
  std::cout << "Sprites in sheet (" << sprites.size() << "):\n";
  for (const auto& sp : sprites) {
    std::string_view name(sp.name, sp.name_len);
    std::cout << "  " << name << " at (" << sp.x << ", " << sp.y << ") size " << sp.width << "x"
              << sp.height << " frametime=" << sp.frametime << "\n";
  }

  const char* out_path = "output_cpp.chima";
  if (sheet.write(out_path, CHIMA_IMAGE_FORMAT_PNG) != CHIMA_OK) {
    throw std::runtime_error("Failed to write spritesheet");
  }

  chima::Spritesheet loaded(out_path);
  std::cout << "Successfully loaded back spritesheet: " << loaded.width() << "x" << loaded.height()
            << " sprites: " << loaded.sprites().size() << "\n";

  std::remove(out_path);
}

static void run_with_monadic_expected() {
  auto mari_res = chima::Image::load("./examples/data/witchmacs_small.png", CHIMA_DEPTH_8U);
  if (!mari_res) {
    std::cerr << "Failed to load mari: " << mari_res.error().what() << "\n";
    return;
  }

  auto blank_res = chima::Image::make_blank(128, 128, CHIMA_DEPTH_8U);
  if (!blank_res) {
    std::cerr << "Failed to make blank: " << blank_res.error().what() << "\n";
    return;
  }

  auto atlas_res = chima::AtlasBuff::create();
  if (!atlas_res) {
    std::cerr << "Failed to create atlas: " << atlas_res.error().what() << "\n";
    return;
  }

  atlas_res->append(*mari_res, 1, "mari");
  atlas_res->append(*blank_res, 2, "blank");

  auto sheet_res = chima::Spritesheet::create(*atlas_res, CHIMA_DEPTH_8U);
  const auto sz = sheet_res
                    .transform([](const chima::Spritesheet& sheet) {
                      std::cout << "Monadic pipeline created sheet: " << sheet.width() << "x"
                                << sheet.height() << " with " << sheet.sprites().size()
                                << " sprites\n";
                      return sheet.sprites().size();
                    })
                    .or_else([](const chima::Error& err) {
                      std::cerr << "Monadic pipeline failed: " << err.what() << "\n";
                      return size_t{0};
                    });
  (void)sz;

  auto sheet_file_res = chima::Spritesheet::load("./examples/data/sheet.chima");
  if (sheet_file_res) {
    std::cout << "Monadic load of sheet.chima successful: " << sheet_file_res->width() << "x"
              << sheet_file_res->height() << " with " << sheet_file_res->sprites().size()
              << " sprites\n";
  }
}

int main() {
  try {
    run_with_exceptions();
    run_with_monadic_expected();
  } catch (const chima::Error& e) {
    std::cerr << "Caught chima::Error: " << e.what() << " (code: " << (int)e.code() << ")\n";
    return 1;
  } catch (const std::exception& e) {
    std::cerr << "Caught std::exception: " << e.what() << "\n";
    return 1;
  }
  return 0;
}

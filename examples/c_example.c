#include <chimatools/chimatools.h>
#include <stdio.h>
#include <stdlib.h>

static void check_status(chima_Status status, const char* msg) {
  if (status != CHIMA_OK) {
    fprintf(stderr, "Error %d: %s\n", (int)status, msg);
    exit(1);
  }
}

int main(void) {
  chima_Image mari =
    chima_load_image_file("./examples/data/witchmacs_small.png", CHIMA_DEPTH_8U, 0);
  check_status(CHIMA_CHECK(mari), "Failed to load witchmacs_small.png");

  chima_Image chimata =
    chima_load_image_file("./examples/data/chimata_small.png", CHIMA_DEPTH_8U, 0);
  check_status(CHIMA_CHECK(chimata), "Failed to load chimata_small.png");

  chima_ImageAnim keiki =
    chima_load_anim_file("./examples/data/keiki_hello.gif", CHIMA_DEPTH_8U, 0);
  check_status(CHIMA_CHECK(keiki), "Failed to load keiki_hello.gif");

  chima_AtlasBuff atlas = chima_create_atlas_buff();
  check_status(CHIMA_CHECK(atlas), "Failed to create atlas buff");

  check_status(chima_atlas_append(atlas, mari, 0, "witchmacs"), "Append mari");
  check_status(chima_atlas_append(atlas, chimata, 0, "chimata"), "Append chimata");
  check_status(chima_atlas_append_anim(atlas, keiki, "keiki"), "Append keiki anim");

  chima_SpritesheetOpts opts = {
    .padding = 2,
    .max_width = 4096,
    .max_height = 4096,
    .flags = CHIMA_SHEET_BASE2_DIMS,
    .background = {.r = 0, .g = 0, .b = 0, .a = 0},
    .method = CHIMA_PACK_SKYLINE_BF,
  };

  chima_Spritesheet sheet = chima_create_sheet(atlas, CHIMA_DEPTH_8U, &opts);
  check_status(CHIMA_CHECK(sheet), "Failed to create spritesheet");

  printf("Created spritesheet: %ux%u (channels: %u)\n",
         chima_sheet_width(sheet), chima_sheet_height(sheet), chima_sheet_channels(sheet));

  const chima_Sprite* sprites = NULL;
  size_t sprite_count = 0;
  check_status(chima_sheet_sprites(sheet, &sprites, &sprite_count), "Get sprites");

  for (size_t i = 0; i < sprite_count; ++i) {
    printf("  Sprite %zu: %s (pos: %u,%u, size: %ux%u, frametime: %u)\n",
           i, sprites[i].name, sprites[i].x, sprites[i].y,
           sprites[i].width, sprites[i].height, sprites[i].frametime);
  }

  const char* out_file = "output.chima";
  check_status(chima_write_sheet_file(sheet, CHIMA_IMAGE_FORMAT_PNG, out_file),
               "Write sheet file");
  printf("Saved spritesheet to %s\n", out_file);

  chima_Spritesheet loaded = chima_load_sheet_file(out_file);
  check_status(CHIMA_CHECK(loaded), "Load sheet file");
  printf("Successfully loaded %s back (%ux%u)\n",
         out_file, chima_sheet_width(loaded), chima_sheet_height(loaded));

  chima_destroy_sheet(loaded);
  chima_destroy_sheet(sheet);
  chima_destroy_atlas_buff(atlas);
  chima_destroy_anim(keiki);
  chima_destroy_image(chimata);
  chima_destroy_image(mari);

  remove(out_file);
  return 0;
}

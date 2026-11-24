#include "chimatools_internal.h"
#include <chimatools/chimatools.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define CLI_VERSION "0.2.0"

static void print_usage(const char* prog) {
  printf("Usage: %s [options] <file.chima>\n\n", prog);
  printf("Inspect, extract image data, or export Aseprite JSON from .chima assets.\n\n");
  printf("Options:\n");
  printf("  -j, --json [file]          Export metadata as Aseprite-compatible JSON (default: "
         "stdout)\n");
  printf("  -e, --extract-image [file] Extract the full atlas image to a PNG file (default: "
         "<name>.png)\n");
  printf(
    "  -s, --extract-sprites <dir> Crop and export individual sprites to PNG files in <dir>\n");
  printf("  -v, --version              Display version information\n");
  printf("  -h, --help                 Display this help message\n");
}

static char* get_base_filename(const char* path) {
  const char* slash = strrchr(path, '/');
  const char* bslash = strrchr(path, '\\');
  const char* base = slash > bslash ? slash + 1 : (bslash ? bslash + 1 : path);
  char* res = strdup(base);
  char* dot = strrchr(res, '.');
  if (dot) {
    *dot = '\0';
  }
  return res;
}

static bool save_png_file(const char* path, const void* pixels, uint32_t width, uint32_t height,
                          uint8_t channels, chima_ImageDepth depth) {
  chima_Arena* arena = chima__create_arena(CHIMA_ARENA_DEFAULT_BLOCK_SIZE);
  if (!arena) {
    return false;
  }
  size_t png_size = 0;
  uint8_t* png_data = chima__encode_png(pixels, width, height, channels, depth, &png_size, arena);
  if (!png_data || png_size == 0) {
    chima__destroy_arena(arena);
    return false;
  }

  FILE* f = fopen(path, "wb");
  if (!f) {
    chima__destroy_arena(arena);
    return false;
  }
  size_t written = fwrite(png_data, 1, png_size, f);
  fclose(f);
  chima__destroy_arena(arena);
  return written == png_size;
}

static void print_info(chima_Spritesheet sheet, const char* filepath) {
  const chima_Sprite* sprites = NULL;
  size_t sprite_count = 0;
  chima_sheet_sprites(sheet, &sprites, &sprite_count);

  printf("File: %s\n", filepath);
  printf("  Dimensions: %ux%u\n", chima_sheet_width(sheet), chima_sheet_height(sheet));
  printf("  Channels:   %u\n", chima_sheet_channels(sheet));
  printf("  Sprite count: %zu\n\n", sprite_count);

  printf("  %-4s %-24s %-12s %-12s %-10s\n", "#", "Name", "Position", "Size", "Frametime");
  printf("  %-4s %-24s %-12s %-12s %-10s\n", "----", "------------------------", "------------",
         "------------", "----------");

  for (size_t i = 0; i < sprite_count; ++i) {
    char name_buf[64] = {0};
    snprintf(name_buf, sizeof(name_buf), "%.*s", (int)sprites[i].name_len, sprites[i].name);

    char pos_buf[32] = {0};
    snprintf(pos_buf, sizeof(pos_buf), "%u, %u", sprites[i].x, sprites[i].y);

    char size_buf[32] = {0};
    snprintf(size_buf, sizeof(size_buf), "%ux%u", sprites[i].width, sprites[i].height);

    printf("  %-4zu %-24s %-12s %-12s %-10u\n", i, name_buf, pos_buf, size_buf,
           sprites[i].frametime);
  }
}

typedef struct TagGroup {
  char name[64];
  size_t from;
  size_t to;
} TagGroup;

static void export_json(chima_Spritesheet sheet, const char* image_filename, FILE* out) {
  const chima_Sprite* sprites = NULL;
  size_t sprite_count = 0;
  chima_sheet_sprites(sheet, &sprites, &sprite_count);

  uint32_t sheet_w = chima_sheet_width(sheet);
  uint32_t sheet_h = chima_sheet_height(sheet);

  fprintf(out, "{\n");
  fprintf(out, "  \"frames\": [\n");

  TagGroup tags[64];
  size_t tag_count = 0;
  char current_tag_name[64] = {0};
  size_t current_tag_start = 0;

  for (size_t i = 0; i < sprite_count; ++i) {
    const chima_Sprite* s = &sprites[i];
    uint32_t duration_ms = s->frametime > 0 ? (s->frametime * 10) : 100;

    char base_tag[64] = {0};
    const char* frame_marker = strstr(s->name, "_frame");
    if (frame_marker) {
      size_t base_len = (size_t)(frame_marker - s->name);
      if (base_len < sizeof(base_tag)) {
        strncpy(base_tag, s->name, base_len);
        base_tag[base_len] = '\0';
      }
    }

    if (base_tag[0] != '\0') {
      if (strcmp(current_tag_name, base_tag) != 0) {
        if (current_tag_name[0] != '\0' && tag_count < 64) {
          strncpy(tags[tag_count].name, current_tag_name, sizeof(tags[tag_count].name) - 1);
          tags[tag_count].from = current_tag_start;
          tags[tag_count].to = i - 1;
          tag_count++;
        }
        strncpy(current_tag_name, base_tag, sizeof(current_tag_name) - 1);
        current_tag_start = i;
      }
    } else {
      if (current_tag_name[0] != '\0' && tag_count < 64) {
        strncpy(tags[tag_count].name, current_tag_name, sizeof(tags[tag_count].name) - 1);
        tags[tag_count].from = current_tag_start;
        tags[tag_count].to = i - 1;
        tag_count++;
        current_tag_name[0] = '\0';
      }
    }

    fprintf(out, "    {\n");
    fprintf(out, "      \"filename\": \"%.*s.png\",\n", (int)s->name_len, s->name);
    fprintf(out, "      \"frame\": {\"x\": %u, \"y\": %u, \"w\": %u, \"h\": %u},\n", s->x, s->y,
            s->width, s->height);
    fprintf(out, "      \"rotated\": false,\n");
    fprintf(out, "      \"trimmed\": false,\n");
    fprintf(out, "      \"spriteSourceSize\": {\"x\": 0, \"y\": 0, \"w\": %u, \"h\": %u},\n",
            s->width, s->height);
    fprintf(out, "      \"sourceSize\": {\"w\": %u, \"h\": %u},\n", s->width, s->height);
    fprintf(out, "      \"duration\": %u\n", duration_ms);
    fprintf(out, "    }%s\n", (i + 1 < sprite_count) ? "," : "");
  }

  if (current_tag_name[0] != '\0' && tag_count < 64) {
    strncpy(tags[tag_count].name, current_tag_name, sizeof(tags[tag_count].name) - 1);
    tags[tag_count].from = current_tag_start;
    tags[tag_count].to = sprite_count - 1;
    tag_count++;
  }

  fprintf(out, "  ],\n");
  fprintf(out, "  \"meta\": {\n");
  fprintf(out, "    \"app\": \"chimatools\",\n");
  fprintf(out, "    \"version\": \"%s\",\n", CLI_VERSION);
  fprintf(out, "    \"image\": \"%s\",\n", image_filename);
  fprintf(out, "    \"format\": \"RGBA8888\",\n");
  fprintf(out, "    \"size\": {\"w\": %u, \"h\": %u},\n", sheet_w, sheet_h);
  fprintf(out, "    \"scale\": \"1\",\n");
  fprintf(out, "    \"frameTags\": [\n");

  for (size_t t = 0; t < tag_count; ++t) {
    fprintf(out,
            "      {\"name\": \"%s\", \"from\": %zu, \"to\": %zu, \"direction\": \"forward\"}%s\n",
            tags[t].name, tags[t].from, tags[t].to, (t + 1 < tag_count) ? "," : "");
  }

  fprintf(out, "    ],\n");
  fprintf(out, "    \"layers\": [\n");
  fprintf(out, "      {\"name\": \"sprites\", \"opacity\": 255, \"blendMode\": \"normal\"}\n");
  fprintf(out, "    ],\n");
  fprintf(out, "    \"slices\": []\n");
  fprintf(out, "  }\n");
  fprintf(out, "}\n");
}

static bool extract_individual_sprites(chima_Spritesheet sheet, const char* out_dir) {
#ifdef _WIN32
  _mkdir(out_dir);
#else
  mkdir(out_dir, 0755);
#endif

  const chima_Sprite* sprites = NULL;
  size_t sprite_count = 0;
  chima_sheet_sprites(sheet, &sprites, &sprite_count);

  uint32_t sheet_w = chima_sheet_width(sheet);
  uint8_t channels = chima_sheet_channels(sheet);
  const uint8_t* sheet_pixels = (const uint8_t*)chima_sheet_data(sheet);
  const size_t pixel_stride = channels * sizeof(uint8_t);
  const size_t sheet_row_stride = (size_t)sheet_w * pixel_stride;

  for (size_t i = 0; i < sprite_count; ++i) {
    const chima_Sprite* s = &sprites[i];
    size_t sprite_bytes = (size_t)s->width * s->height * pixel_stride;
    uint8_t* sprite_buf = malloc(sprite_bytes);
    if (!sprite_buf) {
      return false;
    }

    size_t sprite_row_stride = (size_t)s->width * pixel_stride;
    for (uint32_t r = 0; r < s->height; ++r) {
      const uint8_t* src_row =
        sheet_pixels + ((size_t)(s->y + r) * sheet_row_stride) + ((size_t)s->x * pixel_stride);
      uint8_t* dst_row = sprite_buf + ((size_t)r * sprite_row_stride);
      memcpy(dst_row, src_row, sprite_row_stride);
    }

    char out_path[1024];
    snprintf(out_path, sizeof(out_path), "%s/%.*s.png", out_dir, (int)s->name_len, s->name);

    bool ok = save_png_file(out_path, sprite_buf, s->width, s->height, channels, CHIMA_DEPTH_8U);
    free(sprite_buf);
    if (!ok) {
      fprintf(stderr, "Error: failed to save sprite '%s'\n", out_path);
      return false;
    }
  }

  return true;
}

int main(int argc, char* argv[]) {
  if (argc < 2) {
    print_usage(argv[0]);
    return 1;
  }

  const char* chima_file = NULL;
  const char* json_output = NULL;
  bool do_json = false;
  const char* image_output = NULL;
  bool do_extract_image = false;
  const char* sprites_dir = NULL;
  bool do_extract_sprites = false;

  for (int i = 1; i < argc; ++i) {
    const char* arg = argv[i];
    if (strcmp(arg, "-h") == 0 || strcmp(arg, "--help") == 0) {
      print_usage(argv[0]);
      return 0;
    }
    if (strcmp(arg, "-v") == 0 || strcmp(arg, "--version") == 0) {
      printf("chima-read version %s\n", CLI_VERSION);
      return 0;
    }
    if (strcmp(arg, "-j") == 0 || strcmp(arg, "--json") == 0) {
      do_json = true;
      if (i + 1 < argc && argv[i + 1][0] != '-') {
        json_output = argv[++i];
      }
    } else if (strcmp(arg, "-e") == 0 || strcmp(arg, "--extract-image") == 0) {
      do_extract_image = true;
      if (i + 1 < argc && argv[i + 1][0] != '-') {
        image_output = argv[++i];
      }
    } else if ((strcmp(arg, "-s") == 0 || strcmp(arg, "--extract-sprites") == 0) && i + 1 < argc) {
      do_extract_sprites = true;
      sprites_dir = argv[++i];
    } else if (arg[0] == '-') {
      fprintf(stderr, "Error: unrecognized option '%s'\n", arg);
      print_usage(argv[0]);
      return 1;
    } else {
      chima_file = arg;
    }
  }

  if (!chima_file) {
    fprintf(stderr, "Error: no .chima file specified\n\n");
    print_usage(argv[0]);
    return 1;
  }

  chima_Spritesheet sheet = chima_load_sheet_file(chima_file);
  if (CHIMA_CHECK(sheet) != CHIMA_OK) {
    fprintf(stderr, "Error: failed to open or parse '%s' (status: %d)\n", chima_file,
            (int)CHIMA_CHECK(sheet));
    return 1;
  }

  char* base_name = get_base_filename(chima_file);
  char default_png_name[512];
  snprintf(default_png_name, sizeof(default_png_name), "%s.png", base_name);

  const char* target_image_name = image_output ? image_output : default_png_name;

  if (do_extract_image) {
    if (!save_png_file(target_image_name, chima_sheet_data(sheet), chima_sheet_width(sheet),
                       chima_sheet_height(sheet), chima_sheet_channels(sheet), CHIMA_DEPTH_8U)) {
      fprintf(stderr, "Error: failed to write image to '%s'\n", target_image_name);
      chima_destroy_sheet(sheet);
      free(base_name);
      return 1;
    }
    printf("Extracted atlas image to '%s'\n", target_image_name);
  }

  if (do_extract_sprites && sprites_dir) {
    if (!extract_individual_sprites(sheet, sprites_dir)) {
      chima_destroy_sheet(sheet);
      free(base_name);
      return 1;
    }
    printf("Extracted individual sprites to directory '%s/'\n", sprites_dir);
  }

  if (do_json) {
    FILE* json_f = stdout;
    if (json_output) {
      json_f = fopen(json_output, "w");
      if (!json_f) {
        fprintf(stderr, "Error: cannot open '%s' for writing JSON\n", json_output);
        chima_destroy_sheet(sheet);
        free(base_name);
        return 1;
      }
    }
    export_json(sheet, target_image_name, json_f);
    if (json_output) {
      fclose(json_f);
      printf("Exported JSON metadata to '%s'\n", json_output);
    }
  }

  if (!do_json && !do_extract_image && !do_extract_sprites) {
    print_info(sheet, chima_file);
  }

  free(base_name);
  chima_destroy_sheet(sheet);
  return 0;
}

#include <chimatools/chimatools.h>

#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CLI_VERSION "0.2.0"

typedef enum InputType {
  INPUT_TYPE_IMAGE = 0,
  INPUT_TYPE_ANIM,
} InputType;

typedef struct InputItem {
  InputType type;
  char* path;
  char* name;
  uint32_t frametime;
  struct InputItem* next;
} InputItem;

typedef struct CliConfig {
  char* output_path;
  char* basedir;
  chima_ImageFormat format;
  uint32_t max_width;
  uint32_t max_height;
  uint32_t padding;
  bool square_dims;
  bool base2_dims;
  bool flip_y;
  chima_PackMethod method;
  chima_Color4 background;
  chima_ImageDepth depth;
  InputItem* inputs_head;
  InputItem* inputs_tail;
  size_t input_count;
} CliConfig;

static void print_usage(const char* prog_name) {
  printf("Usage: %s [options] <config-file>\n\n", prog_name);
  printf("Convert images and animations into a .chima spritesheet asset.\n\n");
  printf("Options:\n");
  printf("  -b, --basedir <dir>    Base directory for resolving relative input paths\n");
  printf("  -o, --output <file>    Output .chima file path (overrides config)\n");
  printf("  -f, --format <format>  Image encoding format: png (default) or raw\n");
  printf("  -v, --version          Display version information\n");
  printf("  -h, --help             Display this help message\n");
}

static char* trim_whitespace(char* str) {
  while (*str && isspace((unsigned char)*str)) {
    str++;
  }
  if (*str == '\0') {
    return str;
  }
  char* end = str + strlen(str) - 1;
  while (end > str && isspace((unsigned char)*end)) {
    *end = '\0';
    end--;
  }
  return str;
}

static char* extract_token(char** line_ptr) {
  char* p = *line_ptr;
  while (*p && isspace((unsigned char)*p)) {
    p++;
  }
  if (*p == '\0' || *p == '#') {
    *line_ptr = p;
    return NULL;
  }

  char* token_start = NULL;
  if (*p == '"' || *p == '\'') {
    char quote = *p++;
    token_start = p;
    while (*p && *p != quote) {
      p++;
    }
    if (*p == quote) {
      *p = '\0';
      p++;
    }
  } else {
    token_start = p;
    while (*p && !isspace((unsigned char)*p) && *p != '#') {
      p++;
    }
    if (*p != '\0') {
      *p = '\0';
      p++;
    }
  }

  *line_ptr = p;
  return token_start;
}

static bool parse_bool(const char* val) {
  if (!val) {
    return false;
  }
  if (strcasecmp(val, "true") == 0 || strcasecmp(val, "1") == 0 || strcasecmp(val, "yes") == 0 ||
      strcasecmp(val, "on") == 0) {
    return true;
  }
  return false;
}

static chima_Color4 parse_color(const char* str) {
  chima_Color4 c = {0, 0, 0, 0};
  if (!str) {
    return c;
  }

  if (strcasecmp(str, "transparent") == 0) {
    return (chima_Color4){0, 0, 0, 0};
  }
  if (strcasecmp(str, "white") == 0) {
    return (chima_Color4){255, 255, 255, 255};
  }
  if (strcasecmp(str, "black") == 0) {
    return (chima_Color4){0, 0, 0, 255};
  }

  const char* hex = str;
  if (hex[0] == '0' && (hex[1] == 'x' || hex[1] == 'X')) {
    hex += 2;
  } else if (hex[0] == '#') {
    hex += 1;
  }

  size_t len = strlen(hex);
  unsigned long val = strtoul(hex, NULL, 16);
  if (len <= 6) {
    c.r = (uint8_t)((val >> 16) & 0xFF);
    c.g = (uint8_t)((val >> 8) & 0xFF);
    c.b = (uint8_t)(val & 0xFF);
    c.a = 255;
  } else {
    c.r = (uint8_t)((val >> 24) & 0xFF);
    c.g = (uint8_t)((val >> 16) & 0xFF);
    c.b = (uint8_t)((val >> 8) & 0xFF);
    c.a = (uint8_t)(val & 0xFF);
  }
  return c;
}

static void add_input(CliConfig* cfg, InputType type, const char* path) {
  InputItem* item = calloc(1, sizeof(InputItem));
  item->type = type;
  item->path = strdup(path);
  item->frametime = 0;
  item->name = NULL;
  item->next = NULL;

  if (!cfg->inputs_head) {
    cfg->inputs_head = item;
  } else {
    cfg->inputs_tail->next = item;
  }
  cfg->inputs_tail = item;
  cfg->input_count++;
}

static bool parse_config_file(const char* path, CliConfig* cfg) {
  FILE* f = fopen(path, "r");
  if (!f) {
    fprintf(stderr, "Error: cannot open config file '%s'\n", path);
    return false;
  }

  char line[1024];
  int line_no = 0;
  InputItem* current_input = NULL;

  while (fgets(line, sizeof(line), f)) {
    line_no++;
    char* cursor = line;
    char* key = extract_token(&cursor);
    if (!key) {
      continue;
    }

    if (strcasecmp(key, "output") == 0) {
      char* val = extract_token(&cursor);
      if (val && !cfg->output_path) {
        cfg->output_path = strdup(val);
      }
    } else if (strcasecmp(key, "format") == 0) {
      char* val = extract_token(&cursor);
      if (val) {
        if (strcasecmp(val, "raw") == 0) {
          cfg->format = CHIMA_IMAGE_FORMAT_RAW;
        } else {
          cfg->format = CHIMA_IMAGE_FORMAT_PNG;
        }
      }
    } else if (strcasecmp(key, "max-width") == 0) {
      char* val = extract_token(&cursor);
      if (val) {
        cfg->max_width = (uint32_t)strtoul(val, NULL, 10);
      }
    } else if (strcasecmp(key, "max-height") == 0) {
      char* val = extract_token(&cursor);
      if (val) {
        cfg->max_height = (uint32_t)strtoul(val, NULL, 10);
      }
    } else if (strcasecmp(key, "padding") == 0) {
      char* val = extract_token(&cursor);
      if (val) {
        cfg->padding = (uint32_t)strtoul(val, NULL, 10);
      }
    } else if (strcasecmp(key, "square-dims") == 0) {
      char* val = extract_token(&cursor);
      cfg->square_dims = parse_bool(val);
    } else if (strcasecmp(key, "base2-dims") == 0) {
      char* val = extract_token(&cursor);
      cfg->base2_dims = parse_bool(val);
    } else if (strcasecmp(key, "flip-y") == 0) {
      char* val = extract_token(&cursor);
      cfg->flip_y = parse_bool(val);
    } else if (strcasecmp(key, "packing-method") == 0) {
      char* val = extract_token(&cursor);
      if (val) {
        if (strcasecmp(val, "skyline-bl") == 0) {
          cfg->method = CHIMA_PACK_SKYLINE_BL;
        } else if (strcasecmp(val, "skyline-bf") == 0) {
          cfg->method = CHIMA_PACK_SKYLINE_BF;
        } else if (strcasecmp(val, "rows") == 0) {
          cfg->method = CHIMA_PACK_ROWS;
        } else if (strcasecmp(val, "cols") == 0) {
          cfg->method = CHIMA_PACK_COLS;
        }
      }
    } else if (strcasecmp(key, "background") == 0) {
      char* val = extract_token(&cursor);
      if (val) {
        cfg->background = parse_color(val);
      }
    } else if (strcasecmp(key, "depth") == 0) {
      char* val = extract_token(&cursor);
      if (val) {
        if (strcasecmp(val, "16u") == 0) {
          cfg->depth = CHIMA_DEPTH_16U;
        } else if (strcasecmp(val, "32f") == 0) {
          cfg->depth = CHIMA_DEPTH_32F;
        } else {
          cfg->depth = CHIMA_DEPTH_8U;
        }
      }
    } else if (strcasecmp(key, "input") == 0) {
      char* val = extract_token(&cursor);
      if (val) {
        add_input(cfg, INPUT_TYPE_IMAGE, val);
        current_input = cfg->inputs_tail;
      }
    } else if (strcasecmp(key, "anim") == 0) {
      char* val = extract_token(&cursor);
      if (val) {
        add_input(cfg, INPUT_TYPE_ANIM, val);
        current_input = cfg->inputs_tail;
      }
    } else if (strcasecmp(key, "name") == 0) {
      char* val = extract_token(&cursor);
      if (val && current_input) {
        free(current_input->name);
        current_input->name = strdup(val);
      }
    } else if (strcasecmp(key, "frametime") == 0) {
      char* val = extract_token(&cursor);
      if (val && current_input) {
        current_input->frametime = (uint32_t)strtoul(val, NULL, 10);
      }
    } else {
      fprintf(stderr, "Warning: unknown directive '%s' at line %d\n", key, line_no);
    }
  }

  fclose(f);
  return true;
}

static char* resolve_path(const char* base, const char* path) {
  if (!path) {
    return NULL;
  }
  if (!base || path[0] == '/' || path[0] == '\\' || (path[0] && path[1] == ':')) {
    return strdup(path);
  }

  size_t base_len = strlen(base);
  size_t path_len = strlen(path);
  bool needs_slash = (base_len > 0 && base[base_len - 1] != '/' && base[base_len - 1] != '\\');

  size_t total = base_len + (needs_slash ? 1 : 0) + path_len + 1;
  char* res = malloc(total);
  if (!res) {
    return NULL;
  }

  if (needs_slash) {
    snprintf(res, total, "%s/%s", base, path);
  } else {
    snprintf(res, total, "%s%s", base, path);
  }
  return res;
}

int main(int argc, char* argv[]) {
  if (argc < 2) {
    print_usage(argv[0]);
    return 1;
  }

  CliConfig cfg = {
    .output_path = NULL,
    .basedir = NULL,
    .format = CHIMA_IMAGE_FORMAT_PNG,
    .max_width = 4096,
    .max_height = 4096,
    .padding = 0,
    .square_dims = false,
    .base2_dims = false,
    .flip_y = false,
    .method = CHIMA_PACK_SKYLINE_BF,
    .background = {0, 0, 0, 0},
    .depth = CHIMA_DEPTH_8U,
    .inputs_head = NULL,
    .inputs_tail = NULL,
    .input_count = 0,
  };

  const char* config_file = NULL;
  char* override_output = NULL;
  char* override_basedir = NULL;
  int override_format = -1;

  for (int i = 1; i < argc; ++i) {
    const char* arg = argv[i];
    if (strcmp(arg, "-h") == 0 || strcmp(arg, "--help") == 0) {
      print_usage(argv[0]);
      return 0;
    }
    if (strcmp(arg, "-v") == 0 || strcmp(arg, "--version") == 0) {
      printf("chima-cli version %s\n", CLI_VERSION);
      return 0;
    }
    if ((strcmp(arg, "-b") == 0 || strcmp(arg, "--basedir") == 0) && i + 1 < argc) {
      override_basedir = argv[++i];
    } else if ((strcmp(arg, "-o") == 0 || strcmp(arg, "--output") == 0) && i + 1 < argc) {
      override_output = argv[++i];
    } else if ((strcmp(arg, "-f") == 0 || strcmp(arg, "--format") == 0) && i + 1 < argc) {
      const char* fmt = argv[++i];
      if (strcasecmp(fmt, "raw") == 0) {
        override_format = CHIMA_IMAGE_FORMAT_RAW;
      } else {
        override_format = CHIMA_IMAGE_FORMAT_PNG;
      }
    } else if (arg[0] == '-') {
      fprintf(stderr, "Error: unrecognized option '%s'\n", arg);
      print_usage(argv[0]);
      return 1;
    } else {
      config_file = arg;
    }
  }

  if (!config_file) {
    fprintf(stderr, "Error: no configuration file specified\n\n");
    print_usage(argv[0]);
    return 1;
  }

  if (!parse_config_file(config_file, &cfg)) {
    return 1;
  }

  if (override_basedir) {
    free(cfg.basedir);
    cfg.basedir = strdup(override_basedir);
  }
  if (override_output) {
    free(cfg.output_path);
    cfg.output_path = strdup(override_output);
  }
  if (override_format >= 0) {
    cfg.format = (chima_ImageFormat)override_format;
  }

  if (!cfg.output_path) {
    cfg.output_path = strdup("out.chima");
  }

  if (cfg.input_count == 0) {
    fprintf(stderr, "Error: no input images or animations specified in config\n");
    return 1;
  }

  chima_AtlasBuff atlas = chima_create_atlas_buff();
  if (CHIMA_CHECK(atlas) != CHIMA_OK) {
    fprintf(stderr, "Error: failed to create atlas buffer\n");
    return 1;
  }

  typedef struct LoadedResource {
    bool is_anim;
    void* handle;
    struct LoadedResource* next;
  } LoadedResource;

  LoadedResource* res_head = NULL;

  for (InputItem* cur = cfg.inputs_head; cur; cur = cur->next) {
    char* full_path = resolve_path(cfg.basedir, cur->path);
    if (!full_path) {
      fprintf(stderr, "Error: out of memory resolving path\n");
      return 1;
    }

    if (cur->type == INPUT_TYPE_ANIM) {
      chima_ImageAnim anim = chima_load_anim_file(full_path, cfg.depth, 0);
      if (CHIMA_CHECK(anim) != CHIMA_OK) {
        fprintf(stderr, "Error: failed to load animation '%s' (status: %d)\n", full_path,
                (int)CHIMA_CHECK(anim));
        free(full_path);
        return 1;
      }
      chima_Status st = chima_atlas_append_anim(atlas, anim, cur->name);
      if (st != CHIMA_OK) {
        fprintf(stderr, "Error: failed to append animation '%s' to atlas (status: %d)\n",
                full_path, (int)st);
        chima_destroy_anim(anim);
        free(full_path);
        return 1;
      }
      LoadedResource* r = malloc(sizeof(LoadedResource));
      r->is_anim = true;
      r->handle = anim;
      r->next = res_head;
      res_head = r;
    } else {
      chima_Image img = chima_load_image_file(full_path, cfg.depth, 0);
      if (CHIMA_CHECK(img) != CHIMA_OK) {
        fprintf(stderr, "Error: failed to load image '%s' (status: %d)\n", full_path,
                (int)CHIMA_CHECK(img));
        free(full_path);
        return 1;
      }
      chima_Status st = chima_atlas_append(atlas, img, cur->frametime, cur->name);
      if (st != CHIMA_OK) {
        fprintf(stderr, "Error: failed to append image '%s' to atlas (status: %d)\n", full_path,
                (int)st);
        chima_destroy_image(img);
        free(full_path);
        return 1;
      }
      LoadedResource* r = malloc(sizeof(LoadedResource));
      r->is_anim = false;
      r->handle = img;
      r->next = res_head;
      res_head = r;
    }

    free(full_path);
  }

  uint32_t flags = 0;
  if (cfg.square_dims) {
    flags |= CHIMA_SHEET_SQUARE_DIMS;
  }
  if (cfg.base2_dims) {
    flags |= CHIMA_SHEET_BASE2_DIMS;
  }
  if (cfg.flip_y) {
    flags |= CHIMA_SHEET_FLIP_Y;
  }

  chima_SpritesheetOpts opts = {
    .padding = cfg.padding,
    .max_width = cfg.max_width,
    .max_height = cfg.max_height,
    .flags = flags,
    .background = cfg.background,
    .method = cfg.method,
  };

  chima_Spritesheet sheet = chima_create_sheet(atlas, cfg.depth, &opts);
  if (CHIMA_CHECK(sheet) != CHIMA_OK) {
    fprintf(stderr, "Error: spritesheet packing failed (status: %d)\n", (int)CHIMA_CHECK(sheet));
    return 1;
  }

  chima_Status st = chima_write_sheet_file(sheet, cfg.format, cfg.output_path);
  if (st != CHIMA_OK) {
    fprintf(stderr, "Error: failed to write output file '%s' (status: %d)\n", cfg.output_path,
            (int)st);
    chima_destroy_sheet(sheet);
    return 1;
  }

  const chima_Sprite* sprites = NULL;
  size_t sprite_count = 0;
  chima_sheet_sprites(sheet, &sprites, &sprite_count);

  printf("Created spritesheet '%s' successfully!\n", cfg.output_path);
  printf("  Dimensions: %ux%u\n", chima_sheet_width(sheet), chima_sheet_height(sheet));
  printf("  Format:     %s\n", cfg.format == CHIMA_IMAGE_FORMAT_PNG ? "PNG" : "RAW");
  printf("  Sprites:    %zu\n", sprite_count);

  chima_destroy_sheet(sheet);
  chima_destroy_atlas_buff(atlas);

  while (res_head) {
    LoadedResource* next = res_head->next;
    if (res_head->is_anim) {
      chima_destroy_anim(res_head->handle);
    } else {
      chima_destroy_image(res_head->handle);
    }
    free(res_head);
    res_head = next;
  }

  while (cfg.inputs_head) {
    InputItem* next = cfg.inputs_head->next;
    free(cfg.inputs_head->path);
    free(cfg.inputs_head->name);
    free(cfg.inputs_head);
    cfg.inputs_head = next;
  }
  free(cfg.output_path);
  free(cfg.basedir);

  return 0;
}

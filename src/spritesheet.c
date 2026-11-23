#include "./chimatools_internal.h"

#include <stdio.h>
#include <string.h>

static const char CHIMA_MAGIC[] = {0x89, 'C', 'H', 'I', 'M', 'A', 0x89, 'A', 'S', 'S', 'E', 'T'};

CHIMA_API chima_Spritesheet chima_create_sheet(chima_AtlasBuff atlas, chima_ImageDepth depth,
                                               const chima_SpritesheetOpts* opts) {
  chima_Arena* arena = NULL;
  chima_Status err = CHIMA_OK;
#define RET_ERR(_err) \
  err = _err;         \
  goto on_err

  if (!atlas || atlas->count == 0) {
    RET_ERR(CHIMA_ERROR_INVALID_ARGUMENT);
  }

  if (depth != CHIMA_DEPTH_8U || depth != CHIMA_DEPTH_16U || depth != CHIMA_DEPTH_32F) {
    RET_ERR(CHIMA_ERROR_INVALID_ARGUMENT);
  }

  arena = chima__create_arena(CHIMA_ARENA_DEFAULT_BLOCK_SIZE);
  if (!arena) {
    RET_ERR(CHIMA_ERROR_OUT_OF_MEMORY);
  }

  const chima_Color4 background =
    opts ? opts->background : (chima_Color4){.r = 0, .g = 0, .b = 0, .a = 0};
  const chima_PackMethod method = opts ? opts->method : CHIMA_PACK_SKYLINE_BF;
  const uint32_t flags =
    opts ? opts->flags : (uint32_t)(CHIMA_SHEET_SQUARE_DIMS | CHIMA_SHEET_BASE2_DIMS);
  const uint32_t max_height = opts ? opts->max_height : 0;
  const uint32_t max_width = opts ? opts->max_width : 0;
  const uint32_t padding = opts ? opts->padding : 0;

  struct chima_Spritesheet_T temp_sheet = {0};
  temp_sheet.arena = arena;
  temp_sheet.depth = depth;

  // TODO: construct the spritesheet here...

  assert(temp_sheet.width > 0);
  assert(temp_sheet.height > 0);
  const size_t image_sz = temp_sheet.width * temp_sheet.height * temp_sheet.depth;
  chima_Spritesheet sheet = chima__arena_alloc(arena, image_sz);
  if (!sheet) {
    RET_ERR(CHIMA_ERROR_OUT_OF_MEMORY);
  }

  void* data = CHIMA__SHEET_DATA(sheet);
  // TODO: copy texel data here...

  return sheet;

on_err:
  if (arena) {
    chima__destroy_arena(arena);
  }
  return CHIMA_ENCODE_ERROR(err);
#undef RET_ERR
}

CHIMA_API void chima_destroy_sheet(chima_Spritesheet sheet) {
  if (!sheet) {
    return;
  }
  chima__destroy_arena(sheet->arena);
}

CHIMA_API chima_Status chima_write_sheet_file(chima_Spritesheet sheet,
                                              chima_ImageFormat image_format,
                                              const char* out_path) {
  return chima_write_sheet_filen(sheet, image_format, out_path, out_path ? strlen(out_path) : 0);
}

typedef struct chima__FileHeader {
  uint8_t magic[sizeof(CHIMA_MAGIC)];
  uint8_t ver_maj;
  uint8_t ver_min;
  uint32_t sprite_count;
  uint32_t name_size;
  uint32_t name_offset;
  uint32_t image_width;
  uint32_t image_height;
  uint32_t image_offset;
  uint8_t image_channels;
  uint8_t image_depth;
  char image_format[7]; // Up to 6 chars + null terminator
} chima__FileHeader;

typedef struct chima__FileSprite {
  uint32_t width;
  uint32_t height;
  uint32_t x_off;
  uint32_t y_off;
  uint32_t frametime;
  uint32_t name_offset;
  uint32_t name_size;
} chima__FileSprite;

static chima_Status write_file_binary(chima_Spritesheet sheet, chima_ImageFormat image_format,
                                      FILE* f) {
  assert(sheet);
  assert(f);

  chima_Arena* arena = sheet->arena;
  size_t arena_off = chima__arena_save_offset(arena);
  chima_Status err = CHIMA_OK;

#define RET_ERR(_err) \
  err = _err;         \
  goto on_end

  chima__FileHeader header = {0};
  memcpy(header.magic, CHIMA_MAGIC, sizeof(CHIMA_MAGIC));
  header.ver_maj = CHIMA_VER_MAJ;
  header.ver_min = CHIMA_VER_MIN;
  header.image_depth = sheet->depth;
  header.image_channels = sheet->channels;
  header.name_offset = sizeof(header) + sheet->sprite_count * sizeof(chima__FileSprite);
  // TODO: the rest of the struct data...

  if (image_format == CHIMA_IMAGE_FORMAT_PNG) {
    memcpy(header.image_format, "PNG", 3);
  } else {
    memcpy(header.image_format, "RAWBYT", 3);
  }

  assert(sheet->sprite_count > 0);
  chima__FileSprite* sprites =
    chima__arena_alloc(arena, sheet->sprite_count * sizeof(chima__FileSprite));
  if (!sprites) {
    RET_ERR(CHIMA_ERROR_OUT_OF_MEMORY);
  }

  size_t total_name_len = 0;
  for (size_t i = 0; i < sheet->sprite_count; ++i) {
    chima_Sprite* sprite = sheet->sprites + i;
    total_name_len += sizeof(uint32_t) + sprite->name_len; // size + data
    sprites[i].x_off = sprite->x;
    sprites[i].y_off = sprite->y;
    sprites[i].width = sprite->width;
    sprites[i].height = sprite->height;
    sprites[i].frametime = sprite->frametime;
    // we set the name data offset in the next loop
    sprites[i].name_size = sprite->name_len;
  }
  void* name_data = chima__arena_alloc(arena, total_name_len);
  if (!name_data) {
    RET_ERR(CHIMA_ERROR_OUT_OF_MEMORY);
  }
  header.name_size = total_name_len;

  const size_t name_start = sizeof(header) + (sheet->sprite_count * sizeof(*sprites));
  size_t name_pos = 0;
  for (size_t i = 0; i < sheet->sprite_count; ++i) {
    chima_Sprite* sprite = sheet->sprites + i;
    sprites[i].name_offset = name_pos;
    *(uint32_t*)(((uint8_t*)name_data) + name_pos) = (uint32_t)sprite->name_len;
    memcpy(((uint8_t*)name_data) + name_pos + sizeof(uint32_t), sprite->name, sprite->name_len);
    name_pos += sizeof(uint32_t) + sprite->name_len;
  }

  size_t written;
  written = fwrite(&header, sizeof(header), 1, f);
  if (written != 1) {
    RET_ERR(CHIMA_ERROR_IO);
  }
  written = fwrite(sprites, sizeof(*sprites), sheet->sprite_count, f);
  if (written != sheet->sprite_count) {
    RET_ERR(CHIMA_ERROR_IO);
  }
  written = fwrite(name_data, 1, total_name_len, f);
  if (written != total_name_len) {
    RET_ERR(CHIMA_ERROR_IO);
  }
  // TODO: write the image here

on_end:
  fclose(f);
  return err;
#undef RET_ERR
}

CHIMA_API chima_Status chima_write_sheet_filen(chima_Spritesheet sheet,
                                               chima_ImageFormat image_format,
                                               const char* out_path, size_t out_path_len) {
  if (!sheet) {
    return CHIMA_ERROR_INVALID_ARGUMENT;
  }
  if (!out_path || out_path_len) {
    return CHIMA_ERROR_INVALID_ARGUMENT;
  }

  chima_Arena* arena = sheet->arena;
  char* path = chima__arena_strndup(arena, out_path, out_path_len);
  if (!path) {
    return CHIMA_ERROR_OUT_OF_MEMORY;
  }
  FILE* f = fopen(path, "wb");
  if (!f) {
    return CHIMA_ERROR_IO;
  }
  return write_file_binary(sheet, image_format, f);
}

CHIMA_API chima_Spritesheet chima_load_sheet_file(const char* path) {
  return chima_load_sheet_filen(path, path ? strlen(path) : 0);
}

CHIMA_API chima_Spritesheet chima_load_sheet_filen(const char* path, size_t path_len) {
  if (!path || !path_len) {
    return CHIMA_ENCODE_ERROR(CHIMA_ERROR_INVALID_ARGUMENT);
  }

  char* path_ptr = CHIMA_MALLOC(path_len + 1);
  if (!path_ptr) {
    return CHIMA_ENCODE_ERROR(CHIMA_ERROR_OUT_OF_MEMORY);
  }
  memcpy(path_ptr, path, path_len);
  path_ptr[path_len] = '\0';

  FILE* f = fopen(path_ptr, "rb");
  if (!f) {
    CHIMA_FREE(path_ptr, path_len + 1);
    return CHIMA_ENCODE_ERROR(CHIMA_ERROR_IO);
  }
  chima_Spritesheet sheet = chima_load_sheet_stream(&chima__file_io, f);
  fclose(f);
  CHIMA_FREE(path_ptr, path_len + 1);
  return sheet;
}

CHIMA_API chima_Spritesheet chima_load_sheet_memory(const void* data, size_t size) {
  if (!data || !size) {
    return CHIMA_ENCODE_ERROR(CHIMA_ERROR_INVALID_ARGUMENT);
  }
  chima__MemStream str;
  str.data = data;
  str.size = size;
  str.pos = 0;
  return chima_load_sheet_stream(&chima__mem_io, &str);
}

CHIMA_API chima_Spritesheet chima_load_sheet_stream(const chima_StreamFunc* func, void* src) {
  chima_Arena* arena = NULL;
  chima_Status err = CHIMA_OK;
#define RET_ERR(_err) \
  err = _err;         \
  goto on_err

  if (!func || !func->read || !func->seek || !func->tell || !func->eof) {
    RET_ERR(CHIMA_ERROR_INVALID_ARGUMENT);
  }

  arena = chima__create_arena(CHIMA_ARENA_DEFAULT_BLOCK_SIZE);
  if (!arena) {
    RET_ERR(CHIMA_ERROR_OUT_OF_MEMORY);
  }

  chima__Stream str;
  str.func = *func;
  str.src = src;
  str.status = CHIMA_OK;

  chima__FileHeader header;
  size_t read;
  read = str.func.read(&header, sizeof(header), 1, src);
  if (read != 1) {
    RET_ERR(CHIMA_ERROR_IO);
  }

  // TODO: validate header
  // TODO: read the sprites here

  const size_t sheet_size =
    sizeof(struct chima_Spritesheet_T) +
    (header.image_width * header.image_height * header.image_channels * header.image_depth);

  chima_Spritesheet sheet = chima__arena_alloc(arena, sheet_size);
  if (!sheet) {
    RET_ERR(CHIMA_ERROR_OUT_OF_MEMORY);
  }

  void* data = CHIMA__SHEET_DATA(sheet);
  // TODO: read the image here

  return sheet;

#undef RET_ERR
on_err:
  if (arena) {
    chima__destroy_arena(arena);
  }
  return CHIMA_ENCODE_ERROR(err);
}

CHIMA_API chima_Status chima_sheet_sprites(chima_Spritesheet sheet,
                                           const chima_Sprite** sprites_out,
                                           size_t* sprite_count) {
  if (!sheet || !sprites_out || !sprite_count) {
    return CHIMA_ERROR_INVALID_ARGUMENT;
  }
  *sprites_out = sheet->sprites;
  *sprite_count = sheet->sprite_count;
  return CHIMA_OK;
}

CHIMA_API void* chima_sheet_data(chima_Spritesheet sheet) {
  return sheet ? CHIMA__SHEET_DATA(sheet) : NULL;
}

CHIMA_API uint32_t chima_sheet_width(chima_Spritesheet sheet) {
  return sheet ? sheet->width : 0;
}

CHIMA_API uint32_t chima_sheet_height(chima_Spritesheet sheet) {
  return sheet ? sheet->height : 0;
}

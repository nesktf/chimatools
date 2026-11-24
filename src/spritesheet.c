#include "./chimatools_internal.h"

#include <stdio.h>
#include <string.h>

static const char CHIMA_MAGIC[] = {0x89, 'C', 'H', 'I', 'M', 'A', 0x89, 'A', 'S', 'S', 'E', 'T'};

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
  uint32_t image_size;
  uint8_t image_channels;
  uint8_t image_depth;
  char image_format[7]; // 6 chars + null terminator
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
  chima_Status err = CHIMA_OK;

#define RET_ERR(_err) \
  err = _err;         \
  goto on_end

  chima__FileHeader header = {0};
  memcpy(header.magic, CHIMA_MAGIC, sizeof(CHIMA_MAGIC));
  header.ver_maj = CHIMA_VER_MAJ;
  header.ver_min = CHIMA_VER_MIN;
  header.image_width = sheet->width;
  header.image_height = sheet->height;
  header.image_channels = sheet->channels;
  header.image_depth = sheet->depth;
  header.sprite_count = (uint32_t)sheet->sprite_count;
  header.name_offset =
    (uint32_t)(sizeof(header) + sheet->sprite_count * sizeof(chima__FileSprite));

  assert(sheet->sprite_count > 0);
  chima__FileSprite* sprites =
    chima__arena_alloc(arena, sheet->sprite_count * sizeof(chima__FileSprite));
  if (!sprites) {
    RET_ERR(CHIMA_ERROR_OUT_OF_MEMORY);
  }

  size_t total_name_len = 0;
  for (size_t i = 0; i < sheet->sprite_count; ++i) {
    chima_Sprite* sprite = sheet->sprites + i;
    total_name_len += sizeof(uint32_t) + sprite->name_len;
    sprites[i].x_off = sprite->x;
    sprites[i].y_off = sprite->y;
    sprites[i].width = sprite->width;
    sprites[i].height = sprite->height;
    sprites[i].frametime = sprite->frametime;
    sprites[i].name_size = (uint32_t)sprite->name_len;
  }

  void* name_data = chima__arena_alloc(arena, total_name_len);
  if (!name_data) {
    RET_ERR(CHIMA_ERROR_OUT_OF_MEMORY);
  }
  header.name_size = (uint32_t)total_name_len;
  header.image_offset = (uint32_t)(header.name_offset + total_name_len);

  size_t name_pos = 0;
  for (size_t i = 0; i < sheet->sprite_count; ++i) {
    chima_Sprite* sprite = sheet->sprites + i;
    sprites[i].name_offset = (uint32_t)name_pos;
    *(uint32_t*)(((uint8_t*)name_data) + name_pos) = (uint32_t)sprite->name_len;
    memcpy(((uint8_t*)name_data) + name_pos + sizeof(uint32_t), sprite->name, sprite->name_len);
    name_pos += sizeof(uint32_t) + sprite->name_len;
  }

  const void* image_payload = NULL;
  size_t image_payload_size = 0;
  if (image_format == CHIMA_IMAGE_FORMAT_PNG) {
    memcpy(header.image_format, "PNG", 3);
    image_payload = chima__encode_png(CHIMA__SHEET_DATA(sheet), sheet->width, sheet->height,
                                      sheet->channels, sheet->depth, &image_payload_size, arena);
    if (!image_payload || image_payload_size == 0) {
      RET_ERR(CHIMA_ERROR_IO);
    }
  } else {
    memcpy(header.image_format, "RAWBYT", 6);
    image_payload = CHIMA__SHEET_DATA(sheet);
    image_payload_size = (size_t)sheet->width * sheet->height * sheet->channels * sheet->depth;
  }

  header.image_size = (uint32_t)image_payload_size;

  if (fwrite(&header, sizeof(header), 1, f) != 1) {
    RET_ERR(CHIMA_ERROR_IO);
  }
  if (fwrite(sprites, sizeof(*sprites), sheet->sprite_count, f) != sheet->sprite_count) {
    RET_ERR(CHIMA_ERROR_IO);
  }
  if (fwrite(name_data, 1, total_name_len, f) != total_name_len) {
    RET_ERR(CHIMA_ERROR_IO);
  }
  if (fwrite(image_payload, 1, image_payload_size, f) != image_payload_size) {
    RET_ERR(CHIMA_ERROR_IO);
  }

on_end:
  fclose(f);
  return err;
#undef RET_ERR
}

CHIMA_API chima_Status chima_write_sheet_filen(chima_Spritesheet sheet,
                                               chima_ImageFormat image_format,
                                               const char* out_path, size_t out_path_len) {
  if (!sheet || !out_path || out_path_len == 0) {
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

CHIMA_API chima_Status chima_write_sheet_file(chima_Spritesheet sheet,
                                              chima_ImageFormat image_format,
                                              const char* out_path) {
  return chima_write_sheet_filen(sheet, image_format, out_path, out_path ? strlen(out_path) : 0);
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

  chima__FileHeader header;
  size_t read_bytes = func->read(&header, sizeof(header), 1, src);
  if (read_bytes != 1) {
    RET_ERR(CHIMA_ERROR_IO);
  }

  if (memcmp(header.magic, CHIMA_MAGIC, sizeof(CHIMA_MAGIC)) != 0) {
    RET_ERR(CHIMA_ERROR_INVALID_SIGNATURE);
  }
  if (header.ver_maj != CHIMA_VER_MAJ || header.sprite_count == 0 || header.image_width == 0 ||
      header.image_height == 0 || header.image_channels == 0) {
    RET_ERR(CHIMA_ERROR_CORRUPT_DATA);
  }
  if (header.image_depth != CHIMA_DEPTH_8U && header.image_depth != CHIMA_DEPTH_16U &&
      header.image_depth != CHIMA_DEPTH_32F) {
    RET_ERR(CHIMA_ERROR_CORRUPT_DATA);
  }

  arena = chima__create_arena(CHIMA_ARENA_DEFAULT_BLOCK_SIZE);
  if (!arena) {
    RET_ERR(CHIMA_ERROR_OUT_OF_MEMORY);
  }

  const size_t pixel_bytes =
    (size_t)header.image_width * header.image_height * header.image_channels * header.image_depth;
  const size_t sheet_size = sizeof(struct chima_Spritesheet_T) + pixel_bytes;

  chima_Spritesheet sheet = chima__arena_alloc(arena, sheet_size);
  if (!sheet) {
    RET_ERR(CHIMA_ERROR_OUT_OF_MEMORY);
  }

  sheet->arena = arena;
  sheet->width = header.image_width;
  sheet->height = header.image_height;
  sheet->depth = header.image_depth;
  sheet->channels = header.image_channels;
  sheet->sprite_count = header.sprite_count;

  chima__FileSprite* file_sprites =
    chima__arena_alloc(arena, header.sprite_count * sizeof(chima__FileSprite));
  if (!file_sprites) {
    RET_ERR(CHIMA_ERROR_OUT_OF_MEMORY);
  }

  read_bytes = func->read(file_sprites, sizeof(chima__FileSprite), header.sprite_count, src);
  if (read_bytes != header.sprite_count) {
    RET_ERR(CHIMA_ERROR_IO);
  }

  void* name_data = chima__arena_alloc(arena, header.name_size);
  if (!name_data && header.name_size > 0) {
    RET_ERR(CHIMA_ERROR_OUT_OF_MEMORY);
  }
  if (header.name_size > 0) {
    read_bytes = func->read(name_data, 1, header.name_size, src);
    if (read_bytes != header.name_size) {
      RET_ERR(CHIMA_ERROR_IO);
    }
  }

  sheet->sprites = chima__arena_alloc(arena, header.sprite_count * sizeof(chima_Sprite));
  if (!sheet->sprites) {
    RET_ERR(CHIMA_ERROR_OUT_OF_MEMORY);
  }

  for (size_t i = 0; i < header.sprite_count; ++i) {
    sheet->sprites[i].x = file_sprites[i].x_off;
    sheet->sprites[i].y = file_sprites[i].y_off;
    sheet->sprites[i].width = file_sprites[i].width;
    sheet->sprites[i].height = file_sprites[i].height;
    sheet->sprites[i].frametime = file_sprites[i].frametime;
    sheet->sprites[i].name_len = file_sprites[i].name_size;

    const char* nptr = (const char*)name_data + file_sprites[i].name_offset + sizeof(uint32_t);
    sheet->sprites[i].name = chima__arena_strndup(arena, nptr, file_sprites[i].name_size);
  }

  func->seek(src, (long)header.image_offset, CHIMA_SEEK_SET);

  if (memcmp(header.image_format, "RAWBYT", 6) == 0) {
    read_bytes = func->read(CHIMA__SHEET_DATA(sheet), 1, pixel_bytes, src);
    if (read_bytes != pixel_bytes) {
      RET_ERR(CHIMA_ERROR_IO);
    }
  } else if (memcmp(header.image_format, "PNG", 3) == 0) {
    const size_t png_size = header.image_size;
    if (png_size == 0) {
      RET_ERR(CHIMA_ERROR_CORRUPT_DATA);
    }
    void* png_buf = chima__arena_alloc(arena, png_size);
    if (!png_buf) {
      RET_ERR(CHIMA_ERROR_OUT_OF_MEMORY);
    }
    read_bytes = func->read(png_buf, 1, png_size, src);
    if (read_bytes != png_size) {
      RET_ERR(CHIMA_ERROR_IO);
    }

    chima_Image decoded = chima_load_image_memory(png_buf, png_size, header.image_depth, 0);
    if (CHIMA_CHECK(decoded) != CHIMA_OK) {
      RET_ERR(CHIMA_CHECK(decoded));
    }
    memcpy(CHIMA__SHEET_DATA(sheet), chima_image_data(decoded), pixel_bytes);
    chima_destroy_image(decoded);
  } else {
    RET_ERR(CHIMA_ERROR_UNSUPPORTED);
  }

  return sheet;

on_err:
  if (arena) {
    chima__destroy_arena(arena);
  }
  return CHIMA_ENCODE_ERROR(err);
#undef RET_ERR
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
  CHIMA_FREE(path_ptr, path_len + 1);
  if (!f) {
    return CHIMA_ENCODE_ERROR(CHIMA_ERROR_IO);
  }
  chima_Spritesheet sheet = chima_load_sheet_stream(&chima__file_io, f);
  fclose(f);
  return sheet;
}

CHIMA_API chima_Spritesheet chima_load_sheet_file(const char* path) {
  return chima_load_sheet_filen(path, path ? strlen(path) : 0);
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

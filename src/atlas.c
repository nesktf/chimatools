#include "./chimatools_internal.h"

#define STB_RECT_PACK_IMPLEMENTATION
#define STBRP_STATIC
#include "./stb/stb_rect_pack.h"

#include <stdio.h>
#include <string.h>

CHIMA_API chima_AtlasBuff chima_create_atlas_buff(void) {
  chima_Arena* arena = NULL;
  chima_Status err = CHIMA_OK;
#define RET_ERR(_err) \
  err = _err;         \
  goto on_err

  arena = chima__create_arena(CHIMA_ARENA_DEFAULT_BLOCK_SIZE);
  if (!arena) {
    RET_ERR(CHIMA_ERROR_OUT_OF_MEMORY);
  }
  chima_AtlasBuff atlas = chima__arena_alloc(arena, sizeof(struct chima_AtlasBuff_T));
  if (!atlas) {
    RET_ERR(CHIMA_ERROR_OUT_OF_MEMORY);
  }
  atlas->arena = arena;
  atlas->head = NULL;
  atlas->current = NULL;
  atlas->count = 0;
  return atlas;

on_err:
  if (arena) {
    chima__destroy_arena(arena);
  }
  return CHIMA_ENCODE_ERROR(err);
#undef RET_ERR
}

CHIMA_API void chima_destroy_atlas_buff(chima_AtlasBuff atlas) {
  if (!atlas) {
    return;
  }
  chima__destroy_arena(atlas->arena);
}

CHIMA_API void chima_atlas_clear(chima_AtlasBuff atlas) {
  if (!atlas) {
    return;
  }
  atlas->head = NULL;
  atlas->current = NULL;
  atlas->count = 0;
  chima__arena_reset_offset(atlas->arena, sizeof(struct chima_AtlasBuff_T));
}

static chima_Status append_atlas_entry(chima_AtlasBuff atlas, const void* data, uint32_t width,
                                       uint32_t height, uint32_t row_stride,
                                       chima_ImageDepth depth, uint32_t frametime,
                                       const char* name, size_t name_len) {
  assert(atlas);
  assert(data);
  assert(width > 0);
  assert(height > 0);
  assert(depth == CHIMA_DEPTH_8U || depth == CHIMA_DEPTH_16U || depth == CHIMA_DEPTH_32F);
  assert(name && name_len > 0);

  chima__AtlasEntry* entry = chima__arena_alloc(atlas->arena, sizeof(chima__AtlasEntry));
  if (!entry) {
    return CHIMA_ERROR_OUT_OF_MEMORY;
  }

  if (!atlas->head) {
    atlas->head = entry;
  } else {
    assert(atlas->current);
    atlas->current->next = entry;
  }
  atlas->current = entry;
  ++atlas->count;

  entry->data = data;
  entry->width = width;
  entry->height = height;
  entry->row_stride = row_stride;
  entry->depth = depth;
  entry->channels = 4;
  entry->frametime = frametime;
  entry->next = NULL;

  entry->name = chima__arena_strndup(atlas->arena, name, name_len);
  if (!entry->name) {
    return CHIMA_ERROR_OUT_OF_MEMORY;
  }
  entry->name_len = name_len;

  return CHIMA_OK;
}

CHIMA_API chima_Status chima_atlas_append(chima_AtlasBuff atlas, chima_Image image,
                                          uint32_t frametime, const char* name) {
  return chima_atlas_appendn(atlas, image, frametime, name, name ? strlen(name) : 0);
}

CHIMA_API chima_Status chima_atlas_appendn(chima_AtlasBuff atlas, chima_Image image,
                                           uint32_t frametime, const char* name, size_t name_len) {
  if (!atlas || !image || CHIMA_CHECK(image) != CHIMA_OK) {
    return CHIMA_ERROR_INVALID_ARGUMENT;
  }

  char name_buff[64];
  if (!name || name_len == 0) {
    int written = snprintf(name_buff, sizeof(name_buff), "sprite%u", atlas->count);
    assert(written > 0);
    name = name_buff;
    name_len = (size_t)written;
  }
  return append_atlas_entry(atlas, CHIMA__IMAGE_DATA(image), image->width, image->height, 0,
                            image->depth, frametime, name, name_len);
}

CHIMA_API chima_Status chima_atlas_append_data(chima_AtlasBuff atlas, const void* data,
                                               uint32_t width, uint32_t height,
                                               chima_ImageDepth depth, uint32_t frametime,
                                               const char* name) {

  return chima_atlas_append_datan(atlas, data, width, height, depth, frametime, name,
                                  name ? strlen(name) : 0);
}

CHIMA_API chima_Status chima_atlas_append_datan(chima_AtlasBuff atlas, const void* data,
                                                uint32_t width, uint32_t height,
                                                chima_ImageDepth depth, uint32_t frametime,
                                                const char* name, size_t name_len) {
  if (!atlas) {
    return CHIMA_ERROR_INVALID_ARGUMENT;
  }
  if (!data || !width || !height) {
    return CHIMA_ERROR_INVALID_ARGUMENT;
  }
  if (depth != CHIMA_DEPTH_8U && depth != CHIMA_DEPTH_16U && depth != CHIMA_DEPTH_32F) {
    return CHIMA_ERROR_INVALID_ARGUMENT;
  }

  char name_buff[64];
  if (!name || name_len == 0) {
    int written = snprintf(name_buff, sizeof(name_buff), "sprite%u", atlas->count);
    assert(written > 0);
    name = name_buff;
    name_len = (size_t)written;
  }

  return append_atlas_entry(atlas, data, width, height, 0, depth, frametime, name, name_len);
}

CHIMA_API chima_Status chima_atlas_append_subdata(chima_AtlasBuff atlas, const void* data,
                                                  uint32_t x, uint32_t y, uint32_t width,
                                                  uint32_t height, uint32_t src_width_stride,
                                                  chima_ImageDepth depth, uint32_t frametime,
                                                  const char* name) {
  return chima_atlas_append_subdatan(atlas, data, x, y, width, height, src_width_stride, depth,
                                     frametime, name, name ? strlen(name) : 0);
}

CHIMA_API chima_Status chima_atlas_append_subdatan(chima_AtlasBuff atlas, const void* data,
                                                   uint32_t x, uint32_t y, uint32_t width,
                                                   uint32_t height, uint32_t src_width_stride,
                                                   chima_ImageDepth depth, uint32_t frametime,
                                                   const char* name, size_t name_len) {
  if (!atlas || !data || !width || !height) {
    return CHIMA_ERROR_INVALID_ARGUMENT;
  }
  if (depth != CHIMA_DEPTH_8U && depth != CHIMA_DEPTH_16U && depth != CHIMA_DEPTH_32F) {
    return CHIMA_ERROR_INVALID_ARGUMENT;
  }
  if (x > src_width_stride || width > src_width_stride - x) {
    return CHIMA_ERROR_INVALID_ARGUMENT;
  }

  char name_buff[64];
  if (!name || name_len == 0) {
    int written = snprintf(name_buff, sizeof(name_buff), "sprite%u", atlas->count);
    assert(written > 0);
    name = name_buff;
    name_len = (size_t)written;
  }

  const size_t pixel_bytes = 4 * (size_t)depth;
  const uint8_t* sub_data =
    (const uint8_t*)data + (((size_t)y * src_width_stride) + x) * pixel_bytes;

  return append_atlas_entry(atlas, sub_data, width, height, src_width_stride, depth, frametime,
                            name, name_len);
}

CHIMA_API chima_Status chima_atlas_append_subimage(chima_AtlasBuff atlas, chima_Image image,
                                                   uint32_t x, uint32_t y, uint32_t width,
                                                   uint32_t height, uint32_t frametime,
                                                   const char* name) {
  return chima_atlas_append_subimagen(atlas, image, x, y, width, height, frametime, name,
                                      name ? strlen(name) : 0);
}

CHIMA_API chima_Status chima_atlas_append_subimagen(chima_AtlasBuff atlas, chima_Image image,
                                                    uint32_t x, uint32_t y, uint32_t width,
                                                    uint32_t height, uint32_t frametime,
                                                    const char* name, size_t name_len) {
  if (!atlas || !image || CHIMA_CHECK(image) != CHIMA_OK || !width || !height) {
    return CHIMA_ERROR_INVALID_ARGUMENT;
  }
  if (x > image->width || width > image->width - x || y > image->height ||
      height > image->height - y) {
    return CHIMA_ERROR_INVALID_ARGUMENT;
  }

  return chima_atlas_append_subdatan(atlas, CHIMA__IMAGE_DATA(image), x, y, width, height,
                                     image->width, image->depth, frametime, name, name_len);
}

CHIMA_API chima_Status chima_atlas_append_anim(chima_AtlasBuff atlas, chima_ImageAnim anim,
                                               const char* basename) {
  return chima_atlas_append_animn(atlas, anim, basename, basename ? strlen(basename) : 0);
}

CHIMA_API chima_Status chima_atlas_append_animn(chima_AtlasBuff atlas, chima_ImageAnim anim,
                                                const char* basename, size_t basename_len) {
  if (!atlas) {
    return CHIMA_ERROR_INVALID_ARGUMENT;
  }

  if (!basename || basename_len == 0) {
    basename = "anim";
    basename_len = 4;
  }

  const size_t buff_sz = basename_len + 64;
  char* name_buff = chima__arena_alloc(atlas->arena, buff_sz);
  if (!name_buff) {
    return CHIMA_ERROR_OUT_OF_MEMORY;
  }

  chima_Status err;
  for (size_t i = 0; i < anim->image_count; ++i) {
    int written = snprintf(name_buff, buff_sz, "%.*s_frame%zu", (int)basename_len, basename, i);
    assert(written > 0);
    err = append_atlas_entry(atlas, anim->images[i].data, anim->images[i].width,
                             anim->images[i].height, 0, anim->images[i].depth,
                             anim->images[i].frametime, name_buff, (size_t)written);
    if (err) {
      return err;
    }
  }
  return CHIMA_OK;
}

static uint32_t next_pow2(uint32_t v) {
  if (v <= 1) {
    return 1;
  }
  --v;
  v |= v >> 1;
  v |= v >> 2;
  v |= v >> 4;
  v |= v >> 8;
  v |= v >> 16;
  return v + 1;
}

static void fill_background(void* data, uint32_t width, uint32_t height, chima_ImageDepth depth,
                            const chima_Color4* color) {
  const chima_Color4 col = color ? *color : (chima_Color4){0, 0, 0, 0};
  const size_t pixel_count = (size_t)width * height;
  switch (depth) {
    case CHIMA_DEPTH_8U: {
      uint8_t* dst = data;
      for (size_t i = 0; i < pixel_count; ++i) {
        dst[i * 4 + 0] = col.r;
        dst[i * 4 + 1] = col.g;
        dst[i * 4 + 2] = col.b;
        dst[i * 4 + 3] = col.a;
      }
    } break;
    case CHIMA_DEPTH_16U: {
      uint16_t* dst = data;
      const uint16_t r = (uint16_t)col.r * 257;
      const uint16_t g = (uint16_t)col.g * 257;
      const uint16_t b = (uint16_t)col.b * 257;
      const uint16_t a = (uint16_t)col.a * 257;
      for (size_t i = 0; i < pixel_count; ++i) {
        dst[i * 4 + 0] = r;
        dst[i * 4 + 1] = g;
        dst[i * 4 + 2] = b;
        dst[i * 4 + 3] = a;
      }
    } break;
    case CHIMA_DEPTH_32F: {
      float* dst = data;
      const float r = (float)col.r / 255.0f;
      const float g = (float)col.g / 255.0f;
      const float b = (float)col.b / 255.0f;
      const float a = (float)col.a / 255.0f;
      for (size_t i = 0; i < pixel_count; ++i) {
        dst[i * 4 + 0] = r;
        dst[i * 4 + 1] = g;
        dst[i * 4 + 2] = b;
        dst[i * 4 + 3] = a;
      }
    } break;
  }
}

static void copy_pixels_converted(void* dst_row, const void* src_row, uint32_t width,
                                  chima_ImageDepth dst_depth, chima_ImageDepth src_depth) {
  if (dst_depth == src_depth) {
    memcpy(dst_row, src_row, (size_t)width * 4 * dst_depth);
    return;
  }

  const size_t count = (size_t)width * 4;
  if (src_depth == CHIMA_DEPTH_8U && dst_depth == CHIMA_DEPTH_16U) {
    const uint8_t* s = src_row;
    uint16_t* d = dst_row;
    for (size_t i = 0; i < count; ++i) {
      d[i] = (uint16_t)s[i] * 257;
    }
  } else if (src_depth == CHIMA_DEPTH_8U && dst_depth == CHIMA_DEPTH_32F) {
    const uint8_t* s = src_row;
    float* d = dst_row;
    for (size_t i = 0; i < count; ++i) {
      d[i] = (float)s[i] / 255.0f;
    }
  } else if (src_depth == CHIMA_DEPTH_16U && dst_depth == CHIMA_DEPTH_8U) {
    const uint16_t* s = src_row;
    uint8_t* d = dst_row;
    for (size_t i = 0; i < count; ++i) {
      d[i] = (uint8_t)(s[i] / 257);
    }
  } else if (src_depth == CHIMA_DEPTH_16U && dst_depth == CHIMA_DEPTH_32F) {
    const uint16_t* s = src_row;
    float* d = dst_row;
    for (size_t i = 0; i < count; ++i) {
      d[i] = (float)s[i] / 65535.0f;
    }
  } else if (src_depth == CHIMA_DEPTH_32F && dst_depth == CHIMA_DEPTH_8U) {
    const float* s = src_row;
    uint8_t* d = dst_row;
    for (size_t i = 0; i < count; ++i) {
      float v = s[i] * 255.0f;
      d[i] = (uint8_t)(v < 0.0f ? 0 : (v > 255.0f ? 255 : (int)v));
    }
  } else if (src_depth == CHIMA_DEPTH_32F && dst_depth == CHIMA_DEPTH_16U) {
    const float* s = src_row;
    uint16_t* d = dst_row;
    for (size_t i = 0; i < count; ++i) {
      float v = s[i] * 65535.0f;
      d[i] = (uint16_t)(v < 0.0f ? 0 : (v > 65535.0f ? 65535 : (int)v));
    }
  }
}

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

  if (depth != CHIMA_DEPTH_8U && depth != CHIMA_DEPTH_16U && depth != CHIMA_DEPTH_32F) {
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
  const uint32_t max_height = (opts && opts->max_height > 0) ? opts->max_height : 16384;
  const uint32_t max_width = (opts && opts->max_width > 0) ? opts->max_width : 16384;
  const uint32_t padding = opts ? opts->padding : 0;

  const size_t sprite_count = atlas->count;
  stbrp_rect* rects = chima__arena_alloc(arena, sprite_count * sizeof(stbrp_rect));
  if (!rects) {
    RET_ERR(CHIMA_ERROR_OUT_OF_MEMORY);
  }

  chima__AtlasEntry* entry = atlas->head;
  uint32_t max_entry_w = 0, max_entry_h = 0;
  size_t total_area = 0;
  for (size_t i = 0; i < sprite_count && entry; ++i, entry = entry->next) {
    rects[i].id = (int)i;
    rects[i].w = (stbrp_coord)(entry->width + padding);
    rects[i].h = (stbrp_coord)(entry->height + padding);
    rects[i].x = 0;
    rects[i].y = 0;
    rects[i].was_packed = 0;

    if (entry->width > max_entry_w) {
      max_entry_w = entry->width;
    }
    if (entry->height > max_entry_h) {
      max_entry_h = entry->height;
    }
    total_area += (size_t)rects[i].w * rects[i].h;
  }

  uint32_t sheet_w = 0, sheet_h = 0;
  if (method == CHIMA_PACK_ROWS) {
    sheet_w = max_entry_w + 2 * padding;
    uint32_t cur_y = padding;
    entry = atlas->head;
    for (size_t i = 0; i < sprite_count && entry; ++i, entry = entry->next) {
      rects[i].x = (stbrp_coord)padding;
      rects[i].y = (stbrp_coord)cur_y;
      rects[i].was_packed = 1;
      cur_y += entry->height + padding;
    }
    sheet_h = cur_y;

    if (flags & CHIMA_SHEET_BASE2_DIMS) {
      sheet_w = next_pow2(sheet_w);
      sheet_h = next_pow2(sheet_h);
    }
    if (flags & CHIMA_SHEET_SQUARE_DIMS) {
      uint32_t s = sheet_w > sheet_h ? sheet_w : sheet_h;
      sheet_w = s;
      sheet_h = s;
    }
  } else if (method == CHIMA_PACK_COLS) {
    sheet_h = max_entry_h + 2 * padding;
    uint32_t cur_x = padding;
    entry = atlas->head;
    for (size_t i = 0; i < sprite_count && entry; ++i, entry = entry->next) {
      rects[i].x = (stbrp_coord)cur_x;
      rects[i].y = (stbrp_coord)padding;
      rects[i].was_packed = 1;
      cur_x += entry->width + padding;
    }
    sheet_w = cur_x;

    if (flags & CHIMA_SHEET_BASE2_DIMS) {
      sheet_w = next_pow2(sheet_w);
      sheet_h = next_pow2(sheet_h);
    }
    if (flags & CHIMA_SHEET_SQUARE_DIMS) {
      uint32_t s = sheet_w > sheet_h ? sheet_w : sheet_h;
      sheet_w = s;
      sheet_h = s;
    }
  } else {
    sheet_w = next_pow2(max_entry_w + padding);
    sheet_h = next_pow2(max_entry_h + padding);
    while ((size_t)sheet_w * sheet_h < total_area) {
      if (sheet_w <= sheet_h) {
        sheet_w *= 2;
      } else {
        sheet_h *= 2;
      }
    }
    if (flags & CHIMA_SHEET_SQUARE_DIMS) {
      sheet_w = sheet_w > sheet_h ? sheet_w : sheet_h;
      sheet_h = sheet_w;
    }

    const int heuristic = (method == CHIMA_PACK_SKYLINE_BL)
                          ? STBRP_HEURISTIC_Skyline_BL_sortHeight
                          : STBRP_HEURISTIC_Skyline_BF_sortHeight;

    for (;;) {
      if (sheet_w > max_width || sheet_h > max_height) {
        RET_ERR(CHIMA_ERROR_INVALID_ARGUMENT);
      }

      const size_t arena_save = chima__arena_save_offset(arena);
      stbrp_node* nodes = chima__arena_alloc(arena, sheet_w * sizeof(stbrp_node));
      if (!nodes) {
        RET_ERR(CHIMA_ERROR_OUT_OF_MEMORY);
      }

      stbrp_context context;
      stbrp_init_target(&context, (int)sheet_w, (int)sheet_h, nodes, (int)sheet_w);
      stbrp_setup_heuristic(&context, heuristic);

      int all_packed = stbrp_pack_rects(&context, rects, (int)sprite_count);
      chima__arena_reset_offset(arena, arena_save);

      if (all_packed) {
        break;
      }

      if (flags & CHIMA_SHEET_SQUARE_DIMS) {
        sheet_w *= 2;
        sheet_h *= 2;
      } else if (flags & CHIMA_SHEET_BASE2_DIMS) {
        if (sheet_w <= sheet_h) {
          sheet_w *= 2;
        } else {
          sheet_h *= 2;
        }
      } else {
        if (sheet_w <= sheet_h) {
          sheet_w = (uint32_t)(sheet_w * 1.4f) + 1;
        } else {
          sheet_h = (uint32_t)(sheet_h * 1.4f) + 1;
        }
      }
    }
  }

  if (sheet_w > max_width || sheet_h > max_height) {
    RET_ERR(CHIMA_ERROR_INVALID_ARGUMENT);
  }

  const size_t pixel_bytes = (size_t)sheet_w * sheet_h * 4 * depth;
  const size_t total_sheet_size = sizeof(struct chima_Spritesheet_T) + pixel_bytes;
  chima_Spritesheet sheet = chima__arena_alloc(arena, total_sheet_size);
  if (!sheet) {
    RET_ERR(CHIMA_ERROR_OUT_OF_MEMORY);
  }

  sheet->arena = arena;
  sheet->width = sheet_w;
  sheet->height = sheet_h;
  sheet->depth = depth;
  sheet->channels = 4;
  sheet->sprite_count = sprite_count;
  sheet->sprites = chima__arena_alloc(arena, sprite_count * sizeof(chima_Sprite));
  if (!sheet->sprites) {
    RET_ERR(CHIMA_ERROR_OUT_OF_MEMORY);
  }

  fill_background(CHIMA__SHEET_DATA(sheet), sheet_w, sheet_h, depth, &background);

  const size_t dst_row_stride = (size_t)sheet_w * 4 * depth;
  uint8_t* dst_base = CHIMA__SHEET_DATA(sheet);

  entry = atlas->head;
  for (size_t i = 0; i < sprite_count && entry; ++i, entry = entry->next) {
    sheet->sprites[i].name = entry->name;
    sheet->sprites[i].name_len = entry->name_len;
    sheet->sprites[i].x = (uint32_t)rects[i].x;
    sheet->sprites[i].y = (uint32_t)rects[i].y;
    sheet->sprites[i].width = entry->width;
    sheet->sprites[i].height = entry->height;
    sheet->sprites[i].frametime = entry->frametime;

    const uint32_t src_stride_px = entry->row_stride ? entry->row_stride : entry->width;
    const size_t src_row_stride = (size_t)src_stride_px * 4 * entry->depth;
    const uint8_t* src_base = entry->data;
    for (uint32_t r = 0; r < entry->height; ++r) {
      uint8_t* dst_row =
        dst_base + ((size_t)(rects[i].y + r) * dst_row_stride) + ((size_t)rects[i].x * 4 * depth);
      const uint8_t* src_row = src_base + ((size_t)r * src_row_stride);
      copy_pixels_converted(dst_row, src_row, entry->width, depth, entry->depth);
    }
  }

  if (flags & CHIMA_SHEET_FLIP_Y) {
    const size_t pos = chima__arena_save_offset(arena);
    uint8_t* row_tmp = chima__arena_alloc(arena, dst_row_stride);
    if (!row_tmp) {
      RET_ERR(CHIMA_ERROR_OUT_OF_MEMORY);
    }
    for (uint32_t y = 0; y < sheet_h / 2; ++y) {
      uint8_t* r1 = dst_base + ((size_t)y * dst_row_stride);
      uint8_t* r2 = dst_base + ((size_t)(sheet_h - 1 - y) * dst_row_stride);
      memcpy(row_tmp, r1, dst_row_stride);
      memcpy(r1, r2, dst_row_stride);
      memcpy(r2, row_tmp, dst_row_stride);
    }
    for (size_t i = 0; i < sprite_count; ++i) {
      sheet->sprites[i].y = sheet_h - (sheet->sprites[i].y + sheet->sprites[i].height);
    }
  }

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

CHIMA_API uint8_t chima_sheet_channels(chima_Spritesheet sheet) {
  return sheet ? sheet->channels : 0;
}

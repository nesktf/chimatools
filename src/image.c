#include "./chimatools_internal.h"

#include <stdio.h>
#include <string.h>

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_NO_FAILURE_STRINGS
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_ONLY_BMP
#define STBI_ONLY_GIF
#define STBI_MALLOC(sz)        CHIMA_MALLOC(sz)
#define STBI_REALLOC(p, newsz) CHIMA_REALLOC(p, 0, newsz)
#define STBI_FREE(p)           CHIMA_FREE(p, 0)
#include "./stb/stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STB_IMAGE_WRITE_STATIC
#define STBIW_MALLOC  STBI_MALLOC
#define STBIW_REALLOC STBI_REALLOC
#define STBIW_FREE    STBI_FREE
#include "./stb/stb_image_write.h"

CHIMA_API chima_Image chima_blank_image(uint32_t width, uint32_t height, chima_ImageDepth depth,
                                        const chima_Color4* color) {
  if (depth != CHIMA_DEPTH_8U && depth != CHIMA_DEPTH_16U && depth != CHIMA_DEPTH_32F) {
    return CHIMA_ENCODE_ERROR(CHIMA_ERROR_INVALID_ARGUMENT);
  }
  width = width == 0 ? 1 : width;
  height = height == 0 ? 1 : height;
  static const uint8_t channels = 4;
  const size_t pixel_bytes = (size_t)width * height * channels * depth;
  const size_t total_size = sizeof(struct chima_Image_T) + pixel_bytes;
  chima_Image image = CHIMA_MALLOC(total_size);
  if (!image) {
    return CHIMA_ENCODE_ERROR(CHIMA_ERROR_OUT_OF_MEMORY);
  }

  image->width = width;
  image->height = height;
  image->depth = depth;
  image->channels = channels;

  uint8_t* dst = CHIMA__IMAGE_DATA(image);
  const chima_Color4 col = color ? *color : (chima_Color4){255, 255, 255, 255};
  const size_t pixel_count = (size_t)width * height;
  switch (depth) {
    case CHIMA_DEPTH_8U: {
      for (size_t i = 0; i < pixel_count; ++i) {
        dst[i * 4 + 0] = col.r;
        dst[i * 4 + 1] = col.g;
        dst[i * 4 + 2] = col.b;
        dst[i * 4 + 3] = col.a;
      }
    } break;
    case CHIMA_DEPTH_16U: {
      uint16_t* dst16 = (uint16_t*)dst;
      const uint16_t r = (uint16_t)col.r * 257;
      const uint16_t g = (uint16_t)col.g * 257;
      const uint16_t b = (uint16_t)col.b * 257;
      const uint16_t a = (uint16_t)col.a * 257;
      for (size_t i = 0; i < pixel_count; ++i) {
        dst16[i * 4 + 0] = r;
        dst16[i * 4 + 1] = g;
        dst16[i * 4 + 2] = b;
        dst16[i * 4 + 3] = a;
      }
    } break;
    case CHIMA_DEPTH_32F: {
      float* dst32 = (float*)dst;
      const float r = (float)col.r / 255.0f;
      const float g = (float)col.g / 255.0f;
      const float b = (float)col.b / 255.0f;
      const float a = (float)col.a / 255.0f;
      for (size_t i = 0; i < pixel_count; ++i) {
        dst32[i * 4 + 0] = r;
        dst32[i * 4 + 1] = g;
        dst32[i * 4 + 2] = b;
        dst32[i * 4 + 3] = a;
      }
    } break;
  }

  return image;
}

static int stbi_cb_read(chima__Stream* s, char* data, int size) {
  assert(s);
  return (int)s->func.read(data, 1, (size_t)size, s->src);
}

static void stbi_cb_skip(chima__Stream* s, int n) {
  assert(s);
  s->func.seek(s->src, (long)n, CHIMA_SEEK_CUR);
}

static int stbi_cb_eof(chima__Stream* s) {
  assert(s);
  return s->func.eof(s->src);
}

static const stbi_io_callbacks s_stbi_cbs = {
  .read = (int (*)(void*, char*, int))stbi_cb_read,
  .skip = (void (*)(void*, int))stbi_cb_skip,
  .eof = (int (*)(void*))stbi_cb_eof,
};

static void flip_image_y(void* data, uint32_t width, uint32_t height, size_t row_stride) {
  UNUSED(width);
  uint8_t* row_tmp = CHIMA_MALLOC(row_stride);
  if (!row_tmp) {
    return;
  }
  uint8_t* pixels = (uint8_t*)data;
  for (uint32_t y = 0; y < height / 2; ++y) {
    uint8_t* r1 = pixels + (size_t)y * row_stride;
    uint8_t* r2 = pixels + (size_t)(height - 1 - y) * row_stride;
    memcpy(row_tmp, r1, row_stride);
    memcpy(r1, r2, row_stride);
    memcpy(r2, row_tmp, row_stride);
  }
  CHIMA_FREE(row_tmp, row_stride);
}

CHIMA_API chima_Image chima_load_image_stream(const chima_StreamFunc* func, void* src,
                                              chima_ImageDepth depth, uint32_t flags) {
  if (!func || !func->read || !func->seek || !func->tell || !func->eof) {
    return CHIMA_ENCODE_ERROR(CHIMA_ERROR_INVALID_ARGUMENT);
  }
  if (depth != CHIMA_DEPTH_8U && depth != CHIMA_DEPTH_16U && depth != CHIMA_DEPTH_32F) {
    return CHIMA_ENCODE_ERROR(CHIMA_ERROR_INVALID_ARGUMENT);
  }

  chima__Stream str;
  str.func = *func;
  str.src = src;
  str.status = CHIMA_OK;

  int w, h, comp;
  void* raw;
  static const int req_comp = 4;
  if (depth == CHIMA_DEPTH_8U) {
    raw = stbi_load_from_callbacks(&s_stbi_cbs, &str, &w, &h, &comp, req_comp);
  } else if (depth == CHIMA_DEPTH_16U) {
    raw = stbi_load_16_from_callbacks(&s_stbi_cbs, &str, &w, &h, &comp, req_comp);
  } else if (depth == CHIMA_DEPTH_32F) {
    raw = stbi_loadf_from_callbacks(&s_stbi_cbs, &str, &w, &h, &comp, req_comp);
  }

  if (!raw) {
    return CHIMA_ENCODE_ERROR(CHIMA_ERROR_CORRUPT_DATA);
  }

  const size_t pixel_bytes = (size_t)w * h * req_comp * depth;
  const size_t total_size = sizeof(struct chima_Image_T) + pixel_bytes;
  chima_Image image = CHIMA_MALLOC(total_size);
  if (!image) {
    stbi_image_free(raw);
    return CHIMA_ENCODE_ERROR(CHIMA_ERROR_OUT_OF_MEMORY);
  }

  image->width = (uint32_t)w;
  image->height = (uint32_t)h;
  image->depth = depth;
  image->channels = (uint8_t)req_comp;
  memcpy(CHIMA__IMAGE_DATA(image), raw, pixel_bytes);
  stbi_image_free(raw);

  if (flags & CHIMA_IMAGE_FLIP_Y) {
    flip_image_y(CHIMA__IMAGE_DATA(image), image->width, image->height,
                 (size_t)w * req_comp * depth);
  }

  return image;
}

const chima_StreamFunc chima__file_io = (chima_StreamFunc){
  .read = (PFN_chima_read_func)fread,
  .seek = (PFN_chima_seek_func)fseek,
  .tell = (PFN_chima_tell_func)ftell,
  .eof = (PFN_chima_eof_func)feof,
};
static_assert(CHIMA_SEEK_CUR == SEEK_CUR, "SEEK_CUR mismatch");
static_assert(CHIMA_SEEK_END == SEEK_END, "SEEK_END mismatch");
static_assert(CHIMA_SEEK_SET == SEEK_SET, "SEEK_SET mismatch");

CHIMA_API chima_Image chima_load_image_file(const char* path, chima_ImageDepth depth,
                                            uint32_t flags) {
  if (!path) {
    return CHIMA_ENCODE_ERROR(CHIMA_ERROR_INVALID_ARGUMENT);
  }
  return chima_load_image_filen(path, strlen(path), depth, flags);
}

CHIMA_API chima_Image chima_load_image_filen(const char* path, size_t path_len,
                                             chima_ImageDepth depth, uint32_t flags) {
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

  chima_Image image = chima_load_image_stream(&chima__file_io, f, depth, flags);
  fclose(f);
  return image;
}

static size_t mem_read(void* buff, size_t sz, size_t nmemb, chima__MemStream* m) {
  assert(m);
  if (!buff || sz == 0 || nmemb == 0 || m->pos >= m->size) {
    return 0;
  }
  const size_t req = sz * nmemb;
  const size_t avail = m->size - m->pos;
  const size_t to_read = req < avail ? req : avail;
  const size_t items = to_read / sz;
  const size_t bytes = items * sz;
  if (bytes > 0) {
    memcpy(buff, m->data + m->pos, bytes);
    m->pos += bytes;
  }
  return items;
}

static int mem_seek(chima__MemStream* m, long offset, int origin) {
  assert(m);
  long new_pos = 0;
  switch (origin) {
    case CHIMA_SEEK_SET: {
      new_pos = offset;
    } break;
    case CHIMA_SEEK_CUR: {
      new_pos = (long)m->pos + offset;
    } break;
    case CHIMA_SEEK_END: {
      new_pos = (long)m->size + offset;
    } break;
    default:
      return -1;
  }
  if (new_pos < 0 || (size_t)new_pos > m->size) {
    return -1;
  }
  m->pos = (size_t)new_pos;
  return 0;
}

static long mem_tell(chima__MemStream* m) {
  assert(m);
  return (long)m->pos;
}

static int mem_eof(chima__MemStream* m) {
  assert(m);
  return m->pos >= m->size;
}

const chima_StreamFunc chima__mem_io = (chima_StreamFunc){
  .read = (PFN_chima_read_func)mem_read,
  .seek = (PFN_chima_seek_func)mem_seek,
  .tell = (PFN_chima_tell_func)mem_tell,
  .eof = (PFN_chima_eof_func)mem_eof,
};

CHIMA_API chima_Image chima_load_image_memory(const void* data, size_t size,
                                              chima_ImageDepth depth, uint32_t flags) {
  if (!data || !size) {
    return CHIMA_ENCODE_ERROR(CHIMA_ERROR_INVALID_ARGUMENT);
  }
  chima__MemStream str;
  str.data = data;
  str.size = size;
  str.pos = 0;
  return chima_load_image_stream(&chima__mem_io, &str, depth, flags);
}

CHIMA_API void chima_destroy_image(chima_Image image) {
  if (!image) {
    return;
  }
  const size_t size = ((size_t)image->width * image->height * image->channels * image->depth) +
                      sizeof(struct chima_Image_T);
  CHIMA_FREE(image, size);
}

CHIMA_API void* chima_image_data(chima_Image image) {
  return image ? CHIMA__IMAGE_DATA(image) : NULL;
}

CHIMA_API uint32_t chima_image_width(chima_Image image) {
  return image ? image->width : 0;
}

CHIMA_API uint32_t chima_image_height(chima_Image image) {
  return image ? image->height : 0;
}

CHIMA_API chima_ImageDepth chima_image_depth(chima_Image image) {
  return image ? image->depth : CHIMA_DEPTH_8U;
}

CHIMA_API uint8_t chima_image_channels(chima_Image image) {
  return image ? image->channels : 0;
}

typedef struct FrameNode {
  void* data;
  uint32_t width;
  uint32_t height;
  uint32_t delay;
  struct FrameNode* next;
} FrameNode;

CHIMA_API chima_ImageAnim chima_load_anim_stream(const chima_StreamFunc* func, void* src,
                                                 chima_ImageDepth depth, uint32_t flags) {
  chima_Arena* arena = NULL;
  chima_Status err = CHIMA_OK;

#define RET_ERR(_err) \
  err = _err;         \
  goto on_err

  if (!func || !func->read || !func->seek || !func->tell || !func->eof) {
    return CHIMA_ENCODE_ERROR(CHIMA_ERROR_INVALID_ARGUMENT);
  }
  if (depth != CHIMA_DEPTH_8U && depth != CHIMA_DEPTH_16U && depth != CHIMA_DEPTH_32F) {
    return CHIMA_ENCODE_ERROR(CHIMA_ERROR_INVALID_ARGUMENT);
  }

  chima__Stream str;
  str.func = *func;
  str.src = src;
  str.status = CHIMA_OK;

  stbi__context s;
  stbi__start_callbacks(&s, (stbi_io_callbacks*)&s_stbi_cbs, &str);

  if (!stbi__gif_test(&s)) {
    RET_ERR(CHIMA_ERROR_UNSUPPORTED);
  }

  arena = chima__create_arena(CHIMA_ARENA_DEFAULT_BLOCK_SIZE);
  if (!arena) {
    RET_ERR(CHIMA_ERROR_OUT_OF_MEMORY);
  }

  stbi__gif* g = chima__arena_alloc(arena, sizeof(*g));
  if (!g) {
    RET_ERR(CHIMA_ERROR_OUT_OF_MEMORY);
  }
  memset(g, 0, sizeof(*g));

  FrameNode *head = NULL, *tail = NULL;
  size_t count = 0;
  int comp = 0;
  stbi_uc* saved_pixels = NULL;
  for (;;) {
    stbi_uc* pixels = stbi__gif_load_next(&s, g, &comp, 4, saved_pixels);
    if (!pixels || pixels == (stbi_uc*)&s) {
      break;
    }

    FrameNode* node = chima__arena_alloc(arena, sizeof(*node));
    if (!node) {
      break;
    }

    const size_t frame_bytes = (size_t)g->w * g->h * 4 * depth;
    void* frame_data = chima__arena_alloc(arena, frame_bytes);
    if (!frame_data) {
      break;
    }

    if (depth == CHIMA_DEPTH_8U) {
      memcpy(frame_data, pixels, (size_t)g->w * g->h * 4);
    } else if (depth == CHIMA_DEPTH_16U) {
      uint16_t* dst = frame_data;
      for (size_t i = 0; i < (size_t)g->w * g->h * 4; ++i) {
        dst[i] = (uint16_t)pixels[i] * 257;
      }
    } else if (depth == CHIMA_DEPTH_32F) {
      float* dst = frame_data;
      for (size_t i = 0; i < (size_t)g->w * g->h * 4; ++i) {
        dst[i] = (float)pixels[i] / 255.0f;
      }
    }

    if (flags & CHIMA_IMAGE_FLIP_Y) {
      flip_image_y(frame_data, (uint32_t)g->w, (uint32_t)g->h, (size_t)g->w * 4 * depth);
    }

    node->next = NULL;
    node->data = frame_data;
    node->width = (uint32_t)g->w;
    node->height = (uint32_t)g->h;
    // 10ms per frame
    node->delay = (uint32_t)(g->delay > 0 ? (g->delay / 10 > 0 ? g->delay / 10 : 1) : 1);

    if (!head) {
      head = node;
    } else {
      tail->next = node;
    }
    tail = node;
    ++count;

    if ((g->eflags & 0x1c) != 0x0c) {
      saved_pixels = pixels;
    }
  }
  STBI_FREE(g->out);

  if (count == 0) {
    RET_ERR(CHIMA_ERROR_CORRUPT_DATA);
  }

  chima_ImageAnim anim = chima__arena_alloc(arena, sizeof(struct chima_ImageAnim_T));
  if (!anim) {
    RET_ERR(CHIMA_ERROR_OUT_OF_MEMORY);
  }

  anim->arena = arena;
  anim->image_count = count;
  anim->images = chima__arena_alloc(arena, count * sizeof(chima_AnimEntry));
  if (!anim->images) {
    RET_ERR(CHIMA_ERROR_OUT_OF_MEMORY);
  }

  FrameNode* cur = head;
  for (size_t i = 0; i < count && cur; ++i, cur = cur->next) {
    anim->images[i].data = cur->data;
    anim->images[i].width = cur->width;
    anim->images[i].height = cur->height;
    anim->images[i].depth = depth;
    anim->images[i].frametime = cur->delay;
  }

  return anim;

on_err:
  if (arena) {
    chima__destroy_arena(arena);
  }
  return CHIMA_ENCODE_ERROR(err);
#undef RET_ERR
}

CHIMA_API chima_ImageAnim chima_load_anim_memory(const void* data, size_t size,
                                                 chima_ImageDepth depth, uint32_t flags) {
  if (!data || !size) {
    return CHIMA_ENCODE_ERROR(CHIMA_ERROR_INVALID_ARGUMENT);
  }
  chima__MemStream str;
  str.data = data;
  str.size = size;
  str.pos = 0;
  return chima_load_anim_stream(&chima__mem_io, &str, depth, flags);
}

CHIMA_API chima_ImageAnim chima_load_anim_filen(const char* path, size_t path_len,
                                                chima_ImageDepth depth, uint32_t flags) {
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

  chima_ImageAnim anim = chima_load_anim_stream(&chima__file_io, f, depth, flags);
  fclose(f);
  return anim;
}

CHIMA_API chima_ImageAnim chima_load_anim_file(const char* path, chima_ImageDepth depth,
                                               uint32_t flags) {
  if (!path) {
    return CHIMA_ENCODE_ERROR(CHIMA_ERROR_INVALID_ARGUMENT);
  }
  return chima_load_anim_filen(path, strlen(path), depth, flags);
}

CHIMA_API void chima_destroy_anim(chima_ImageAnim anim) {
  if (!anim) {
    return;
  }
  chima__destroy_arena(anim->arena);
}

CHIMA_API chima_Status chima_anim_data(chima_ImageAnim anim, const chima_AnimEntry** entries_out,
                                       size_t* entry_count) {
  if (!anim || !entries_out || !entry_count) {
    return CHIMA_ERROR_INVALID_ARGUMENT;
  }
  *entries_out = anim->images;
  *entry_count = anim->image_count;
  return CHIMA_OK;
}

typedef struct PngBuffer {
  chima_Arena* arena;
  uint8_t* data;
  size_t size;
  size_t capacity;
} PngBuffer;

static void png_write_cb(PngBuffer* b, void* data, int size) {
  assert(b);
  if (size <= 0) {
    return;
  }
  if (b->size + (size_t)size > b->capacity) {
    size_t new_cap = (b->capacity == 0) ? 64 * 1024 : b->capacity * 2;
    while (new_cap < b->size + (size_t)size) {
      new_cap *= 2;
    }
    uint8_t* new_data = chima__arena_alloc(b->arena, new_cap);
    if (!new_data) {
      return;
    }
    if (b->data && b->size > 0) {
      memcpy(new_data, b->data, b->size);
    }
    b->data = new_data;
    b->capacity = new_cap;
  }
  memcpy(b->data + b->size, data, (size_t)size);
  b->size += (size_t)size;
}

uint8_t* chima__encode_png(const void* pixels, uint32_t width, uint32_t height, uint8_t channels,
                           chima_ImageDepth depth, size_t* out_len, chima_Arena* arena) {
  assert(pixels);
  assert(width && height && channels);
  assert(depth == CHIMA_DEPTH_8U || depth == CHIMA_DEPTH_16U || depth == CHIMA_DEPTH_32F);
  assert(out_len);
  assert(arena);

  PngBuffer buf = {
    .arena = arena,
    .data = NULL,
    .size = 0,
    .capacity = 0,
  };

  const uint8_t* src;
  const size_t pixel_count = (size_t)width * height * channels;
  switch (depth) {
    case CHIMA_DEPTH_8U: {
      src = pixels;
    } break;
    case CHIMA_DEPTH_16U: {
      uint8_t* tmp = chima__arena_alloc(arena, pixel_count);
      if (!tmp) {
        return NULL;
      }
      const uint16_t* s16 = pixels;
      for (size_t i = 0; i < pixel_count; ++i) {
        tmp[i] = (uint8_t)(s16[i] / 257);
      }
      src = tmp;
    } break;
    case CHIMA_DEPTH_32F: {
      uint8_t* tmp = chima__arena_alloc(arena, pixel_count);
      if (!tmp) {
        return NULL;
      }
      const float* s32 = pixels;
      for (size_t i = 0; i < pixel_count; ++i) {
        float v = s32[i] * 255.0f;
        tmp[i] = (uint8_t)(v < 0.0f ? 0 : (v > 255.0f ? 255 : (int)v));
      }
      src = tmp;
    } break;
  }

  int res = stbi_write_png_to_func((stbi_write_func*)png_write_cb, &buf, (int)width, (int)height,
                                   (int)channels, src, (int)(width * channels));
  if (!res || buf.size == 0) {
    return NULL;
  }

  *out_len = buf.size;
  return buf.data;
}

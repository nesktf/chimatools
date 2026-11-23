#include "./chimatools_internal.h"

#include <stdio.h>
#include <string.h>

CHIMA_API chima_Image chima_blank_image(uint32_t width, uint32_t height, chima_ImageDepth depth,
                                        const chima_Color4* color) {
  if (depth != CHIMA_DEPTH_8U || depth != CHIMA_DEPTH_16U || depth != CHIMA_DEPTH_32F) {
    return CHIMA_ENCODE_ERROR(CHIMA_ERROR_INVALID_ARGUMENT);
  }
  width = width == 0 ? 1 : width;
  height = height == 0 ? 1 : height;
  const size_t size = (width * height * depth);
  chima_Image image = CHIMA_MALLOC(size);
  if (!image) {
    return CHIMA_ENCODE_ERROR(CHIMA_ERROR_OUT_OF_MEMORY);
  }
  if (color) {
    // TODO
  } else {
    if (depth == CHIMA_DEPTH_32F) {
      // TODO
    } else {
      memset(CHIMA__IMAGE_DATA(image), 0xFF, size); // white image
    }
  }

  return image;
}

CHIMA_API chima_Image chima_load_image_stream(const chima_StreamFunc* func, void* src,
                                              chima_ImageDepth depth, uint32_t flags) {
  if (!func || !func->read || !func->seek || !func->tell || !func->eof) {
    return CHIMA_ENCODE_ERROR(CHIMA_ERROR_INVALID_ARGUMENT);
  }
  if (depth != CHIMA_DEPTH_8U || depth != CHIMA_DEPTH_16U || depth != CHIMA_DEPTH_32F) {
    return CHIMA_ENCODE_ERROR(CHIMA_ERROR_INVALID_ARGUMENT);
  }
  chima__Stream str;
  str.func = *func;
  str.src = src;
  str.status = CHIMA_OK;
  // TODO
  return CHIMA_ENCODE_ERROR(CHIMA_ERROR_UNSUPPORTED);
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
  if (!f) {
    CHIMA_FREE(path_ptr, path_len + 1);
    return CHIMA_ENCODE_ERROR(CHIMA_ERROR_IO);
  }
  chima_Image image = chima_load_image_stream(&chima__file_io, f, depth, flags);
  fclose(f);
  CHIMA_FREE(path_ptr, path_len + 1);
  return image;
}

static size_t mem_read(void* buff, size_t sz, size_t nmemb, chima__MemStream* m) {
  // TODO
}

static int mem_seek(chima__MemStream* m, long offset, int origin) {
  // TODO
}

static long mem_tell(chima__MemStream* m) {
  // TODO
}

static int mem_eof(chima__MemStream* m) {
  // TODO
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
  const size_t size = (image->width * image->height * image->depth) + sizeof(struct chima_Image_T);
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

CHIMA_API chima_ImageAnim chima_load_anim_file(const char* path, chima_ImageDepth depth,
                                               uint32_t flags) {
  if (!path) {
    return CHIMA_ENCODE_ERROR(CHIMA_ERROR_INVALID_ARGUMENT);
  }
  return chima_load_anim_filen(path, strlen(path), depth, flags);
}

CHIMA_API chima_ImageAnim chima_load_anim_filen(const char* path, size_t path_len,
                                                chima_ImageDepth depth, uint32_t flags) {
  chima_Arena* arena = NULL;
  chima_Status err = CHIMA_OK;
#define RET_ERR(_err) \
  err = _err;         \
  goto on_err

  arena = chima__create_arena(CHIMA_ARENA_DEFAULT_BLOCK_SIZE);
  if (!arena) {
    RET_ERR(CHIMA_ERROR_OUT_OF_MEMORY);
  }
  chima_ImageAnim anim = chima__arena_alloc(arena, sizeof(struct chima_ImageAnim_T));
  if (!anim) {
    RET_ERR(CHIMA_ERROR_OUT_OF_MEMORY);
  }
  anim->arena = arena;

  // TODO: load gif with stb_image
  return anim;

on_err:
  if (arena) {
    chima__destroy_arena(arena);
  }
  return CHIMA_ENCODE_ERROR(err);
#undef RET_ERR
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

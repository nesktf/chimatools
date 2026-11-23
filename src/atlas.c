#include "./chimatools_internal.h"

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
  atlas->count = 0;
  chima__arena_reset(atlas->arena);
}

static chima_Status append_atlas_entry(chima_AtlasBuff atlas, const void* data, uint32_t width,
                                       uint32_t height, chima_ImageDepth depth, uint32_t frametime,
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
  entry->depth = depth;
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
  return append_atlas_entry(atlas, CHIMA__IMAGE_DATA(image), image->width, image->height,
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
  if (depth != CHIMA_DEPTH_8U || depth != CHIMA_DEPTH_16U || depth != CHIMA_DEPTH_32F) {
    return CHIMA_ERROR_INVALID_ARGUMENT;
  }

  char name_buff[64];
  if (!name || name_len == 0) {
    int written = snprintf(name_buff, sizeof(name_buff), "sprite%u", atlas->count);
    assert(written > 0);
    name = name_buff;
    name_len = (size_t)written;
  }

  return append_atlas_entry(atlas, data, width, height, depth, frametime, name, name_len);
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
                             anim->images[i].height, anim->images[i].depth,
                             anim->images[i].frametime, name_buff, (size_t)written);
    if (err) {
      return err;
    }
  }
  return CHIMA_OK;
}

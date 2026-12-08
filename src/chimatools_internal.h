#ifndef CHIMA_INTERNAL_H
#define CHIMA_INTERNAL_H

#define CHIMA__INTERNAL
#include "../include/chimatools/chimatools.h"

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>

#define UNUSED(thing) (void)(thing)
#define ARRSZ(arr)    (sizeof(arr) / sizeof((arr)[0]))

#if defined(_MSC_VER)
#define CHIMA_INLINE   __forceinline
#define CHIMA_NOINLINE __declspec((noinline))
#define CHIMA_NORETURN __declspec((noreturn))
#elif defined(__GNUC__) || defined(__MINGW32__)
#define CHIMA_INLINE   inline __attribute__((__always_inline__))
#define CHIMA_NOINLINE __attribute__((__noinline__))
#define CHIMA_NORETURN __attribute__((__noreturn__))
#elif defined(__clang__)
#define CHIMA_INLINE   __forceinline__
#define CHIMA_NOINLINE __noinline__
#define CHIMA_NORETURN __noreturn__
#else
#define CHIMA_INLINE inline
#define CHIMA_NOINLINE
#endif

extern _Thread_local chima_Alloc chima__alloc;

#define CHIMA_MALLOC(_sz)     chima__alloc.alloc((_sz), chima__alloc.user)
#define CHIMA_CALLOC(_sz, _n) CHIMA_MALLOC((_sz) * (_n))
#define CHIMA_REALLOC(_ptr, _oldsz, _newsz) \
  chima__alloc.realloc((_ptr), (_oldsz), (_newsz), chima__alloc.user)
#define CHIMA_FREE(_ptr, _sz) chima__alloc.dealloc((_ptr), (_sz), chima__alloc.user)

#define CHIMA_ARENA_DEFAULT_BLOCK_SIZE (64 * 1024)

typedef struct chima_ArenaBlock {
  uint8_t* base;
  size_t used;
  size_t capacity;
  struct chima_ArenaBlock* next;
} chima_ArenaBlock;

typedef struct chima_Arena {
  chima_ArenaBlock* head;
  chima_ArenaBlock* current;
  size_t total_allocated;
  size_t block_size;
} chima_Arena;

chima_Arena* chima__create_arena(size_t block_size);
void chima__arena_reset(chima_Arena* arena);
void chima__arena_reset_offset(chima_Arena* arena, size_t off);
size_t chima__arena_save_offset(chima_Arena* arena);
void* chima__arena_alloc(chima_Arena* arena, size_t size);
char* chima__arena_strndup(chima_Arena* arena, const char* str, size_t len);
void chima__destroy_arena(chima_Arena* arena);

typedef struct chima__Stream {
  chima_StreamFunc func;
  void* src;
  chima_Status status;
} chima__Stream;

typedef struct chima__MemStream {
  const uint8_t* data;
  size_t size;
  size_t pos;
} chima__MemStream;

extern const chima_StreamFunc chima__mem_io;
extern const chima_StreamFunc chima__file_io;

uint8_t* chima__encode_png(const void* pixels, uint32_t width, uint32_t height, uint8_t channels,
                           chima_ImageDepth depth, size_t* out_len, chima_Arena* arena);

struct chima_Image_T {
  uint32_t width, height;
  chima_ImageDepth depth;
  uint8_t channels;
};

#define CHIMA__IMAGE_DATA(_image) (void*)(((uint8_t*)_image) + sizeof(struct chima_Image_T))

struct chima_ImageAnim_T {
  chima_Arena* arena;
  chima_AnimEntry* images;
  size_t image_count;
};

typedef struct chima__AtlasEntry {
  char* name;
  size_t name_len;
  uint32_t frametime;
  uint32_t width, height;
  uint32_t row_stride;
  chima_ImageDepth depth;
  uint8_t channels;
  const void* data;
  struct chima__AtlasEntry* next;
} chima__AtlasEntry;

struct chima_AtlasBuff_T {
  chima_Arena* arena;
  chima__AtlasEntry* head;
  chima__AtlasEntry* current;
  uint32_t count;
};

struct chima_Spritesheet_T {
  chima_Arena* arena;
  chima_Sprite* sprites;
  size_t sprite_count;
  uint32_t width, height;
  chima_ImageDepth depth;
  uint8_t channels;
};

#define CHIMA__SHEET_DATA(_image) (void*)(((uint8_t*)_image) + sizeof(struct chima_Spritesheet_T))

#endif // CHIMA_INTERNAL_H

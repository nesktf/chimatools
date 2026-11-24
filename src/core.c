#include "./chimatools_internal.h"

#include <string.h>

#define ARENA_ALIGNMENT 16

static struct chima_ArenaBlock* arena_new_block(chima_Arena* arena, size_t min_size) {
  size_t cap = arena->block_size;
  if (cap < min_size) {
    cap = min_size;
  }

  const size_t total_size = sizeof(chima_ArenaBlock) + cap;
  void* ptr = CHIMA_MALLOC(total_size);
  if (!ptr) {
    return NULL;
  }

  chima_ArenaBlock* block = ptr;
  block->base = ptr + sizeof(chima_ArenaBlock);
  block->used = 0;
  block->capacity = cap;
  block->next = NULL;

  arena->total_allocated += total_size;
  if (arena->current) {
    arena->current->next = block;
  } else {
    arena->head = block;
  }
  arena->current = block;

  return block;
}

chima_Arena* chima__create_arena(size_t block_size) {
  chima_Arena* arena = CHIMA_MALLOC(sizeof(chima_Arena));
  if (!arena) {
    return NULL;
  }

  arena->head = NULL;
  arena->current = NULL;
  arena->total_allocated = sizeof(chima_Arena);
  arena->block_size = block_size > 0 ? block_size : CHIMA_ARENA_DEFAULT_BLOCK_SIZE;

  return arena;
}

void chima__arena_reset(chima_Arena* arena) {
  if (!arena) {
    return;
  }
  chima_ArenaBlock* head = arena->head;
  while (head) {
    head->used = 0;
    head = head->next;
  }
  arena->current = arena->head;
}

size_t chima__arena_save_offset(chima_Arena* arena) {
  if (!arena) {
    return 0;
  }
  size_t total = 0;
  chima_ArenaBlock* b = arena->head;
  while (b) {
    total += b->used;
    if (b == arena->current) {
      break;
    }
    b = b->next;
  }
  return total;
}

void chima__arena_reset_offset(chima_Arena* arena, size_t off) {
  if (!arena) {
    return;
  }
  size_t acc = 0;
  chima_ArenaBlock* b = arena->head;
  while (b) {
    if (acc + b->used >= off) {
      b->used = off - acc;
      arena->current = b;
      b = b->next;
      while (b) {
        b->used = 0;
        b = b->next;
      }
      return;
    }
    acc += b->used;
    b = b->next;
  }
  arena->current = arena->head;
}

void* chima__arena_alloc(chima_Arena* arena, size_t size) {
  if (!arena || size == 0) {
    return NULL;
  }

  const size_t aligned = (size + (ARENA_ALIGNMENT - 1)) & ~(size_t)(ARENA_ALIGNMENT - 1);
  chima_ArenaBlock* block = arena->current;
  if (!block || block->used + aligned > block->capacity) {
    block = arena_new_block(arena, aligned);
    if (!block) {
      return NULL;
    }
  }

  void* ptr = block->base + block->used;
  block->used += aligned;
  return ptr;
}

char* chima__arena_strndup(chima_Arena* arena, const char* str, size_t len) {
  if (!arena || !str) {
    return NULL;
  }

  char* dst = chima__arena_alloc(arena, len + 1);
  if (!dst) {
    return NULL;
  }

  if (len > 0) {
    memcpy(dst, str, len);
  }
  dst[len] = '\0';
  return dst;
}

void chima__destroy_arena(chima_Arena* arena) {
  if (!arena) {
    return;
  }

  chima_ArenaBlock* block = arena->head;
  while (block) {
    chima_ArenaBlock* next = block->next;
    const size_t total_size = sizeof(chima_ArenaBlock) + block->capacity;
    CHIMA_FREE(block, total_size);
    block = next;
  }

  CHIMA_FREE(arena, sizeof(chima_Arena));
}

static void* chima__malloc(size_t sz, void* user) {
  UNUSED(user);
  return malloc(sz);
}

static void* chima__realloc(void* ptr, size_t oldsz, size_t newsz, void* user) {
  UNUSED(user);
  UNUSED(oldsz);
  return realloc(ptr, newsz);
}

static void chima__dealloc(void* ptr, size_t size, void* user) {
  UNUSED(size);
  UNUSED(user);
  free(ptr);
}

_Thread_local chima_Alloc chima__alloc = {
  .alloc = &chima__malloc,
  .realloc = &chima__realloc,
  .dealloc = &chima__dealloc,
  .user = NULL,
};

CHIMA_API void chima_set_alloc(const chima_Alloc* alloc) {
  if (!alloc) {
    return;
  }
  if (!alloc->alloc || !alloc->realloc || !alloc->dealloc) {
    return;
  }
  chima__alloc = *alloc;
}

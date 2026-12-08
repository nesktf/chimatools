#ifndef CHIMATOOLS_H
#define CHIMATOOLS_H

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#if defined CHIMA_STATIC
#define CHIMA_API
#elif defined _WIN32 || defined __CYGWIN__
#if defined CHIMA__INTERNAL
#define CHIMA_API __declspec(dllexport)
#else
#define CHIMA_API __declspec(dllimport)
#endif
#elif defined CHIMA__INTERNAL && defined __GNUC__
#define CHIMA_API __attribute__((visibility("default")))
#else
#define CHIMA_API
#endif

#define CHIMA_VER_MAJ 0
#define CHIMA_VER_MIN 1
#define CHIMA_VER_REV 0

#define CHIMA_FALSE 0
#define CHIMA_TRUE  1

#define CHIMA_ENCODE_ERROR(status) ((void*)(((uintptr_t)(status)) << 48))
#define CHIMA_CHECK(ptr)           ((chima_Status)(((uintptr_t)(ptr)) >> 48))

#define CHIMA_SEEK_SET 0
#define CHIMA_SEEK_CUR 1
#define CHIMA_SEEK_END 2

#define CHIMA_DECLARE_HANDLE(_typename) typedef struct _typename##_T* _typename

#ifdef __cplusplus
extern "C" {
#endif

typedef enum chima_Status {
  CHIMA_OK = 0,
  CHIMA_ERROR_INVALID_ARGUMENT,
  CHIMA_ERROR_OUT_OF_MEMORY,
  CHIMA_ERROR_IO,
  CHIMA_ERROR_INVALID_SIGNATURE,
  CHIMA_ERROR_UNSUPPORTED,
  CHIMA_ERROR_CORRUPT_DATA,
} chima_Status;

typedef void* (*PFN_chima_alloc_func)(size_t size, void* user);
typedef void* (*PFN_chima_realloc_func)(void* ptr, size_t oldsz, size_t newsz, void* user);
typedef void (*PFN_chima_dealloc_func)(void* ptr, size_t size, void* user);

typedef struct chima_Alloc {
  PFN_chima_alloc_func alloc;
  PFN_chima_realloc_func realloc;
  PFN_chima_dealloc_func dealloc;
  void* user;
} chima_Alloc;

typedef size_t (*PFN_chima_read_func)(void* buff, size_t sz, size_t nmemb, void* src);
typedef int (*PFN_chima_seek_func)(void* src, long offset, int origin);
typedef long (*PFN_chima_tell_func)(void* src);
typedef int (*PFN_chima_eof_func)(void* src);

typedef struct chima_StreamFunc {
  PFN_chima_read_func read;
  PFN_chima_seek_func seek;
  PFN_chima_tell_func tell;
  PFN_chima_eof_func eof;
} chima_StreamFunc;

typedef struct chima_Color4 {
  uint8_t r, g, b, a;
} chima_Color4;

typedef enum chima_ImageDepth {
  CHIMA_DEPTH_8U = 1,
  CHIMA_DEPTH_16U = 2,
  CHIMA_DEPTH_32F = 4,
} chima_ImageDepth;

typedef enum chima_ImageFormat {
  CHIMA_IMAGE_FORMAT_RAW = 0,
  CHIMA_IMAGE_FORMAT_PNG,
} chima_ImageFormat;

typedef enum chima_ImageFlags {
  CHIMA_IMAGE_FLIP_Y = 0x01,
} chima_ImageFlags;

CHIMA_DECLARE_HANDLE(chima_Image);

typedef struct chima_AnimEntry {
  uint32_t width, height;
  uint32_t frametime;
  chima_ImageDepth depth;
  void* data;
} chima_AnimEntry;

CHIMA_DECLARE_HANDLE(chima_ImageAnim);

typedef struct chima_Sprite {
  char* name;
  size_t name_len;
  uint32_t width, height;
  uint32_t x, y;
  uint32_t frametime;
} chima_Sprite;

typedef enum chima_SheetFlags {
  CHIMA_SHEET_SQUARE_DIMS = 0x0001,
  CHIMA_SHEET_BASE2_DIMS = 0x0002,
  CHIMA_SHEET_FLIP_Y = 0x0004,
} chima_SheetFlags;

typedef enum chima_PackMethod {
  CHIMA_PACK_SKYLINE_BL = 0,
  CHIMA_PACK_SKYLINE_BF,
  CHIMA_PACK_ROWS,
  CHIMA_PACK_COLS,
} chima_PackMethod;

typedef struct chima_SpritesheetOpts {
  uint32_t padding;
  uint32_t max_width, max_height;
  uint32_t flags;
  chima_Color4 background;
  chima_PackMethod method;
} chima_SpritesheetOpts;

CHIMA_DECLARE_HANDLE(chima_AtlasBuff);

CHIMA_DECLARE_HANDLE(chima_Spritesheet);

CHIMA_API void chima_set_alloc(const chima_Alloc* alloc);

CHIMA_API chima_Image chima_blank_image(uint32_t width, uint32_t height, chima_ImageDepth depth,
                                        const chima_Color4* color);

CHIMA_API chima_Image chima_load_image_file(const char* path, chima_ImageDepth depth,
                                            uint32_t flags);
CHIMA_API chima_Image chima_load_image_filen(const char* path, size_t path_len,
                                             chima_ImageDepth depth, uint32_t flags);
CHIMA_API chima_Image chima_load_image_memory(const void* data, size_t size,
                                              chima_ImageDepth depth, uint32_t flags);
CHIMA_API chima_Image chima_load_image_stream(const chima_StreamFunc* func, void* src,
                                              chima_ImageDepth depth, uint32_t flags);
CHIMA_API void chima_destroy_image(chima_Image image);

CHIMA_API void* chima_image_data(chima_Image image);
CHIMA_API uint32_t chima_image_width(chima_Image image);
CHIMA_API uint32_t chima_image_height(chima_Image image);
CHIMA_API chima_ImageDepth chima_image_depth(chima_Image image);
CHIMA_API uint8_t chima_image_channels(chima_Image image);

CHIMA_API chima_ImageAnim chima_load_anim_file(const char* path, chima_ImageDepth depth,
                                               uint32_t flags);
CHIMA_API chima_ImageAnim chima_load_anim_filen(const char* path, size_t path_len,
                                                chima_ImageDepth depth, uint32_t flags);
CHIMA_API chima_ImageAnim chima_load_anim_memory(const void* data, size_t size,
                                                 chima_ImageDepth depth, uint32_t flags);
CHIMA_API chima_ImageAnim chima_load_anim_stream(const chima_StreamFunc* func, void* src,
                                                 chima_ImageDepth depth, uint32_t flags);
CHIMA_API void chima_destroy_anim(chima_ImageAnim anim);

CHIMA_API chima_Status chima_anim_data(chima_ImageAnim anim, const chima_AnimEntry** entries_out,
                                       size_t* entry_count);

CHIMA_API chima_AtlasBuff chima_create_atlas_buff(void);
CHIMA_API void chima_destroy_atlas_buff(chima_AtlasBuff buff);

CHIMA_API void chima_atlas_clear(chima_AtlasBuff atlas);
CHIMA_API chima_Status chima_atlas_append(chima_AtlasBuff atlas, chima_Image image,
                                          uint32_t frametime, const char* name);
CHIMA_API chima_Status chima_atlas_appendn(chima_AtlasBuff atlas, chima_Image image,
                                           uint32_t frametime, const char* name, size_t name_len);
CHIMA_API chima_Status chima_atlas_append_data(chima_AtlasBuff atlas, const void* data,
                                               uint32_t width, uint32_t height,
                                               chima_ImageDepth depth, uint32_t frametime,
                                               const char* name);
CHIMA_API chima_Status chima_atlas_append_datan(chima_AtlasBuff atlas, const void* data,
                                                uint32_t width, uint32_t height,
                                                chima_ImageDepth depth, uint32_t frametime,
                                                const char* name, size_t name_len);
CHIMA_API chima_Status chima_atlas_append_subdata(chima_AtlasBuff atlas, const void* data,
                                                  uint32_t x, uint32_t y, uint32_t width,
                                                  uint32_t height, uint32_t src_width_stride,
                                                  chima_ImageDepth depth, uint32_t frametime,
                                                  const char* name);
CHIMA_API chima_Status chima_atlas_append_subdatan(chima_AtlasBuff atlas, const void* data,
                                                   uint32_t x, uint32_t y, uint32_t width,
                                                   uint32_t height, uint32_t src_width_stride,
                                                   chima_ImageDepth depth, uint32_t frametime,
                                                   const char* name, size_t name_len);
CHIMA_API chima_Status chima_atlas_append_subimage(chima_AtlasBuff atlas, chima_Image image,
                                                   uint32_t x, uint32_t y, uint32_t width,
                                                   uint32_t height, uint32_t frametime,
                                                   const char* name);
CHIMA_API chima_Status chima_atlas_append_subimagen(chima_AtlasBuff atlas, chima_Image image,
                                                    uint32_t x, uint32_t y, uint32_t width,
                                                    uint32_t height, uint32_t frametime,
                                                    const char* name, size_t name_len);
CHIMA_API chima_Status chima_atlas_append_anim(chima_AtlasBuff atlas, chima_ImageAnim anim,
                                               const char* basename);
CHIMA_API chima_Status chima_atlas_append_animn(chima_AtlasBuff atlas, chima_ImageAnim anim,
                                                const char* basename, size_t basename_len);

CHIMA_API chima_Spritesheet chima_create_sheet(chima_AtlasBuff atlas, chima_ImageDepth depth,
                                               const chima_SpritesheetOpts* opts);
CHIMA_API void chima_destroy_sheet(chima_Spritesheet sheet);

CHIMA_API chima_Status chima_write_sheet_file(chima_Spritesheet sheet,
                                              chima_ImageFormat image_format,
                                              const char* out_path);
CHIMA_API chima_Status chima_write_sheet_filen(chima_Spritesheet sheet,
                                               chima_ImageFormat image_format,
                                               const char* out_path, size_t out_path_len);

CHIMA_API chima_Spritesheet chima_load_sheet_file(const char* path);
CHIMA_API chima_Spritesheet chima_load_sheet_filen(const char* path, size_t path_len);
CHIMA_API chima_Spritesheet chima_load_sheet_memory(const void* data, size_t size);
CHIMA_API chima_Spritesheet chima_load_sheet_stream(const chima_StreamFunc* func, void* src);

CHIMA_API chima_Status chima_sheet_sprites(chima_Spritesheet sheet,
                                           const chima_Sprite** sprites_out, size_t* sprite_count);
CHIMA_API void* chima_sheet_data(chima_Spritesheet sheet);
CHIMA_API uint32_t chima_sheet_width(chima_Spritesheet sheet);
CHIMA_API uint32_t chima_sheet_height(chima_Spritesheet sheet);
CHIMA_API uint8_t chima_sheet_channels(chima_Spritesheet sheet);

#ifdef __cplusplus
} // extern "C"
#endif

#endif // CHIMATOOLS_H

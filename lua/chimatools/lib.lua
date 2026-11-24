local ffi = require("ffi")

ffi.cdef[[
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

  typedef struct chima_Image_T* chima_Image;

  typedef struct chima_AnimEntry {
    uint32_t width, height;
    uint32_t frametime;
    chima_ImageDepth depth;
    void* data;
  } chima_AnimEntry;

  typedef struct chima_ImageAnim_T* chima_ImageAnim;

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

  typedef struct chima_AtlasBuff_T* chima_AtlasBuff;
  typedef struct chima_Spritesheet_T* chima_Spritesheet;

  void chima_set_alloc(const chima_Alloc* alloc);
  chima_Image chima_blank_image(uint32_t width, uint32_t height, chima_ImageDepth depth, const chima_Color4* color);
  chima_Image chima_load_image_file(const char* path, chima_ImageDepth depth, uint32_t flags);
  chima_Image chima_load_image_filen(const char* path, size_t path_len, chima_ImageDepth depth, uint32_t flags);
  chima_Image chima_load_image_memory(const void* data, size_t size, chima_ImageDepth depth, uint32_t flags);
  chima_Image chima_load_image_stream(const chima_StreamFunc* func, void* src, chima_ImageDepth depth, uint32_t flags);
  void chima_destroy_image(chima_Image image);
  void* chima_image_data(chima_Image image);
  uint32_t chima_image_width(chima_Image image);
  uint32_t chima_image_height(chima_Image image);
  chima_ImageDepth chima_image_depth(chima_Image image);
  uint8_t chima_image_channels(chima_Image image);

  chima_ImageAnim chima_load_anim_file(const char* path, chima_ImageDepth depth, uint32_t flags);
  chima_ImageAnim chima_load_anim_filen(const char* path, size_t path_len, chima_ImageDepth depth, uint32_t flags);
  chima_ImageAnim chima_load_anim_memory(const void* data, size_t size, chima_ImageDepth depth, uint32_t flags);
  chima_ImageAnim chima_load_anim_stream(const chima_StreamFunc* func, void* src, chima_ImageDepth depth, uint32_t flags);
  void chima_destroy_anim(chima_ImageAnim anim);
  chima_Status chima_anim_data(chima_ImageAnim anim, const chima_AnimEntry** entries_out, size_t* entry_count);

  chima_AtlasBuff chima_create_atlas_buff(void);
  void chima_destroy_atlas_buff(chima_AtlasBuff buff);
  void chima_atlas_clear(chima_AtlasBuff atlas);
  chima_Status chima_atlas_append(chima_AtlasBuff atlas, chima_Image image, uint32_t frametime, const char* name);
  chima_Status chima_atlas_appendn(chima_AtlasBuff atlas, chima_Image image, uint32_t frametime, const char* name, size_t name_len);
  chima_Status chima_atlas_append_data(chima_AtlasBuff atlas, const void* data, uint32_t width, uint32_t height, chima_ImageDepth depth, uint32_t frametime, const char* name);
  chima_Status chima_atlas_append_datan(chima_AtlasBuff atlas, const void* data, uint32_t width, uint32_t height, chima_ImageDepth depth, uint32_t frametime, const char* name, size_t name_len);
  chima_Status chima_atlas_append_anim(chima_AtlasBuff atlas, chima_ImageAnim anim, const char* basename);
  chima_Status chima_atlas_append_animn(chima_AtlasBuff atlas, chima_ImageAnim anim, const char* basename, size_t basename_len);

  chima_Spritesheet chima_create_sheet(chima_AtlasBuff atlas, chima_ImageDepth depth, const chima_SpritesheetOpts* opts);
  void chima_destroy_sheet(chima_Spritesheet sheet);
  chima_Status chima_write_sheet_file(chima_Spritesheet sheet, chima_ImageFormat image_format, const char* out_path);
  chima_Status chima_write_sheet_filen(chima_Spritesheet sheet, chima_ImageFormat image_format, const char* out_path, size_t out_path_len);
  chima_Spritesheet chima_load_sheet_file(const char* path);
  chima_Spritesheet chima_load_sheet_filen(const char* path, size_t path_len);
  chima_Spritesheet chima_load_sheet_memory(const void* data, size_t size);
  chima_Spritesheet chima_load_sheet_stream(const chima_StreamFunc* func, void* src);

  chima_Status chima_sheet_sprites(chima_Spritesheet sheet, const chima_Sprite** sprites_out, size_t* sprite_count);
  void* chima_sheet_data(chima_Spritesheet sheet);
  uint32_t chima_sheet_width(chima_Spritesheet sheet);
  uint32_t chima_sheet_height(chima_Spritesheet sheet);
  uint8_t chima_sheet_channels(chima_Spritesheet sheet);
]]

local lib_paths = {
  "chimatools",
  "./libchimatools.so",
  "./build/libchimatools.so",
  "./build-shared/libchimatools.so",
  "libchimatools.so",
}

local C = nil
for _, path in ipairs(lib_paths) do
  local ok, res = pcall(ffi.load, path)
  if ok then
    C = res
    break
  end
end

if not C then
  C = ffi.C
end

local status_names = {
  [0] = "OK",
  [1] = "INVALID_ARGUMENT",
  [2] = "OUT_OF_MEMORY",
  [3] = "IO",
  [4] = "INVALID_SIGNATURE",
  [5] = "UNSUPPORTED",
  [6] = "CORRUPT_DATA",
}

local function check_ptr(ptr)
  if ptr == nil or ptr == ffi.null then
    return nil, "NULL pointer"
  end
  local u = ffi.cast("uint64_t", ffi.cast("uintptr_t", ptr))
  local status = tonumber(u / 0x1000000000000ULL)
  if status ~= 0 then
    local err_name = status_names[status] or tostring(status)
    return nil, err_name
  end
  return ptr
end

local function check_status(st)
  if st == 0 or st == C.CHIMA_OK then
    return true
  end
  local err_name = status_names[st] or tostring(st)
  return nil, err_name
end

return {
  C = C,
  check_ptr = check_ptr,
  check_status = check_status,
  status = {
    ok = C.CHIMA_OK,
    invalid_argument = C.CHIMA_ERROR_INVALID_ARGUMENT,
    out_of_memory = C.CHIMA_ERROR_OUT_OF_MEMORY,
    io = C.CHIMA_ERROR_IO,
    invalid_signature = C.CHIMA_ERROR_INVALID_SIGNATURE,
    unsupported = C.CHIMA_ERROR_UNSUPPORTED,
    corrupt_data = C.CHIMA_ERROR_CORRUPT_DATA,
  },
  depth = {
    u8 = C.CHIMA_DEPTH_8U,
    u16 = C.CHIMA_DEPTH_16U,
    f32 = C.CHIMA_DEPTH_32F,
  },
  format = {
    raw = C.CHIMA_IMAGE_FORMAT_RAW,
    png = C.CHIMA_IMAGE_FORMAT_PNG,
  },
  flags = {
    flip_y = C.CHIMA_IMAGE_FLIP_Y,
  },
  sheet_flags = {
    square = C.CHIMA_SHEET_SQUARE_DIMS,
    base2 = C.CHIMA_SHEET_BASE2_DIMS,
    flip_y = C.CHIMA_SHEET_FLIP_Y,
  },
  method = {
    skyline_bl = C.CHIMA_PACK_SKYLINE_BL,
    skyline_bf = C.CHIMA_PACK_SKYLINE_BF,
    rows = C.CHIMA_PACK_ROWS,
    cols = C.CHIMA_PACK_COLS,
  },
}

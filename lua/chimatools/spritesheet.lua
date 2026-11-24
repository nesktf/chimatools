local ffi = require("ffi")
local lib = require("chimatools.lib")
local C = lib.C

local Spritesheet = {}
Spritesheet.__index = Spritesheet

function Spritesheet.new(handle)
  local self = setmetatable({ _handle = handle }, Spritesheet)
  ffi.gc(handle, C.chima_destroy_sheet)
  return self
end

function Spritesheet.create(atlas, depth, opts)
  depth = depth or lib.depth.u8
  local atlas_handle = atlas._handle or atlas
  local copts = nil
  if opts then
    copts = ffi.new("chima_SpritesheetOpts", {
      padding = opts.padding or 0,
      max_width = opts.max_width or 0,
      max_height = opts.max_height or 0,
      flags = opts.flags or 0,
      method = opts.method or lib.method.skyline_bf,
      background = ffi.new("chima_Color4", {
        r = (opts.background and (opts.background.r or opts.background[1])) or 0,
        g = (opts.background and (opts.background.g or opts.background[2])) or 0,
        b = (opts.background and (opts.background.b or opts.background[3])) or 0,
        a = (opts.background and (opts.background.a or opts.background[4])) or 0,
      }),
    })
  end
  local handle, err = lib.check_ptr(C.chima_create_sheet(atlas_handle, depth, copts))
  if not handle then
    return nil, err
  end
  return Spritesheet.new(handle)
end

function Spritesheet.load(path)
  local handle, err = lib.check_ptr(C.chima_load_sheet_file(path))
  if not handle then
    return nil, err
  end
  return Spritesheet.new(handle)
end

function Spritesheet.load_memory(bytes)
  local size = #bytes
  local handle, err = lib.check_ptr(C.chima_load_sheet_memory(bytes, size))
  if not handle then
    return nil, err
  end
  return Spritesheet.new(handle)
end

function Spritesheet:write(out_path, format)
  format = format or lib.format.png
  local ok, err = lib.check_status(C.chima_write_sheet_file(self._handle, format, out_path))
  if not ok then
    return nil, err
  end
  return true
end

function Spritesheet:width()
  return C.chima_sheet_width(self._handle)
end

function Spritesheet:height()
  return C.chima_sheet_height(self._handle)
end

function Spritesheet:channels()
  return C.chima_sheet_channels(self._handle)
end

function Spritesheet:data()
  return C.chima_sheet_data(self._handle)
end

function Spritesheet:sprites()
  local sprites_ptr = ffi.new("const chima_Sprite*[1]")
  local count_ptr = ffi.new("size_t[1]")
  local ok, err = lib.check_status(C.chima_sheet_sprites(self._handle, sprites_ptr, count_ptr))
  if not ok then
    return nil, err
  end
  local count = tonumber(count_ptr[0])
  local raw_sprites = sprites_ptr[0]
  local list = {}
  for i = 0, count - 1 do
    local sp = raw_sprites[i]
    table.insert(list, {
      name = ffi.string(sp.name, sp.name_len),
      x = sp.x,
      y = sp.y,
      width = sp.width,
      height = sp.height,
      frametime = sp.frametime,
    })
  end
  return list
end

function Spritesheet:destroy()
  if self._handle then
    ffi.gc(self._handle, nil)
    C.chima_destroy_sheet(self._handle)
    self._handle = nil
  end
end

return Spritesheet

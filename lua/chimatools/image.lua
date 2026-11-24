local ffi = require("ffi")
local lib = require("chimatools.lib")
local C = lib.C

local Image = {}
Image.__index = Image

function Image.new(handle)
  local self = setmetatable({ _handle = handle }, Image)
  ffi.gc(handle, C.chima_destroy_image)
  return self
end

function Image.blank(width, height, depth, color)
  depth = depth or lib.depth.u8
  local col_ptr = nil
  local col
  if color then
    col = ffi.new("chima_Color4", {
      r = color.r or color[1] or 255,
      g = color.g or color[2] or 255,
      b = color.b or color[3] or 255,
      a = color.a or color[4] or 255,
    })
    col_ptr = col
  end
  local handle, err = lib.check_ptr(C.chima_blank_image(width, height, depth, col_ptr))
  if not handle then
    return nil, err
  end
  return Image.new(handle)
end

function Image.load(path, depth, flags)
  depth = depth or lib.depth.u8
  flags = flags or 0
  local handle, err = lib.check_ptr(C.chima_load_image_file(path, depth, flags))
  if not handle then
    return nil, err
  end
  return Image.new(handle)
end

function Image.load_memory(bytes, depth, flags)
  depth = depth or lib.depth.u8
  flags = flags or 0
  local size = #bytes
  local handle, err = lib.check_ptr(C.chima_load_image_memory(bytes, size, depth, flags))
  if not handle then
    return nil, err
  end
  return Image.new(handle)
end

function Image:width()
  return C.chima_image_width(self._handle)
end

function Image:height()
  return C.chima_image_height(self._handle)
end

function Image:depth()
  return C.chima_image_depth(self._handle)
end

function Image:channels()
  return C.chima_image_channels(self._handle)
end

function Image:data()
  return C.chima_image_data(self._handle)
end

function Image:destroy()
  if self._handle then
    ffi.gc(self._handle, nil)
    C.chima_destroy_image(self._handle)
    self._handle = nil
  end
end

return Image

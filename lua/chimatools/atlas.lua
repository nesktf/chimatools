local ffi = require("ffi")
local lib = require("chimatools.lib")
local C = lib.C

local Atlas = {}
Atlas.__index = Atlas

function Atlas.new()
  local handle, err = lib.check_ptr(C.chima_create_atlas_buff())
  if not handle then
    return nil, err
  end
  local self = setmetatable({ _handle = handle }, Atlas)
  ffi.gc(handle, C.chima_destroy_atlas_buff)
  return self
end

function Atlas:append_image(image, frametime, name)
  frametime = frametime or 0
  local handle = image._handle or image
  local ok, err = lib.check_status(C.chima_atlas_append(self._handle, handle, frametime, name))
  if not ok then
    return nil, err
  end
  return true
end

function Atlas:append_data(data, width, height, depth, frametime, name)
  depth = depth or lib.depth.u8
  frametime = frametime or 0
  local ok, err = lib.check_status(C.chima_atlas_append_data(self._handle, data, width, height, depth, frametime, name))
  if not ok then
    return nil, err
  end
  return true
end

function Atlas:append_anim(anim, basename)
  local handle = anim._handle or anim
  local ok, err = lib.check_status(C.chima_atlas_append_anim(self._handle, handle, basename))
  if not ok then
    return nil, err
  end
  return true
end

function Atlas:clear()
  C.chima_atlas_clear(self._handle)
end

function Atlas:destroy()
  if self._handle then
    ffi.gc(self._handle, nil)
    C.chima_destroy_atlas_buff(self._handle)
    self._handle = nil
  end
end

return Atlas

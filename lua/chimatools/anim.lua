local ffi = require("ffi")
local lib = require("chimatools.lib")
local C = lib.C

local Anim = {}
Anim.__index = Anim

function Anim.new(handle)
  local self = setmetatable({ _handle = handle }, Anim)
  ffi.gc(handle, C.chima_destroy_anim)
  return self
end

function Anim.load(path, depth, flags)
  depth = depth or lib.depth.u8
  flags = flags or 0
  local handle, err = lib.check_ptr(C.chima_load_anim_file(path, depth, flags))
  if not handle then
    return nil, err
  end
  return Anim.new(handle)
end

function Anim.load_memory(bytes, depth, flags)
  depth = depth or lib.depth.u8
  flags = flags or 0
  local size = #bytes
  local handle, err = lib.check_ptr(C.chima_load_anim_memory(bytes, size, depth, flags))
  if not handle then
    return nil, err
  end
  return Anim.new(handle)
end

function Anim:entries()
  local entries_ptr = ffi.new("const chima_AnimEntry*[1]")
  local count_ptr = ffi.new("size_t[1]")
  local ok, err = lib.check_status(C.chima_anim_data(self._handle, entries_ptr, count_ptr))
  if not ok then
    return nil, err
  end
  local count = tonumber(count_ptr[0])
  local raw_entries = entries_ptr[0]
  local list = {}
  for i = 0, count - 1 do
    local entry = raw_entries[i]
    table.insert(list, {
      width = entry.width,
      height = entry.height,
      frametime = entry.frametime,
      depth = entry.depth,
      data = entry.data,
    })
  end
  return list
end

function Anim:destroy()
  if self._handle then
    ffi.gc(self._handle, nil)
    C.chima_destroy_anim(self._handle)
    self._handle = nil
  end
end

return Anim

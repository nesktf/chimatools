package = "chimatools"
version = "dev-1"

source = {
  url = "git://github.com/nesktf/chimatools.git"
}

description = {
  summary = "LuaJIT FFI bindings for chimatools",
  license = "MIT",
  maintainer = "nesktf <nesktf@proton.me>"
}

dependencies = {
  "lua == 5.1",
}

build = {
  type = "builtin",
  modules = {
    ["chimatools"] = "lua/chimatools/init.lua",
    ["chimatools.lib"] = "lua/chimatools/lib.lua",
    ["chimatools.image"] = "lua/chimatools/image.lua",
    ["chimatools.anim"] = "lua/chimatools/anim.lua",
    ["chimatools.atlas"] = "lua/chimatools/atlas.lua",
    ["chimatools.spritesheet"] = "lua/chimatools/spritesheet.lua",
  },
}

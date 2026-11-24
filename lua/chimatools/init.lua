local lib = require("chimatools.lib")
local Image = require("chimatools.image")
local Anim = require("chimatools.anim")
local Atlas = require("chimatools.atlas")
local Spritesheet = require("chimatools.spritesheet")

return {
  lib = lib,
  C = lib.C,
  status = lib.status,
  depth = lib.depth,
  format = lib.format,
  flags = lib.flags,
  sheet_flags = lib.sheet_flags,
  method = lib.method,
  Image = Image,
  Anim = Anim,
  Atlas = Atlas,
  Spritesheet = Spritesheet,
  image = Image,
  anim = Anim,
  atlas = Atlas,
  spritesheet = Spritesheet,
}

#!/usr/bin/env bash
set -e

ROOT_DIR=$( cd -- "$( dirname -- "${BASH_SOURCE[0]}" )" &> /dev/null && pwd )
ROCKSPEC_FILE="${ROOT_DIR}/chimatools-dev-1.rockspec"

if [[ "${1}" == "test" || -z "${1}" ]]; then
  echo "Testing LuaJIT module..."
  LUA_PATH="${ROOT_DIR}/lua/?.lua;${ROOT_DIR}/lua/?/init.lua;;" \
  LD_LIBRARY_PATH="${ROOT_DIR}/build-shared:${ROOT_DIR}/build:${LD_LIBRARY_PATH}" \
  luajit -e '
    local chima = require("chimatools")
    local img = chima.Image.blank(32, 32, chima.depth.u8)
    assert(img:width() == 32 and img:height() == 32)
    print("LuaJIT test passed!")
  '
fi

if [[ "${1}" == "luarocks" ]]; then
  if ! which luarocks > /dev/null; then
    ( >&2 echo "luarocks binary not found in PATH")
    exit 1
  fi
  echo "Building rockfile..."
  luarocks --lua-version=5.1 make --local "${ROCKSPEC_FILE}"
fi

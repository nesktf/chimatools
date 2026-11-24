# chimatools
![chimatools](chimatools.png) 

Spritesheet management library for C/C++, with LuaJIT bindings.

This library provides some tools to load and create `.chima` asset files. These files are optimized to
be loaded easily in game engines that use Vulkan/OpenGL or similar.

You can find some usage examples [here](./examples).

## Utils
The library provides two cli utilities for convenience; `chima-write` and `chima-read`.

`chima-write` exports `.chima` assets using a `.conf` file where you must define all your sprite images
and optionally some extra generation options, for example:
```conf
output "sheet.chima"
square-dims true
base2-dims true
packing-method skyline-bl
background 0x00000000
padding 2

input "examples/data/chimata.png"
  frametime 1
  name "chimata"

input "examples/data/witchmacs_small.png"
  frametime 2
  name "witchmacs_small"

anim "examples/data/honk.gif"
  name "honk"

anim "examples/data/keiki_hello.gif"
  name "keiki_hello"

anim "examples/data/kogalick.gif"
  name "kogalick"
```

`chima-read` lets you inspect `.chima` files, export the contained spritesheet atlas png and
the sprite metadata using the standard asesprite json format.

## Building
You can either install the library on your system (as a shared library) or include it in your
project's CMakeLists as a shared or static library.

```sh
$ cmake -B build_shared -DCMAKE_BUILD_TYPE=Release -DCHIMA_SHARED_BUILD=1 # shared build
$ make -C build_shared -j$(nproc)
$ sudo make -C build_shared install
$ cmake -B build_static -DCMAKE_BUILD_TYPE=Release # static build
$ make -C build_static -j$(nproc)
```

In your CMake project
```cmake
cmake_minimum_required(VERSION 3.10)
project(my_funny_project CXX C)
# ...
# then either
add_subdirectory(/path/to/chimatools)
target_include_directories(/path/to/chimatools/include/)
# or 
find_package(chimatools REQUIRED)
target_include_directories(${CHIMATOOLS_INCLUDE_DIRS})
# then finally
target_link_libraries(${PROJECT_NAME} chimatools)
```

To build a luarocks package, run the script `build_lua.sh`.

## External libraries
- [stb_image](https://github.com/nothings/stb/blob/master/stb_image.h) 
- [stb_image_write](https://github.com/nothings/stb/blob/master/stb_image_write.h)
- [stb_rect_pack](https://github.com/nothings/stb/blob/master/stb_rect_pack.h)

## TODO
- Write proper docs

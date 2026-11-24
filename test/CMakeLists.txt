cmake_minimum_required(VERSION 3.25)
include(FetchContent)

set(FETCHCONTENT_UPDATES_DISCONNECTED ON CACHE BOOL "Don't update dependencies")

project(chima_test C CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} $ENV{CFLAGS} -Wall -Wextra -Wpedantic -Wno-psabi")
set(CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS} -O0 -g2 -ggdb -fsanitize=address,leak")
set(CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS} -O3")

set(CHIMA_TEST_DATA_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../examples/data")
get_filename_component(CHIMA_TEST_DATA_DIR "${CHIMA_TEST_DATA_DIR}" ABSOLUTE)

file(GLOB CHIMA_TEST_SRC "${CMAKE_CURRENT_SOURCE_DIR}/*.c")

if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/munit/munit.c")
  set(munit_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/munit")
else()
  message(STATUS "chimatools: Fetching munit contents...")
  FetchContent_Declare(
    munit
    GIT_REPOSITORY https://github.com/nemequ/munit.git
    GIT_TAG fbbdf14
  )
  FetchContent_MakeAvailable(munit)
endif()

add_executable(chima_test ${CHIMA_TEST_SRC} ${munit_SOURCE_DIR}/munit.c)
target_include_directories(chima_test
  PRIVATE
  "${CMAKE_CURRENT_BINARY_DIR}"
  "${CMAKE_CURRENT_SOURCE_DIR}"
  "${CMAKE_CURRENT_SOURCE_DIR}/../src"
  "${munit_SOURCE_DIR}"
)
target_link_libraries(chima_test PRIVATE chimatools)
target_compile_definitions(chima_test PRIVATE -DCHIMA_TEST_DATA_DIR=\"${CHIMA_TEST_DATA_DIR}\")

add_executable(chima_cpp_test cpp_wrapper.cpp)
set_target_properties(chima_cpp_test PROPERTIES CXX_STANDARD 17)
target_include_directories(chima_cpp_test
  PRIVATE
  "${CMAKE_CURRENT_BINARY_DIR}"
  "${CMAKE_CURRENT_SOURCE_DIR}"
  "${CMAKE_CURRENT_SOURCE_DIR}/../include"
)
target_link_libraries(chima_cpp_test PRIVATE chimatools)
target_compile_definitions(chima_cpp_test PRIVATE
  CHIMA_INCLUDE_IOSTREAM
  -DCHIMA_TEST_DATA_DIR=\"${CHIMA_TEST_DATA_DIR}\"
)

enable_testing()
add_test(NAME chima_test COMMAND chima_test)
add_test(NAME chima_cpp_test COMMAND chima_cpp_test)

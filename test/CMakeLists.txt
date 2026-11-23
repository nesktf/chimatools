cmake_minimum_required(VERSION 3.25)
include(FetchContent)

set(FETCHCONTENT_UPDATES_DISCONNECTED ON CACHE BOOL "Don't update dependencies")

project(chima_test C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_C_STANDARD 11)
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

add_executable(${PROJECT_NAME} ${CHIMA_TEST_SRC} ${munit_SOURCE_DIR}/munit.c)
target_include_directories(${PROJECT_NAME}
  PRIVATE
  "${CMAKE_CURRENT_BINARY_DIR}"
  "${CMAKE_CURRENT_SOURCE_DIR}"
  "${CMAKE_CURRENT_SOURCE_DIR}/../src"
  "${munit_SOURCE_DIR}"
)
target_link_libraries(${PROJECT_NAME} PRIVATE chimatools)
target_compile_definitions(${PROJECT_NAME} PRIVATE -DCHIMA_TEST_DATA_DIR=\"${CHIMA_TEST_DATA_DIR}\")
enable_testing()
add_test(NAME ${PROJECT_NAME} COMMAND ${PROJECT_NAME})

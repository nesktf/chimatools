#include "tests.h"

static MunitResult test_arena_basic(const MunitParameter params[], void* user_data_or_fixture) {
  UNUSED(params);
  UNUSED(user_data_or_fixture);

  chima_Arena* arena = chima__create_arena(1024);
  munit_assert_ptr_not_null(arena);

  void* p1 = chima__arena_alloc(arena, 128);
  munit_assert_ptr_not_null(p1);

  size_t off1 = chima__arena_save_offset(arena);
  munit_assert_size(off1, >=, 128);

  void* p2 = chima__arena_alloc(arena, 256);
  munit_assert_ptr_not_null(p2);
  munit_assert_ptr_not_equal(p1, p2);

  size_t off2 = chima__arena_save_offset(arena);
  munit_assert_size(off2, >, off1);

  chima__arena_reset_offset(arena, off1);
  munit_assert_size(chima__arena_save_offset(arena), ==, off1);

  char* str = chima__arena_strndup(arena, "chimastring", 11);
  munit_assert_ptr_not_null(str);
  munit_assert_string_equal(str, "chimastring");

  chima__arena_reset(arena);
  munit_assert_size(chima__arena_save_offset(arena), ==, 0);

  chima__destroy_arena(arena);
  return MUNIT_OK;
}

static MunitResult test_mem_stream(const MunitParameter params[], void* user_data_or_fixture) {
  UNUSED(params);
  UNUSED(user_data_or_fixture);

  const uint8_t src_data[] = "0123456789abcdef";
  chima__MemStream stream = {
    .data = src_data,
    .size = sizeof(src_data) - 1,
    .pos = 0,
  };

  char buf[8];
  size_t read = chima__mem_io.read(buf, 1, 4, &stream);
  munit_assert_size(read, ==, 4);
  munit_assert_memory_equal(4, buf, "0123");
  munit_assert_long(chima__mem_io.tell(&stream), ==, 4);

  int seek_res = chima__mem_io.seek(&stream, 6, CHIMA_SEEK_CUR);
  munit_assert_int(seek_res, ==, 0);
  munit_assert_long(chima__mem_io.tell(&stream), ==, 10);

  read = chima__mem_io.read(buf, 1, 6, &stream);
  munit_assert_size(read, ==, 6);
  munit_assert_memory_equal(6, buf, "abcdef");
  munit_assert_int(chima__mem_io.eof(&stream), ==, 1);

  seek_res = chima__mem_io.seek(&stream, 2, CHIMA_SEEK_SET);
  munit_assert_int(seek_res, ==, 0);
  munit_assert_long(chima__mem_io.tell(&stream), ==, 2);

  seek_res = chima__mem_io.seek(&stream, -4, CHIMA_SEEK_END);
  munit_assert_int(seek_res, ==, 0);
  munit_assert_long(chima__mem_io.tell(&stream), ==, 12);

  return MUNIT_OK;
}

static MunitTest tests[] = {
  {"/core/arena_basic", test_arena_basic, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
  {"/core/mem_stream", test_mem_stream, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
  {NULL, NULL, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
};

TestData core_tests = {
  .tests = tests,
  .len = ARRSZ(tests) - 1,
};

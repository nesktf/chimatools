#ifndef CHIMA_TESTS_H
#define CHIMA_TESTS_H

#include "chimatools_internal.h"
#include <munit.h>

typedef struct TestData {
  MunitTest* tests;
  size_t len;
} TestData;

extern TestData load_tests;

#endif // CHIMA_TESTS_H

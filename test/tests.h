#ifndef CHIMA_TESTS_H
#define CHIMA_TESTS_H

#include "chimatools_internal.h"
#include <munit.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct TestData {
  MunitTest* tests;
  size_t len;
} TestData;

extern TestData core_tests;
extern TestData image_tests;
extern TestData anim_tests;
extern TestData atlas_tests;
extern TestData sheet_tests;

#endif // CHIMA_TESTS_H

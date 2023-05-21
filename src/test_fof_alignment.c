#include <unity/unity.h>

#include "fofs.h"
#include "fofs_private.h"
#include "memory.h"
#include "test.h"

void test_fof_alignment(void)
{
  TEST_ASSERT_EQUAL_INT(0, sizeof(Chunk) % CACHE_LINE_SIZE);
  TEST_ASSERT_EQUAL_INT(0, sizeof(Fof) % CACHE_LINE_SIZE);
  TEST_ASSERT_EQUAL_INT(0, sizeof(FofBank) % CACHE_LINE_SIZE);
}

#include <unity/unity.h>

#include "fofs.h"
#include "fofs_private.h"
#include "memory.h"
#include "test.h"


Sample* allocate_buffer(int* status, int size, int chans)
{
  Sample *buf;
  
  size = size * chans * sizeof(Sample);
  *status = posix_memalign((void*) &buf, CACHE_LINE_SIZE, size);
  if (*status != 0)
    return NULL;
  return buf;
}

void setUp(void)
{
}

void tearDown(void)
{
}

void test_fof_alignment(void);
void test_fof_chunk(void);
void test_fof_bank(void);
void test_preallocation(void);
void test_allocate_fof(void);
void test_compute_fofs(void);

// not needed when using generate_test_runner.rb
int main(void)
{
  fof_set_trace_level(0);
  UNITY_BEGIN();
  RUN_TEST(test_fof_alignment);
  RUN_TEST(test_fof_bank);
  RUN_TEST(test_fof_chunk);
  RUN_TEST(test_preallocation);
  RUN_TEST(test_allocate_fof);
  RUN_TEST(test_compute_fofs);
  return UNITY_END();
}

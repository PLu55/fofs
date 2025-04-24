#include <unity/unity.h>
#include <math.h>

#include "fofs.h"
#include "fofs_private.h"
#include "test.h"
#include "util.h"


void test_util_allocate_buffer(void)
{
  int status;
  int n_chans;
  int size;
  Sample** buf;
  Sample* p;

  size = 256;
  n_chans = 4;
  buf = allocate_buffer(size, n_chans, &status);
  TEST_ASSERT_NOT_NULL(buf);

  p = (Sample*)(buf + n_chans);
  for (int i = 0; i < n_chans; i++)
  {
    TEST_ASSERT_TRUE(p + i * size == buf[i] );
  }
}

void test_util_sin_gen(void)
{
  int status;
  int n_chans;
  int size;
  Sample** buf;
  Sample r;
  size = 48000;
  n_chans = 1;

  buf = allocate_buffer(size, n_chans, &status);
  TEST_ASSERT_NOT_NULL(buf);

  sin_gen(1000.0f, 1.0f, n_chans, 48000, 0, size, buf);
  r = rms(buf[0], size);
  TEST_ASSERT_TRUE(fabsf(r - (Sample)M_SQRT1_2) <  1e-3f);
}

void test_util_separate_to_interleaved(void)
{
  int status;
  int n_chans;
  int size;
  Sample** buf1;
  Sample* buf2;
  Sample** buf3;

  size = 256;
  n_chans = 4;

  buf1 = allocate_buffer(size, n_chans, &status);
  TEST_ASSERT_NOT_NULL(buf1);
  buf2 = allocate_buffer_i(size, n_chans, &status);
  TEST_ASSERT_NOT_NULL(buf2);
  buf3 = allocate_buffer(size, n_chans, &status);
  TEST_ASSERT_NOT_NULL(buf3);
  
  sin_gen(1000.0f, 1.0f, n_chans, 48000, 0, size, buf1);
  separate_to_interleaved(buf2, buf1, n_chans, size);
  interleaved_to_separate(buf3, buf2, n_chans, size);
  for(int i = 0; i < size; i++)
  {
    for(int j = 0; j < n_chans; j++)
    {
      TEST_ASSERT_EQUAL_FLOAT(*(buf1[j] + i), *(buf3[j] + i));
    }
  }
}

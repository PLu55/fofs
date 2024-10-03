#include <unity/unity.h>
#include <sys/types.h>

#include "fofs.h"
#include "fofs_private.h"
#include "memory.h"
#include "test.h"
#include "util.h"

#define BUF_SIZE 256

void test_compute_fofs(void)
{
  FofBank* bank;
  int sampleRate = 48000;
  FofMode mode = FOF_MONO;
  int status;
  float args[FOF_NUMARGS];
  Sample **buf;
  uint32_t buf_size = BUF_SIZE;
  Fof* fof;
  uint64_t n;
  Sample min, max;
  double sum;
  uint m;

  TEST_ASSERT_TRUE(buf_size < MAX_BUFFER_SIZE);
  
  buf = allocate_buffer(buf_size, MAX_N_CHANS, &status);
  TEST_ASSERT_NOT_NULL(buf);
  TEST_ASSERT_EQUAL_INT(0, status);

  args[FOF_ARG_ampl] = 1.0f;  
  args[FOF_ARG_freq] = 100.0f;
  args[FOF_ARG_gliss] = 0.0f;
  args[FOF_ARG_phi] = 0.0f;
  args[FOF_ARG_beta] = 0.3f;
  args[FOF_ARG_alpha] = 2.5f;
  args[FOF_ARG_amin] = 0.001f;
  args[FOF_ARG_cutoff] = 0.002f;
  args[FOF_ARG_pan1] = 0.0f;
  args[FOF_ARG_pan2] = 0.0f;
  args[FOF_ARG_pan3] = 0.0f;
   
  bank = fof_newBank(sampleRate, mode, 1, buf_size);
  TEST_ASSERT_NULL(bank->chunks->fofs);
   
  fof_add_v(bank, 0.0, args);
  TEST_ASSERT_NOT_NULL(bank->chunks->fofs);
  fof = bank->chunks->fofs;
  TEST_ASSERT_NULL(fof->next);
  m = fof_get_total_count(bank);
  TEST_ASSERT_EQUAL_INT(1, m);
  n = fof->dur;
  min = INFINITY;
  max = -INFINITY;
  sum = 0.0;

  while(bank->n < n)
  {
    fof_next(bank, buf_size, buf);
    for (int i = 0; i < buf_size; i++)
    {
      Sample s = *(buf[0] + i);
       
      min = s < min ? s: min;
      max = s > max ? s: max;
      sum += s * s;
    }
  }
  sum = sqrt( sum / (double) n);
  printf("min: %e max: %e RMS: %e\n", min, max, sum);
  TEST_ASSERT_FLOAT_WITHIN(1e-6 , 0.0f, max+min);
  TEST_ASSERT_FLOAT_WITHIN(0.1f, -1.0f, min);
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 1.0f, max);
  TEST_ASSERT_FLOAT_WITHIN(1e-3, 0.23588, sum);
  free(buf);
  fof_freeBank(bank);
}

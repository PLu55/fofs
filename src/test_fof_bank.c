#include <unity/unity.h>

#include "fofs.h"
#include "fofs_private.h"
#include "memory.h"
#include "test.h"

void test_fof_bank(void)
{
  FofBank* bank;
  int sampleRate = 48000;
  FofMode mode = FOF_MONO;
  int nChans = fof_ModeToChannels(mode);
  
  bank = fof_newBank(sampleRate, mode, 0, MAX_BUFFER_SIZE);
  TEST_ASSERT_NOT_NULL(bank);
  TEST_ASSERT_NULL(bank->chunks);
  TEST_ASSERT_EQUAL_INT(0, bank->n);
  TEST_ASSERT_EQUAL_INT(0, bank->fofsCnt);
  TEST_ASSERT_EQUAL_INT(0, bank->fofsActiveCnt);
  TEST_ASSERT_EQUAL_INT(mode, bank->mode);
  TEST_ASSERT_EQUAL_INT(nChans, bank->channels);
  TEST_ASSERT_EQUAL_INT(sampleRate, bank->sampleRate);
  
  fof_freeBank(bank);
}

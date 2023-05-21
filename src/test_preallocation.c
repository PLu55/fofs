#include <unity/unity.h>

#include "fofs.h"
#include "fofs_private.h"
#include "memory.h"
#include "test.h"

void test_preallocation(void)
{
   FofBank* bank;
   int sampleRate = 48000;
   FofMode mode = FOF_MONO;
   int status;
   Chunk* chunk;

   bank = fof_newBank(sampleRate, mode, 0, MAX_BUFFER_SIZE);
   status = fof_preAllocateFofs(bank, FOF_CHUNK_SIZE * 2);
   TEST_ASSERT_EQUAL_INT(0, status);
   
   chunk = bank->chunks;
   TEST_ASSERT_NOT_NULL(chunk);
   TEST_ASSERT_NOT_NULL(chunk->next);
   TEST_ASSERT_NULL(chunk->next->next);
   
   fof_freeBank(bank);
}

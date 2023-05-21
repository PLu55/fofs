#include <unity/unity.h>

#include "fofs.h"
#include "fofs_private.h"
#include "memory.h"
#include "test.h"

void test_allocate_fof(void)
{
   FofBank* bank;
   int sampleRate = 48000;
   FofMode mode = FOF_MONO;
   Chunk* chunk;
   Fof* fof;
   int i;

   bank = fof_newBank(sampleRate, mode, 0, MAX_BUFFER_SIZE);
   
   //printf("bank: %p -> %p\n", bank, bank + 1);
   TEST_ASSERT_NOT_NULL(bank);
   TEST_ASSERT_NULL(bank->chunks);
   fof = allocateFof(bank);
   TEST_ASSERT_NOT_NULL(fof);
   chunk = bank->chunks;
   TEST_ASSERT_NOT_NULL(chunk);
   //printf("chunk: %p -> %p\n", chunk, chunk + 1);
   //printf("chunk->next: %p \n", chunk->next);
   TEST_ASSERT_NULL(chunk->next);
   
   fof_freeBank(bank);
   
   bank = fof_newBank(sampleRate, mode, 1, MAX_BUFFER_SIZE);

   TEST_ASSERT_NOT_NULL(bank);
   fof = allocateFof(bank);
   TEST_ASSERT_NOT_NULL(fof);
   chunk = bank->chunks;
   TEST_ASSERT_NOT_NULL(chunk);

   for(i = 0; i < FOF_CHUNK_SIZE - 1; i++)
   {
     fof = allocateFof(bank);
     TEST_ASSERT_NOT_NULL(fof);
   }
   TEST_ASSERT_EQUAL(chunk, bank->chunks);
   TEST_ASSERT_NULL(chunk->freeFofs);
   fof = allocateFof(bank);
   TEST_ASSERT_NOT_EQUAL(chunk, bank->chunks);
   
   fof_freeBank(bank);
}

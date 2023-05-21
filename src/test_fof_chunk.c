#include <unity/unity.h>

#include "fofs.h"
#include "fofs_private.h"
#include "memory.h"
#include "test.h"

void test_fof_chunk(void)
{
  FofBank* bank;
  Chunk* chunk;
  int sampleRate = 48000;
  FofMode mode = FOF_MONO;
  int status;
  int i;
  Fof* fof;
  Fof* fof2;
  
  bank = fof_newBank(sampleRate, mode, 0, MAX_BUFFER_SIZE);

  status = allocateFofChunk(bank, &chunk);
  TEST_ASSERT_EQUAL_INT(0, status);
  TEST_ASSERT_NOT_NULL(chunk);
  TEST_ASSERT_EQUAL(chunk, bank->chunks);
  TEST_ASSERT_NULL(bank->chunks->next);
  TEST_ASSERT_NOT_NULL(chunk->freeFofs);
  TEST_ASSERT_NULL(bank->chunks->fofs);
  TEST_ASSERT_EQUAL(chunk->freeFofs, (char*)chunk + sizeof(Chunk));

  TEST_ASSERT_NOT_NULL(chunk->freeFofs->next);


  fof = chunk->freeFofs;
  fof2 = fof + FOF_CHUNK_SIZE - 2;
  TEST_ASSERT_NOT_NULL(fof2->next);
  fof2 = fof + FOF_CHUNK_SIZE - 1;
  TEST_ASSERT_NULL(fof2->next);
  TEST_ASSERT_LESS_THAN((char*)chunk + sizeof(Chunk) + sizeof(Fof) * FOF_CHUNK_SIZE,
			fof2);
  i = 0;
  while (fof != NULL && i < FOF_CHUNK_SIZE)
  {
    TEST_ASSERT_EQUAL(chunk, fof->chunk);
    fof = fof->next;
    i++;
  }
  TEST_ASSERT_EQUAL(FOF_CHUNK_SIZE, i);
  TEST_ASSERT_NULL(fof);
  
  fof_freeBank(bank);
}

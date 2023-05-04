#include <unity/unity.h>

#include "fofs.h"
#include "fofs_private.h"
#include "memory.h"

#define MAX_BUFFER_SIZE 1024
#define MAX_N_CHANS 8

Sample** allocate_buffer(int* status, int size, int chans)
{
  Sample **buf;
  void *mem;
  
  size = size * chans * sizeof(Sample) + sizeof(Sample*) * chans;
  *status = posix_memalign((void**) &mem, CACHE_LINE_SIZE, size);
  if (*status != 0)
    return NULL;
			   
  buf = (Sample**) mem;
  mem = (Sample**) mem + chans; 
  for (int i = 0; i < chans; i++)
  {
    buf[i] = (Sample*) mem + i * size; 
  }
  return buf;
}

void setUp(void)
{
}

void tearDown(void)
{
}

void test_fof_alignment(void)
{
  TEST_ASSERT_EQUAL_INT(0, sizeof(Chunk) % CACHE_LINE_SIZE);
  TEST_ASSERT_EQUAL_INT(0, sizeof(Fof) % CACHE_LINE_SIZE);
  TEST_ASSERT_EQUAL_INT(0, sizeof(FofBank) % CACHE_LINE_SIZE);
}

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
  TEST_ASSERT_EQUAL_INT(0, bank->m);
  TEST_ASSERT_EQUAL_INT(mode, bank->mode);
  TEST_ASSERT_EQUAL_INT(nChans, bank->channels);
  TEST_ASSERT_EQUAL_INT(sampleRate, bank->sampleRate);
  
  fof_freeBank(bank);
}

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

void test_allocateFof(void)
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

void test_compute_fofs(void)
{
   FofBank* bank;
   int sampleRate = 48000;
   FofMode mode = FOF_MONO;
   int status;
   float args[FOF_NUMARGS];
   Sample **buf;
   uint32_t buf_size = MAX_BUFFER_SIZE;
   Fof* fof;
   uint64_t n;
   Sample min, max;
   double sum;
   uint m;
   uint k;

   buf = allocate_buffer(&status, MAX_BUFFER_SIZE, MAX_N_CHANS);
   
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
   
   bank = fof_newBank(sampleRate, mode, 1, MAX_BUFFER_SIZE);
   TEST_ASSERT_NULL(bank->chunks->fofs);
   
   fof_add_v(bank, 0.0, args);
   TEST_ASSERT_NOT_NULL(bank->chunks->fofs);
   fof = bank->chunks->fofs;
   TEST_ASSERT_NULL(fof->next);
   fof_getCount(bank, &m, &k);
   TEST_ASSERT_EQUAL_INT(1, m);
   n = fof->dur;
   min = INFINITY;
   max = -INFINITY;
   sum = 0.0;
   Sample *buf_c = buf[0];

   //printf("buf_c: %p\n", buf_c);
   while(bank->n < n)
   {
     fof_next(bank, buf_size, buf);

     for (int i = 0; i < buf_size; i++)
     {
       Sample s = buf_c[i];
       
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

// not needed when using generate_test_runner.rb
int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_fof_alignment);
    RUN_TEST(test_fof_bank);
    RUN_TEST(test_fof_chunk);
    RUN_TEST(test_preallocation);
    RUN_TEST(test_allocateFof);
    RUN_TEST(test_compute_fofs);
    return UNITY_END();
}

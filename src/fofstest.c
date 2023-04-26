/*
 * File fofstest.c
 *
 * Version: 4.pre-alpha
 */

#include <stdio.h>
#include <sys/types.h>
#include <stdlib.h>
#include <math.h>
#include <assert.h>

#include "fofs.h"
#include "fofs_private.h"
#include "memory.h"

#define BUF_SIZE 1024
#define SAMPLE_RATE 48000

void fofSize(int* ChunkSize, int* BankSize, int* FofSize)
{
  *ChunkSize = sizeof(Chunk);
  *BankSize = sizeof(FofBank);
  *FofSize = sizeof(Fof);
}

float rms(int n, float* x)
{
  float r = 0.0;
  
  for( int i = 0; i < n; i++)
  {
    r += *x * *x;
    x++;
  }
  return sqrt(r/(float) n);
}

float min(int n, float* x)
{
    float r = INFINITY;
  
  for( int i = 0; i < n; i++)
  {
    r = *x < r? *x : r;
    x++;
  }
  return r;
}

float max(int n, float* x)
{
  float r = -INFINITY;
  
  for( int i = 0; i < n; i++)
  {
    r = *x > r? *x : r;
    x++;
  }
  return r;
}

int main(int argc, char** args)
{
  float a[FOF_NUMARGS];
  int nchan = 1;
  FofBank* bank;
  float *buf, *bp;;
  float dur = 5.0f;
  int N = dur * SAMPLE_RATE;
  float r, mi, ma;
  int status;
  
  printf("sizeof(ChunkSize): %ld sizeof(FofBank): %ld sizeof(Fof): %ld\n",
	 sizeof(Chunk), sizeof(FofBank), sizeof(Fof));
 
  status = posix_memalign((void**) &buf, FOF_CHUNK_ALIGNMENT,  N * nchan * sizeof(float));

  if( status != 0)
  {
    return status;
  }
  
  bp = buf;
  bank = fof_newBank(SAMPLE_RATE, FOF_MONO, 0);
  printf("A\n");
  a[FOF_ARG_ampl] = 1.0f;  
  a[FOF_ARG_freq] = 100.0f;
  a[FOF_ARG_gliss] = 0.0f;
  a[FOF_ARG_phi] = 0.0f;
  a[FOF_ARG_beta] = 0.3f;
  a[FOF_ARG_alpha] = 2.5f;
  a[FOF_ARG_amin] = 0.001f;
  a[FOF_ARG_cutoff] = 0.002f;
  a[FOF_ARG_pan1] = 0.0f;
  a[FOF_ARG_pan2] = 0.0f;
  a[FOF_ARG_pan3] = 0.0f;

  fof_add_v(bank, 0.0, a);
  printf("B\n");
  printf("   bp: %p\n", bp);

  assert(bank->chunks != NULL);
  assert(bank->chunks->freeFofs != NULL);
  assert(bank->chunks->fofs != NULL);

  printf("  bank->chunks: %p\n", bank->chunks);
  printf("  bank->chunks->freeFofs: %p\n", bank->chunks->freeFofs); // this is NULL
  printf("  bank->chunks->fofs: %p\n", bank->chunks->fofs);
  
  while ( bp - buf + BUF_SIZE < N )
    {
      printf("   pos: %d\n", bp - buf + BUF_SIZE);
      //fof_nextI(bank, BUF_SIZE, bp);
      fof_next(bank, BUF_SIZE, &bp);
      printf("B2\n");
      bp += BUF_SIZE;
    }
  printf("C\n");
  r = rms(N, buf);
  mi = min(N, buf);
  ma = max(N, buf);

  printf("rms: %f %f %f\n", r, mi, ma);
  
  fof_freeBank(bank);


  free(buf);
  
  return 0;
}

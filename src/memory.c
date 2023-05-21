#include <stdio.h>
#include "fofs.h"
#include "fofs_private.h"
#include "memory.h"
#include "trace.h"
#include "options.h"

/* list of free fofs are local to a chunk */

int allocateFofChunk(FofBank* bank, Chunk** chunk)
{
  Chunk* _chunk;
  Fof* fof;
  int status;

  TRACE(5, "allocateFofChunk");
    
  status = posix_memalign((void**) &_chunk, CACHE_LINE_SIZE, sizeof(Chunk) +
			  sizeof(Fof) * FOF_CHUNK_SIZE);

  if( status != 0)
  {
    *chunk = NULL;
    return status;
  }
  
  _chunk->next = bank->chunks;
  bank->chunks = _chunk;
  fof = (Fof*)(_chunk + 1);
  _chunk->freeFofs = fof;
  _chunk->fofs = NULL;
  
  for(int i = 0; i < FOF_CHUNK_SIZE - 1; i++)
  {
    fof->chunk = _chunk;
    fof->next = fof + 1;
    fof = fof->next;
  }
  fof->chunk = _chunk;
  fof->next = NULL;
  
  if (chunk != NULL)			  
    *chunk = _chunk; 
  return FOF_STATUS_SUCCESS;
}

Fof* allocateFof(FofBank* bank)
{
  Chunk* chunk = bank->chunks;
  Fof* fof = NULL;
  int status;

  TRACE(5, "allocateFof");

  while(fof == NULL)
  {
    if (chunk == NULL)
    {
      TRACE(6, "   allocateFofChunk");
      status = allocateFofChunk(bank, &chunk);
      if (status != 0)
	return NULL;
      
      //chunk->next = bank->chunks;
      //bank->chunks = chunk;
    }	
    else if (chunk->freeFofs != NULL)
    {
      TRACE(6, "   get free fof");
      fof = chunk->freeFofs;
      chunk->freeFofs = fof->next;
      fof->next = NULL;
    }
    else
    {
      TRACE(6, "   next chunk");
      chunk = chunk->next;
    }
  }
  bank->m++;
  TRACE(5, "allocateFof <---");
  return fof;
}

inline void linkFof(FofBank* bank, Fof* fof)
{
  fof->next = fof->chunk->fofs;
  fof->chunk->fofs = fof;
}
 
void freeFof(FofBank* bank, Fof* fof)
{
  TRACE(5, "freeFof");

  fof->next = fof->chunk->freeFofs;
  fof->chunk->freeFofs = fof;
}

int fof_preAllocateFofs(FofBank* bank, int n)
{
  int status;

  TRACE_1(5, "preAllocateFofs: %d", n);

  if (n & (FOF_CHUNK_SIZE - 1))
    n = + FOF_CHUNK_SIZE;
  n = n / FOF_CHUNK_SIZE;
  for(int i = 0; i < n; i++)
  {
    status = allocateFofChunk(bank, NULL);
    if (status != 0)
    {
      return status;
    }
  }
  return 0;
}

FofBank* allocateBank(int* status, int bufSize)
{
  FofBank* bank;

  TRACE_1(5, "allocateBank bufSize: %d", bufSize);

  *status = posix_memalign((void**) &bank, CACHE_LINE_SIZE,
			   sizeof(FofBank) + bufSize * sizeof(Sample));
  TRACE_1(5, "   bank: %p", bank);
  if (*status != 0)
    return NULL;
  bank->buffer = (Sample*)((char*) bank + sizeof(FofBank));
  TRACE_1(5, "   bank->buffer: %p", bank->buffer);
  return bank;
}

inline void freeChunk(Chunk* chunk)
{
  free(chunk);
}

void fof_freeBank(FofBank* bank)
{
  Chunk* chunk = bank->chunks;
  Chunk* next;
  TRACE(5, "fof_freeBank");

  while (chunk != NULL)
  {
    next = chunk->next;
    freeChunk(chunk);
    chunk = next;
  }
  free(bank);
}

int fof_ModeToChannels(FofMode mode)
{
  int chans;
  
  switch(mode)
  {
    case FOF_MONO:
      chans = 1;
      break;
    case FOF_STEREO:
      chans = 2;
      break;
    case FOF_AMB1:
    case FOF_QUAD:
      chans = 4;
      break;
    case FOF_AMB1D:
      chans = 8;
      break;
    default:
      chans = 0;
      break;
  }

  return chans;
}

#ifndef __FOFS_MEMORY_H__
#define __FOFS_MEMORY_H__

#include "fofs_private.h"

#define FOF_CHUNK_SIZE 256    /* number of fofs per chunk */

int allocateFofChunk(FofBank* bank, Chunk** chunk);
Fof* allocateFof(FofBank* bank);
FofBank* allocateBank(int* status, int bufSize);
void freeFof(FofBank* bank, Fof* fof);

#endif

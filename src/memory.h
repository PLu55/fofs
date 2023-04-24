#ifndef __FOFS_MEMORY_H__
#define __FOFS_MEMORY_H__

#include "fofs_private.h"

#define FOF_CHUNK_SIZE 256
#define FOF_CHUNK_ALIGNMENT 64

int allocateFofChunk(FofBank* bank, Chunk** chunk);
Fof* allocateFof(FofBank* bank);
FofBank* allocateBank(int* status);
void freeFof(FofBank* bank, Fof* fof);

#endif

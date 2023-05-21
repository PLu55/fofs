#ifndef __TEST_H__
#define __TEST_H__

#define MAX_BUFFER_SIZE 1024
#define MAX_N_CHANS 8

Sample* allocate_buffer(int* status, int size, int chans);

#endif

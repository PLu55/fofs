#include <math.h>

#include "wavetable.h"


#define CACHE_LINE_SIZE 64

#define PI2 (2.0 * M_PI)

#ifdef QUARTER_TABLE
#  define TAB_SIZE WAVETABLESIZE_4
#else
#  define TAB_SIZE WAVETABLESIZE
#endif

/*
	*buf++ = a * gFof_waveTable[(int)phi & WAVETABLEMASK] *
	  (1.0f - gFof_waveTable[(int)the & WAVETABLEMASK]) * 0.5f;
*/

float gFof_waveTable[TAB_SIZE] __attribute__ ((aligned (CACHE_LINE_SIZE)));

void computeWaveTable()
{
  for (int i=0; i<TAB_SIZE; i++)
  {
    gFof_waveTable[i] = sinf((float)i*(PI2/WAVETABLESIZE));
  }
}

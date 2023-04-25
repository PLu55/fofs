#include <math.h>

#include "wavetable.h"


#define CACHE_LINE_SIZE 64

#define PI2 (2.0 * M_PI)

/*
	*buf++ = a * gFof_waveTable[(int)phi & WAVETABLEMASK] *
	  (1.0f - gFof_waveTable[(int)the & WAVETABLEMASK]) * 0.5f;
*/

float gFof_waveTable[WAVETABLESIZE_4] __attribute__ ((aligned (CACHE_LINE_SIZE)));

void computeWaveTable()
{
  for (int i=0; i<WAVETABLESIZE_4; i++)
  {
    gFof_waveTable[i] = sinf((float)i*(PI2/WAVETABLESIZE));
  }
}

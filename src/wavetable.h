/*
 * File wavetable.c
 *
 * Version: 4.pre-alpha
 */

#ifndef __WAVETABLE_H__
#define __WAVETABLE_H__

/*
 * The actual size of the table is one forth of the given size as
 * only the first qudrant is needed in the table.
 * Wavetable of 16K gives an error < 7e-6
 */
#define K 1024
#define WAVETABLEPOT  14                       /* 2^14 = 16K */
#define WAVETABLESIZE (1 << WAVETABLEPOT)
#define WAVETABLESIZE_2 (WAVETABLESIZE >> 1)
#define WAVETABLESIZE_4 (WAVETABLESIZE >> 2)
#define WAVETABLEMASK (WAVETABLESIZE-1)

extern void computeWaveTable();
extern float gFof_waveTable[];

inline float wt_sin(float phi)
{
  int iphi = (int)(phi + 0.5f) & WAVETABLEMASK;
  float r;
  
  switch(iphi >> (WAVETABLEPOT - 2))
  {
    case 0:
      r = gFof_waveTable[iphi];
      break;
    case 1:
      r = gFof_waveTable[WAVETABLESIZE_2 - iphi - 1];
      break;
    case 2:
      r = -gFof_waveTable[iphi - WAVETABLESIZE_2];
      break;
    case 3:
      r = -gFof_waveTable[WAVETABLESIZE - iphi - 1];
      break;
  }
  return r;
}

#endif

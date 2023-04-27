/*
 * File wavetable.c
 *
 * Version: 4.pre-alpha
 */

#ifndef __WAVETABLE_H__
#define __WAVETABLE_H__

/*
 * Wavetable of 16K gives a SNR of 71.4 dB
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
  return gFof_waveTable[(int)(phi + 0.5f) & WAVETABLEMASK];
}

#endif

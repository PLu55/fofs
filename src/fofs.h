/*
 * File fofs.h
 *
 * Copyright: c 1992-2024 by Peter Lunden
 *
 * Date of Creation:  1992.04.26
 *
 * Author: Peter Lunden (PLu)
 *
 * Purpose: A software fof-syntesizer.
 *
 * Version: 4.pre-alpha
 *
 * History:
 *
 *   2023.05.13 PLu V4.pre-alpha
 *   Added fof_print and used it in fof_add_v.
 *
 *   2023.05.01 PLu V4.pre-alpha
 *   Change the representation of time from double to uint64_t in order to increase 
 *   accuracy. A new type is defined FofTime.
 *
 *   2023.04.22 PLu V4.pre-alpha
 *   Implemented counting of live fofs, new API entry fof_getCount.
 *
 *   2021.06.06 PLu V3.3.3
 *   Glissando was not working. Type mask was missing in case of
 *   non interleaved mixing in fof_computeFof.
 *
 *   2021.06.05 PLu V3.3.2
 *   Made register declarations more local.
 *
 *   2021.06.05 PLu V3.3.1
 *   Fixed the problem that Fofs with glissando was not correctly computed.  
 *
 *   2021.01.05 PLu V3.3.0 
 *   There are problems with noise maybe caused by second order discontinuities.
 *   The program is simplified so that a mono signal is computed for all type of fofs,
 *   then a second step is panning the signal to the correct format.
 *
 *   2020.02.10 PLu V3.2.0
 *   Reverb signals are now affected by distance when it's less the 1m.
 *   In this case the amplitude is equal to the distance.  
 *
 *   2018.06.30 PLu V3.1.1
 *   Fof type was wrong in case of FOF_AMB1D.
 *
 *   2018.06.30 PLu V3.1.0
 *   Added reverb channels in a new ambisonics fof.
 * 
 *   2015.12.14 PLu V3.0.6
 *   Corrected the name of the bw argument to alpha in fof_add.
 * 
 *   2014.08.21 PLu V3.0.4
 *   Prevent late fofs to be added (with t less then current time).
 *
 *   2014.06.15 PLu V3.0.3
 *   Added fof_time entry point.
 *
 *   2014.06.13 PLu V3.0.2
 *   Added fof_add entry point.
 *
 *   2014.06.08 PLu V3.0.1
 *   Remake and simplify the API.
 *
 *   2014.06.04 PLu V2.0.5
 *   Implement configurable memory management. 
 *   Removed global variables to make the code thread-safe.
 *
 *   2014.01.08 PLu V2.0.4
 *   Change type of sample indexies to uint64 to prevent overflow
 *   in longer runs and fixed bug of wrong positioning when fofs 
 *   are started.
 *   
 *   2013.11.29 PLu V2.0.3
 *   Implemented non interleaved channels.
 *   Fix bug, sample computation in the Quad case, buffer pointer where
 *   not correctly updated.
 *
 *   2013.07.19 PLu
 *   Implemented true peak amplitude normalization, added fof_amax().
 *
 *   2013.06.15 PLu
 *   Change the interface, removed iBeg argument in fof_computeOneBuffer
 *
 *   2012.09.01 PLu
 *   Clearing buffer with memset. Fixing bug with sample computation in multi-
 *   channel cases.
 *
 *   2012.01.08 PLu
 *   Adding ambisonics based panning.
 *
 *   2010.09.29 PLu
 *   Hide data structures that do not need to be exposed
 *
 *   2007.09.29 PLu
 *   Make as independent library
 *
 *   1996.05.26 PLu
 *   Porting to MCL-PPC 3.9.
 *
 *   1995.09.05 PLu
 *   Implementing quad fofs.
 *
 *   1995.09.05 PLu
 *   Changeing the type of samples to float.
 *
 */

#ifndef __FOFS_H__
#define __FOFS_H__

#include <stddef.h>
#include <stdint.h>
#include <math.h>

#ifdef __cplusplus
extern "C"
{
#endif

typedef float Sample;

typedef uint64_t FofTime;

typedef struct FofBank_S FofBank;

typedef enum {
  FOF_MONO = 1,       /* Mono format, no panning is made */
  FOF_STEREO = 2,     /* Stereo format, first panning argument is used */ 
  FOF_QUAD = 3,       /* Quadrophonic format, both panning arguments are used */
  FOF_AMB1 = 4,       /* First order Ambisonics format, panning arguments are azmuth and elevation */
  FOF_AMB1D = 5       /* First order Ambisonics format, panning arguments are azmuth, elevation and distance */
} FofMode;

enum {
  FOF_ARG_ampl = 0,
  FOF_ARG_freq,  
  FOF_ARG_gliss,
  FOF_ARG_phi,
  FOF_ARG_beta,
  FOF_ARG_alpha,
  FOF_ARG_amin,
  FOF_ARG_cutoff,
  FOF_ARG_pan1,
  FOF_ARG_pan2,
  FOF_ARG_pan3,
  FOF_NUMARGS
};

enum {
  FOF_STATUS_SUCCESS = 0,
  FOF_STATUS_FALIURE = -1,
  FOF_STATUS_ERR_MEM = 1,
  FOF_STATUS_LATE = 2        /* FOF is to late, no added */
};

extern char* fof_version(void);

//extern void fof_print(FofTime time_us, float* argv);

extern int fof_preAllocateFofs(FofBank* bank, int n);
  /* Preallocate the number of chunk that can contain n fofs */

extern FofBank* fof_newBank(int sampleRate, FofMode mode, int allocFofs, int bufSize);
  
extern void fof_freeBank(FofBank* bank);
  /* Free the resources allocated by fof_newBank */

extern int fof_add_v(FofBank* bank, FofTime time, float* args);

extern int fof_add(FofBank* bank,
                    FofTime time, float ampl, float freq, float gliss, float phi,
                    float beta, float alpha, float amin, float cutoff,
		    float pan1, float pan2, float pan3 );
  /*
   *  Adds one fof to the queue of active fofs.
   *  The parameters are:
   *		time: start time of the fof generator in microseconds.
   *		ampl: peek ampitude where 1.0 is maximum.
   *		freq: center frequency [Hz].
   *		gliss: glissando [oct/s].
   *		phi: initial phase [2pi rad].
   *		beta: attac time [s]. Note, it's not beta as Rodet defined it.
   *		alpha: decay rate (exponential), alpha = bw/pi
   *		amin: cutoff level.
   *		cutoff: cutoff time [s].
   *		pan1: depends on the mode of the fof_bank.
   *		pan2: depends on the mode of the fof_bank.
   *		pan3: depends on the mode of the fof_bank.
   */

extern int fof_nextI(FofBank* bank, int n, Sample *buf);
  /* Compute samples and fill a buffer with the result where the channels
   * are interleved and advance the time pointer.
   * The parameters are:
   *    bank: a fof bank allocated by the fof_newBank function.
   *    n: number of sample in the buffer.
   *    buf: a pointer to the buffer to be filled with samples.
   */
  
extern int fof_next(FofBank* bank, int n, Sample **buf);
  /* Compute samples and fill buffer with the result where the
     channels are non interlieved and advance the time pointer.
     * The parameters are:
     *    bank: a fof bank allocated by the fof_newBank function.
     *    n: number of sample in the buffer.
     *    buf: an array of pointer to the buffers to be filled with samples,
     *       one for each channel.
     */

  extern void fof_getCount(FofBank* bank, uint32_t* m, uint32_t* k);
  /* Returns the number of currently live (m) and active (k) fof.
   */
  
extern FofTime fof_time(FofBank* bank);
  /* Returns the time of the next buffer to be computed.  */

extern uint64_t fof_timeI(FofBank* bank);
  /* Returns the sample index of the next buffer to be computed. */

extern void fof_set_timeI(FofBank* bank, uint64_t n);
    /* Sets the sample index of the next buffer to be computed. */

extern void fof_set_trace_level(int level);

extern int fof_ModeToChannels(FofMode mode);
  /* Returns the number of channels that the given mode implies. */

extern int fof_get_total_count(FofBank* bank);
			       
extern int fof_get_active_count(FofBank* bank);

static inline double fof_alpha_to_t60(double alpha)
{
  return log(1e-6) / -alpha;
}

static inline double fof_t60_to_alpha(double t60)
{
  return log(1e-6) / -t60;
}

static inline double fof_alpha_to_bw(double alpha)
{
  return alpha * M_PI;
}

static inline double fof_bw_to_alpha(double bw)
{
  return bw / M_PI;
}

#ifdef __cplusplus
}
#endif
#endif

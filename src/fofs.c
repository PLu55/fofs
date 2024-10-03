/*
 * File fofs.c
 *
 * Copyright: c 1992-2023 by Peter Lunden
 *
 * Date of Creation:  1992.04.26
 *
 * Author: Peter Lunden (PLu)
 *
 * Purpose: A software fof-syntesizer.
 *
 * Version: 4.pre-alpha
 *
 * History: see fofs.h
 *
 */

#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "fofs.h"
#include "fofs_private.h"
#include "memory.h"
#include "wavetable.h"
#include "trace.h"
#include "options.h"

#ifdef __SSE3__
#include <pmmintrin.h>
#endif

/* 
 * Using sin function instead of wave table is more then 10 times
 * slower on a intel core i7-4790K processor, using a single core
*/

#ifdef SIN_TABLE_ENABLE
#  define SIN wt_sin
#else
# define SIN sinf
#endif

#define P1 M_SQRT1_2
#define P2 ( P1 / 2. )
#define P3 0.1464

#define PI2 (2.0 * M_PI)

typedef int bool;
#define true 1
#define false 0

static char* fof_arg_name[] = { "ampl", "freq","gliss", "phi", "beta",
  "alpha", "amin", "cutoff", "pan1", "pan2", "pan3" };

#ifdef TRACE_ENABLE
static void fof_print(FofTime time_us, float* argv)
{
  printf("fof:\n");
  printf("     time: %8ld\n", time_us);
  for (int i = 0; i < FOF_NUMARGS; i++)
    printf("   %6s: %8.4f\n", fof_arg_name[i], argv[i]);
  printf("\n");
}

static void trace_print_levels(float *buf, int n)
{
  if(TRACE_LEVEL>=39)
  {
      float * cp = buf;
      float rms = 0.0f;
      float min = FLT_MAX;
      float max = -FLT_MAX;
      
      for(int i=0; i<n; i++)
      {
	  max = *cp > max ? *cp : max;
	  min = *cp < min ? *cp : min;
	  rms += *cp * *cp;
	  cp++;
      }
      rms = sqrt(rms/(float) n);
      TRACE_INDENT;
      printf("min= %8.3f max= %8.3f rms= %8.3f\n", min, max, rms);
  } 
}
#endif

static float fof_amax(float alpha, float beta)
{
  float x = alpha * beta;

  if(x < 0.01)
    return 1.0;
  
  else if(x <= 10)
    {
      x = log(x);
      float x2 = x * x;
      float a = -0.02677 * x2 * x - 0.2582 * x2 - 0.8238 * x - 0.9322;
      return exp(a); 
    }
  else 
    return 0.0; /* pathologic case */
}

char* fof_version(void)
{
  char* version = "4.alpha.0";
  return version;
}

extern int fof_get_total_count(FofBank* bank)
{
  return bank->fofsCnt;
}
			       
extern int fof_get_active_count(FofBank* bank)
{
  return bank->fofsActiveCnt;
}

static inline void fof_compute_Fof(Fof* fof, int n1, int n2, int n3, Sample* buf)
{
  int i;
  float *buf_in = buf;
  float phi=fof->phi;
  float dphi = fof->dphi;
  float a=fof->a;
  float da = fof->da;
  
  TRACE_4(30, "fof_compute_Fof: %d %d %d total: %d",n1, n2, n3, n1 + n2 + n3);
  TRACE_INCR_INDENT(30);
  
  TRACE_4(38, "buf: %p a: %f phi: %f the: %f",
	  buf, fof->a, fof->phi, fof->the);
 
  TRACE_4(38, "phi: %8.3f\ndphi: %8.3f\na: %5.3f\nda: %5.3f\n",
	   phi, dphi, a, da);
  {
    float the=fof->the;
    float dthe = fof->dthe;
    TRACE_2(38, "the: %8.3f\ndthe: %8.3f\n", the, dthe);

    for (i = 0; i < n1; i++)
      {
	*buf++ = a * SIN(phi) * (1.0f - SIN(the)) * 0.5f;
	phi += dphi;
	a *= da;
	the += dthe;
      }
    fof->the=the;
  }

  for (i = 0; i < n2; i++)
    {
      *buf++ = a * SIN(phi);
      phi += dphi;
      a *= da;
    }

  {
    float cut = fof->cut;

    for (i = 0; i < n3; i++)
      {
	*buf++ = a * SIN(phi);
	phi += dphi;
	a += cut;
      }
  }
  fof->phi = phi;
  fof->a = a;

#ifdef TRACE_ENABLE
  printf("TRACE_LEVEL: %d\n", GET_TRACE_LEVEL);
  trace_print_levels(buf_in, n1+n2+n3);
#endif
  
  TRACE_DECR_INDENT(30);
  TRACE(30, "fof_compute_Fof: <---");
}

static inline void fof_compute_G_Fof(Fof* fof, int n1, int n2, int n3, Sample *buf)
{
  int i;
  float *buf_in = buf;
  float phi = fof->phi;
  float dphi = fof->dphi;
  float ddphi = fof->ddphi;
  float a = fof->a;
  float da = fof->da;
  
  TRACE_4(30, "fof_compute_G_Fof: %d %d %d total: %d",n1, n2, n3, n1 + n2 + n3);
  TRACE_INCR_INDENT(30);
  
  {
    float the = fof->the;
    float dthe = fof->dthe;
    TRACE_4(38, "    buf: %p a: %5.3f phi: %8.3f the: %8.3f\n",
	    buf, a, phi, the);
    TRACE_5(38, "    da: %8.3f dphi: %8.3f ddphi: %8.3f dthe: %8.3f cut: %8.3f\n",
	    da, dthe, dphi, ddphi, dthe);

    for (i = 0; i < n1; i++)
      {
	*buf++ = a * SIN(phi) * (1.0f - SIN(the)) * 0.5f;
	phi += dphi;
	dphi *= ddphi;
	a *= da;
	the += dthe;
      }
    fof->the = the;
  }

  for (i = 0; i < n2; i++)
    {
      *buf++ = a * SIN(phi);
      phi += dphi;
      dphi *= ddphi;
      a *= da;
    }

  {
    float cut = fof->cut;

    for (i = 0; i < n3; i++)
      {
	*buf++ = a *  SIN(phi);
	phi += dphi;
	dphi *= ddphi;
	a += cut;
      }
  }
  
  fof->phi = phi;
  fof->dphi = dphi;
  fof->a = a;

#ifdef TRACE_ENABLE
  trace_print_levels(buf_in, n1+n2+n3);
#endif

  TRACE_DECR_INDENT(30);
  TRACE(30, "fof_compute_G_Fof: <---");
}

static inline void fof_compute_M_Mix(FofBank* bank, Fof* fof, int n0, int n1, Sample *out)
{
  int i;
  Sample* in = bank->buffer;

  TRACE(40, "fof_compute_M_Mix");
  TRACE_2(40, "    n0: %d n1: %d\n", n0, n1);
    
  out += n0;
  
  for (i = 0; i < n1; i++)
    {
      *out++ += *in++;
    }
}

static inline void fof_compute_S_Mix_I(FofBank* bank, Fof* fof, int n0, int n1, Sample *out)
{
  int i;
  Sample x;
  Sample* in = bank->buffer;

  TRACE(40, "fof_compute_S_Mix_I");
  TRACE_2(40, "    n0: %d n1: %d\n", n0, n1);

  out += n0<<1;
  
  for (i =n0; i < n1; i++)
    {
      x = *in++;
      *out++ += x * fof->al;
      *out++ += x * fof->ar;
    }
}

static inline void fof_compute_Q_Mix_I(FofBank* bank, Fof* fof, int n0, int n1, Sample *out)
{
  int i;
  Sample x;
  Sample* in = bank->buffer;
  
  TRACE(40, "fof_compute_Q_Mix_I");
  TRACE_2(40, "    n0: %d n1: %d\n", n0, n1);

  out += n0<<2;
   
  for (i = 0; i < n1; i++)
    {
      x = *in++;
      *out++ += x * fof->al;
      *out++ += x * fof->ar;
      *out++ += x * fof->abl;
      *out++ += x * fof->abr;
    }
}

static inline void fof_compute_AMB1D_Mix_I(FofBank* bank, Fof* fof, int n0, int n1, Sample *out)
{
  int i;
  Sample x;
  Sample x1;
  Sample* in = bank->buffer;

  TRACE(40, "fofof_compute_AMB1D_Mix_I");
  TRACE_2(40, "    n0: %d n1: %d\n", n0, n1);

  out += n0<<3;
  
  /* amplitude of direct sound depends on distance when distance is greater then 1m */
  /* reverb channels are effected by distance when less then 1m */
  
  if (fof->ad <= 1.0)
    for (i = 0; i < n1; i++)
    {
      x = *in++;
      
      *out++ += x * fof->al;
      *out++ += x * fof->ar;
      *out++ += x * fof->abl;
      *out++ += x * fof->abr;

      x *= fof->ad;
      *out++ += x * fof->al;
      *out++ += x * fof->ar;
      *out++ += x * fof->abl;
      *out++ += x * fof->abr;
    }
  else /* (fof->ad > 1.0) */
    for (i = 0; i < n1; i+=8)
    {
      x = *in++;

      x1 = x / fof->ad;
      *out++ += x1 * fof->al;
      *out++ += x1 * fof->ar;
      *out++ += x1 * fof->abl;
      *out++ += x1 * fof->abr;
    
      *out++ += x * fof->al;
      *out++ += x * fof->ar;
      *out++ += x * fof->abl;
      *out++ += x * fof->abr;
    }
}

static inline void fof_compute_S_Mix_NI(FofBank* bank, Fof* fof, int n0, int n1, Sample **buf)
{
  int i;
  Sample* in = bank->buffer;
  Sample* buf1 = buf[0];
  Sample* buf2 = buf[1];
  Sample x;

  
  TRACE(40, "fof_compute_S_Mix_NI");
  TRACE_2(40, "    n0: %d n1: %d\n", n0, n1);

  buf1 += n0;
  buf2 += n0;
  
  for (i = 0; i < n1; i++)
  {
    x = *in++;
    *buf1++ += x * fof->al;
    *buf2++ += x * fof->ar;
  }
}

static inline void fof_compute_Q_Mix_NI(FofBank* bank, Fof* fof, int n0, int n1, Sample **buf)
{
  int i;
  Sample* in = bank->buffer;
  Sample* buf1 = buf[0];
  Sample* buf2 = buf[1];
  Sample* buf3 = buf[2];
  Sample* buf4 = buf[3];
  Sample x;

  TRACE(40, "fof_compute_Q_Mix_NI");
  TRACE_2(40, "    n0: %d n1: %d\n", n0, n1);

  buf1 += n0; 
  buf2 += n0; 
  buf3 += n0; 
  buf4 += n0; 

  /* is it faster to divide the loop? */
  for (i = 0; i < n1; i++)
  {
    x = *in++;
    *buf1++ += x * fof->al;
    *buf2++ += x * fof->ar;
    *buf3++ += x * fof->abl;
    *buf4++ += x * fof->abr;
  }
}

static inline void fof_compute_AMB1D_Mix_NI(FofBank* bank, Fof* fof, int n0, int n1, Sample **buf)
{
  int i;
  Sample* in = bank->buffer;
  Sample* buf1 = buf[0];
  Sample* buf2 = buf[1];
  Sample* buf3 = buf[2];
  Sample* buf4 = buf[3];
  Sample* buf5 = buf[4];
  Sample* buf6 = buf[5];
  Sample* buf7 = buf[6];
  Sample* buf8 = buf[7];
  Sample x;
  Sample x_in;
  Sample ad;
  Sample ar;

  TRACE(40, "fof_compute_AMB1D_Mix_NI");
  TRACE_2(40, "    n0: %d n1: %d\n", n0, n1);

  buf1 += n0; 
  buf2 += n0; 
  buf3 += n0; 
  buf4 += n0;
  buf5 += n0; 
  buf6 += n0; 
  buf7 += n0; 
  buf8 += n0; 

  ad = fof->ad <= 1.0 ? 1.0f : 1.0f / fof->ad;
  ar = fof->ad <= 1.0 ? fof->ad : 1.0f;
  
  for (i = 0; i < n1; i++)
    {
      x_in = *in++;

      /* amplitude of direct sound depends on distance */
      x = x_in * ad;
      *buf1++ += x * fof->al;
      *buf2++ += x * fof->ar;
      *buf3++ += x * fof->abl;
      *buf4++ += x * fof->abr;
      
      /* reverb channels are effected by distance when less then 1m */
      x = x_in * ar;
      *buf5++ += x * fof->al;
      *buf6++ += x * fof->ar;
      *buf7++ += x * fof->abl;
      *buf8++ += x * fof->abr;
    }
}

void fof_computeFof(FofBank* bank, Fof* fof, uint64_t iBeg,
		    uint64_t iDur, Sample **buf, bool interleaved)
{
  int i, n0 = 0, n1 = 0, n2 = 0, n3 = 0;
  uint64_t iEnd = iBeg + iDur;
  
  TRACE_3(30, "fof_computeFof ---> fof*: %p iBeg: %ld iDur: %ld", fof, iBeg, iDur);
  TRACE_INCR_INDENT(30);

  if (fof->start + fof->dur < iEnd) /* ends in this buffer */
    {
      iEnd = fof->start + fof->dur;
      TRACE_1(37, "fof_computeFof fof ends, adjust iEnd: %ld", iEnd);
    }

  if (fof->start > iBeg)
    { /* starts in this buffer, let buf point to the start sample */
      i = iBeg;
      iBeg = fof->start;
      n0 = (iBeg - i);
      TRACE_2(37, "fof_computeFof fof begins iBeg: %ld n0: %d", iBeg, n0);
    }

  if (fof->state == FOF_State_1)
    {

      if (fof->start + fof->durP1 <= iEnd)
	{
	  n1 = fof->start + fof->durP1 - iBeg;
	  iBeg += n1;
	  fof->state = FOF_State_2;
	  TRACE_2(37, "fof_computeFof state: FOF_State_1 ends iBeg: %ld n1: %d",
		  iBeg, n1);
	}
      else
	{
	  n1 = iEnd - iBeg; // BUG: n1 is 1 to much!
	  TRACE_1(37, "fof_computeFof state: FOF_State_1 n1: %d", n1);
	}
    }

  if (fof->state == FOF_State_2)
    {
      if (fof->start + fof->durP2 <= iEnd)
	{
	  n2 = fof->start + fof->durP2 - iBeg;
	  iBeg += n2;
	  fof->state = FOF_State_3;
	  TRACE_2(37, "fof_computeFof state: FOF_State_3 begins iBeg: %ld n2: %d",
		iBeg, n2);
	}
      else
	{
	  n2 = iEnd - iBeg;
	  TRACE_1(37, "fof_computeFof state: else n2: %d", n2);
	}
    }

  if (fof->state == FOF_State_3)
    {
      /*    if (fof->start + fof->durP2 <= iEnd)*/
      if (fof->start + fof->dur <= iEnd)
	fof->state = FOF_State_Dead;
      n3 = iEnd - iBeg;
      TRACE_1(37, "fof_computeFof state: FOF_State_3 n3: %d", n3);
    }
  if (fof->type & FOF_Mask_G)
    {
      fof_compute_G_Fof(fof, n1, n2, n3, bank->buffer);
    }
  else
    {
      fof_compute_Fof(fof, n1, n2, n3, bank->buffer);
    }
  n1 = n1 + n2 + n3;

  if (interleaved)
    {
      switch (fof->type & FOF_Mask_T)
	{
	case FOF_Type_M:
	  fof_compute_M_Mix(bank, fof, n0, n1, *buf);
	  break;
	case FOF_Type_S:
	  fof_compute_S_Mix_I(bank, fof, n0, n1, *buf);
	  break;
	case FOF_Type_Q:
	  fof_compute_Q_Mix_I(bank, fof, n0, n1, *buf);
	  break;
	case FOF_Type_AMB1D:
	  fof_compute_AMB1D_Mix_I(bank, fof, n0, n1, *buf);
	  break;
	default:
	  break;
	}
    }
  else
    {
    switch (fof->type & FOF_Mask_T)
      {
      case FOF_Type_M:
	fof_compute_M_Mix(bank, fof, n0, n1, buf[0]);
	break;
      case FOF_Type_S:
	fof_compute_S_Mix_NI(bank, fof, n0, n1, buf);
	break;
      case FOF_Type_Q:
	fof_compute_Q_Mix_NI(bank, fof, n0, n1, buf);
	break;
      case FOF_Type_AMB1D:
	fof_compute_AMB1D_Mix_NI(bank, fof, n0, n1, buf);
	break;
      default:
	break;
      }
  }

#ifdef SIN_TABLE_ENABLE
  while (fof->phi < 0)
    fof->phi += WAVETABLESIZE;
  while (fof->phi > WAVETABLESIZE)
    fof->phi -= WAVETABLESIZE;
#else
  while (fof->phi < 0)
    fof->phi += PI2;
  while (fof->phi >= PI2 )
    fof->phi -= PI2;
#endif
  
  TRACE_DECR_INDENT(30);
  TRACE(30, "fof_computeFof <---");
}

static inline void fof_link(Fof* fof,Fof* *fofList)
{
  fof->next = *fofList;
  *fofList = fof;
}

#if 0
static Fof* fof_newFof(FofBank* bank)
{
  if (bank->freeList) {
    Fof* tmp;

    tmp = bank->freeList;
    bank->freeList = bank->freeList->next;
    return tmp;

  } else {
    return (Fof*) bank->alloc(bank->user_data, sizeof(Fof));
  }
}

static inline void fof_freeFof(FofBank* bank, Fof* fof)
{
  fof->next = bank->freeList;
  bank->freeList = fof;
}
#endif

FofBank* fof_newBank(int sampleRate, FofMode mode, int allocFofs, int bufferSize)
{
  FofBank* bank;
  int status ;
  TRACE(1,"fof_newBank --->");
  TRACE_INCR_INDENT(1);
  
  bank = allocateBank(&status, bufferSize);
  if (bank != NULL)
  {
    bank->chunks = NULL;
    bank->n = 0;
    bank->fofsCnt = 0;
    bank->fofsActiveCnt = 0;;
    bank->mode = mode;
    bank->channels = fof_ModeToChannels(mode);
    bank->sampleRate = (uint64_t) sampleRate;
    bank->wtDur = (double) WAVETABLESIZE / (double) bank->sampleRate;
    bank->bufferSize = bufferSize;

    if (allocFofs > 0)
    {
      status = fof_preAllocateFofs(bank, allocFofs);
      TRACE_1(7,"allocate fof chunks status: %d", status);
      if (status != 0)
      {
	free(bank);
	return NULL;
      }
    }
  }
  
#ifdef SIN_TABLE_ENABLE
  computeWaveTable();
#endif

  TRACE_DECR_INDENT(1);
  TRACE(1,"fof_newBank <---");
  return bank;
}

inline int fof_add(FofBank* bank,
		    FofTime time, float ampl, float freq, float gliss, float phi,
		    float beta, float alpha, float amin, float cutoff, float pan1, float pan2, float pan3 )
{
  float args[FOF_NUMARGS] = {ampl, freq, gliss, phi, beta, alpha, amin ,cutoff, pan1, pan2, pan3};
  TRACE(1, "fof_add\n");
  return fof_add_v(bank, time, args);
}

/* cases where alpha * beta > 10 are pathological and should be avoided */

int fof_add_v(FofBank* bank, FofTime time, float* args)
{
  
  int cutDur;
  Chunk* chunk;
  Fof* fof;
  double sr;
  int64_t n;
  
  TRACE(1, "fof_add_v");
  TRACE_INCR_INDENT(1);
  
#ifdef TRACE_ENABLE
  if(9 <= FOFS_g_trace_level)
    fof_print(time, args);
#endif
  
  n  = (time * bank->sampleRate) / 1000000;
  if (n < bank->n)
  {
    TRACE(8, "fof late, ignored!\n");
    return FOF_STATUS_LATE; // should have started in the past, ignore it.
  }

  sr = (double) bank->sampleRate;
  fof = allocateFof(bank);
  chunk = fof->chunk;
  fof->next = chunk->fofs;
  chunk->fofs = fof;

  TRACE(8,"fof_add_v, memory allocated");

  {
    double alpha, beta, amax;

    alpha = args[FOF_ARG_alpha];
    beta = args[FOF_ARG_beta];

    /* Normalize for peek ampitude, adjust beta if alpha * beta > 10 */
    amax = fof_amax(alpha, beta);

    if( amax == 0.0f)
      {
        beta = 10 / alpha;
        amax = fof_amax(alpha, beta);
      }
    
    fof->state = FOF_State_0;
    fof->start = n;
    beta = beta * sr;
    
#ifdef SIN_TABLE_ENABLE
    fof->the = WAVETABLESIZE_4;
    fof->dthe = ((double) WAVETABLESIZE_2) / beta;
#else
    fof->the = M_PI_2;
    fof->dthe = M_PI / beta;
#endif
  
    fof->durP1 = beta;
  
    fof->a = args[FOF_ARG_ampl] / amax;      /*  Normalize for peek amplitude*/
    amax = args[FOF_ARG_amin] * amax;        /* Normalize cutoff level */ 

    alpha = alpha / sr;
    fof->da = exp( -alpha );

    // There are possible sources of error in the computation of cut
    // for instance if beta phase is overlapping then the level will be wrong.
    fof->durP2 = floor( log( amax ) / -alpha + 0.5 );
    
    if( fof->durP2 <  fof->durP1)
      fof->durP2 = fof->durP1;
    
    cutDur = args[FOF_ARG_cutoff] * sr + 0.5;
    fof->dur = fof->durP2 + cutDur;
    //(fof->start + fof->durP2 - fof->start);
    
    if(fof->dur < fof->durP2)
      fof->dur = fof->durP2;
    
    fof->cut = -amax * fof->a / cutDur;
  }

  {
    double phi;

    phi = args[FOF_ARG_phi];

#ifdef SIN_TABLE_ENABLE
    fof->phi = phi - floor(phi) * WAVETABLESIZE;
    fof->dphi = args[FOF_ARG_freq] * bank->wtDur;
#else
    fof->phi = phi - floor(phi) * PI2;
    fof->dphi = args[FOF_ARG_freq] * PI2 / sr;
#endif

    if (args[FOF_ARG_gliss] != 0.0)
      fof->ddphi = exp(M_LN2 * args[FOF_ARG_gliss] / sr);
    else
      fof->ddphi = 1.0;
  }

  switch(bank->mode)
    {
      double x, y, r, s;
      double pan1, pan2, pan3;

    case FOF_STEREO:  
      TRACE(7,"fof_add_v case: FOF_STEREO");
      fof->type = FOF_Type_S;
      pan1 = args[FOF_ARG_pan1];

      pan1=pan1<-1.?-1:pan1;
      pan1=pan1>1.?1.:pan1;

      x = pan1 * pan1;
      r = (P1 - P2*x + P3*x*x);

      fof->al = ( 1. - pan1 ) * r;
      fof->ar = ( 1. + pan1 ) * r;
      break;

    case FOF_QUAD:
      TRACE(7,"fof_add_v case FOF_QUAD");
      fof->type = FOF_Type_Q;
      pan1 = args[FOF_ARG_pan1];
      pan2 = args[FOF_ARG_pan2];

      x = pan1 * pan1;
      r = (P1 - P2*x + P3*x*x);
      y = pan2 * pan2;
      s = (P1 - P2*y + P3*y*y) * r;

      fof->al  = ( 1. - pan1 ) * ( 1. + pan2 ) * s;
      fof->ar  = ( 1. + pan1 ) * ( 1. + pan2 ) * s;
      fof->abl = ( 1. - pan1 ) * ( 1. - pan2 ) * s;
      fof->abr = ( 1. + pan1 ) * ( 1. - pan2 ) * s;
      break;

    case FOF_AMB1:
      /* The output is FuMa normalized and in FuMa 
       * channel sequence (W, X, Y, Z). 
       */ 
      TRACE(7,"fof_add_v case FOF_AMB1");
      fof->type = FOF_Type_Q;
      pan1 = args[FOF_ARG_pan1];
      pan2 = args[FOF_ARG_pan2];

      r = cos(pan2);
      fof->al  = M_SQRT1_2;
      fof->ar  = cos(pan1) * r;
      fof->abl = sin(pan1) * r;
      fof->abr = sin(pan2);
      break;

    case FOF_AMB1D:
      /* The output is FuMa normalized and in FuMa 
       * channel sequence (W, X, Y, Z, Wrev, Xrev, Yrev, Zrev). 
       */ 
      TRACE(7,"fof_add_v case FOF_AMB1D");
      fof->type = FOF_Type_AMB1D;
      pan1 = args[FOF_ARG_pan1];
      pan2 = args[FOF_ARG_pan2];
      pan3 = args[FOF_ARG_pan3];

      r = cos(pan2);
      fof->al  = M_SQRT1_2;
      fof->ar  = cos(pan1) * r;
      fof->abl = sin(pan1) * r;
      fof->abr = sin(pan2);
      fof->ad = pan3 < 0.0 ? 0.0 : pan3;
      break;

    case FOF_MONO:
      TRACE(7,"fof_add_v case FOF_Mono");
      fof->type = FOF_Type_M;
      break;

    default:
      TRACE(1,"fof_add_v unknown, case defaults to FOF_Mono");
      fof->type = FOF_Type_M;
      break;
    }

  if (args[FOF_ARG_gliss] != 0.0) {
    fof->type |= FOF_Mask_G;
    TRACE(7,"fof_add_v glissando is on\n");
  }

  TRACE_5(8, "...\n  type: %2d\n  start: %ld\n  end: %ld\n  endP1: %ld\n  endP2: %ld\n",
	  fof->type, fof->start, fof->start + fof->dur, fof->start + fof->durP1,
	  fof->start + fof->durP2);
  TRACE_1(8, "  cut: %8.6f\n", fof->cut);
  TRACE_5(8, "  al: %5.3f\n  ar: %5.3f\n  abl: %5.3f\n  abr: %5.3f\n  ad: %5.3f\n",    
	  fof->al, fof->ar, fof->abl, fof->abr, fof->ad);

  TRACE_DECR_INDENT(1);
  TRACE_1(1, "fof_add_v <--- %d\n", FOF_STATUS_SUCCESS);
  return FOF_STATUS_SUCCESS;
}

void fof_scanList(FofBank* bank, uint64_t iBeg, uint32_t iDur, Sample **buf,
		  bool interleaved )
{
  Chunk* chunk;
  Fof *curFof, *tmp;
  uint64_t iEnd = iBeg + iDur;
  uint fofsCnt, fofsActiveCnt;
  
  TRACE_2(20,"fof_scanList %lud %ud", iBeg, iDur );
  TRACE_INCR_INDENT(20);
  
  chunk = bank->chunks;
  fofsActiveCnt = 0;
  fofsCnt = 0;
  
  while (chunk)
  {
    curFof = chunk->fofs;
    chunk->fofs = 0;
    
    while (curFof)
    { 
      if (curFof->state == FOF_State_0)
      {
	if (curFof->start <= iEnd)
	{
	  TRACE_1(29,"fof: %p starts now", curFof);
	  fofsActiveCnt++;
	  curFof->state = FOF_State_1;
	  fof_computeFof(bank, curFof, iBeg, iDur, buf, interleaved);
	}
	else
	{
	  TRACE_1(29,"fof: %p not started", curFof);
	}
      }
      else
      {
	TRACE_1(29,"fof: %p is active", curFof);
	fof_computeFof(bank, curFof, iBeg, iDur, buf, interleaved);
	fofsActiveCnt++;
      }
      
      tmp = curFof->next;

      if (curFof->state != FOF_State_Dead)
      {
	curFof->next = chunk->fofs;
	chunk->fofs = curFof;
	fofsCnt++;
      }
      else
      {
	TRACE_1(29,"fof: %p is dead, removed from list", curFof);
	freeFof(bank, curFof);
      }

      curFof = tmp;
    }
    chunk = chunk->next;
  }
  bank->fofsActiveCnt = fofsActiveCnt;
  bank->fofsCnt = fofsCnt;
  TRACE_DECR_INDENT(20);
  TRACE(20,"fof_scanList: <--- Exit");
}

int fof_nextI(FofBank* bank, int n, Sample* buf)
{
  TRACE(10,"fof_nextI --->");
  TRACE_INCR_INDENT(10);
  TRACE_2(18, "   n: %d buf: %p", n, buf);

  memset(buf, 0, n*bank->channels*sizeof(Sample));

  uint64_t next = bank->n + n;
  fof_scanList(bank, bank->n, next - 1, &buf, true);
  bank->n = next;

  TRACE_DECR_INDENT(10);
  TRACE(10,"fof_nextI: <---");
  return 0;
}

int fof_next(FofBank* bank, int n, Sample** buf)
{
  TRACE(10, "fof_next --->");
  TRACE_INCR_INDENT(10);
  
  TRACE_2(18, "n: %d buf: %p", n, buf);

  for (int i = 0; i < bank->channels; i++)
    memset(buf[i], 0, n * sizeof(Sample));

  fof_scanList(bank, bank->n, n, buf, false);
  bank->n = bank->n + n;

  TRACE_DECR_INDENT(10);
  TRACE(10,"fof_next: <---");
  return 0;
}

FofTime fof_time(FofBank* bank)
{
  return (bank->n * 1000000) / bank->sampleRate;
}

extern uint64_t fof_timeI(FofBank* bank)
{
  return bank->n ;
}

extern void fof_set_timeI(FofBank* bank, uint64_t n)
{
  bank->n = n;
}


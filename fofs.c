/*
 * File fofs.c
 *
 * Copyright: c 1992-2021 by Peter Lunden
 *
 * Date of Creation:  1992.04.26
 *
 * Author: Peter Lunden (PLu)
 *
 * Purpose: A software fof-syntesizer.
 *
 * Version: 3.3.0
 *
 * History: see fofs.h
 *
 */

#include <stdlib.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "fofs.h"

//#define FOFS_TRACE 10
#include "trace.h"

#ifdef __SSE3__
#include <pmmintrin.h>
#endif

/* 
 * Using sin function is more then 10 times slower on a intel core i7-4790K
 * processor, using a single core 
*/
#define FOF_USE_WAVE_TABLE

#define P1 ( 1 / 1.414213562373095 )
#define P2 ( P1 / 2. )
#define P3 0.1464

/*
 * Wavetable of 16K gives an error < 7e-6
 */
#define K 1024
#define WAVETABLESIZE (64 * K)
#define WAVETABLESIZE12 (WAVETABLESIZE >> 1)
#define WAVETABLESIZE14 (WAVETABLESIZE >> 2)
#define WAVETABLEMASK (WAVETABLESIZE-1)

#define MAX_BUFFER_SIZE (16 * K)

#define PI  3.14159265358979323846
#define PI2 6.28318530717958647692
#define LN2 0.69314718055994530941

typedef int bool;
#define true 1
#define false 0

typedef enum
  {
   FOF_Type_M = 1,                  /* mono */
   FOF_Type_M_G = 129,              /* mono and glissando */
   FOF_Type_S = 2, 	            /* stereo */
   FOF_Type_S_G = 130,              /* stereo and glissando */
   FOF_Type_Q = 3,                  /* quad */
   FOF_Type_Q_G = 131,              /* quad with glissando */
   FOF_Type_AMB1D = 4,              /* ambisonics first order with distance */
   FOF_Type_AMB1D_G = 132,          /* ambisonics first order with distance and glissando */
   FOF_Mask_T = 127,                /* type mask */ 
   FOF_Mask_G = 128                 /* glissando mask */ 
  } FofType;

typedef enum
  {
   FOF_State_0, 		    /* no started yet */
   FOF_State_1, 		    /* cosine attack part */
   FOF_State_2,	                    /* decay phase */
   FOF_State_3,	                    /* cutoff phase */
   FOF_State_Dead	            /* no more samples to compute */
} FofState;

typedef struct Fof_S Fof;

struct Fof_S
{
  Fof* next;                        /* link to the next fofs in the list */
  FofType type;                     /* type of fof */
  FofState state;                   /* current state of the fof */
  int64_t start;	            /* start sample */
  int64_t end;		            /* last sample */
  int64_t endP1;	            /* last sample in phase one (attac) */
  int64_t endP2;	            /* last sample in phase two (decay) */
  double a, da;                     /* amplitude and delta amplitude */
  float al;                         /* amp left (front) */
  float ar;                         /* amp right (front) */
  float abl;                        /* amp left back */
  float abr;                        /* amp right back */
  float ad;                         /* distance related amplitude of direct sound */
  float phi, dphi, ddphi;           /* phase and phase derivatives */
  float the, dthe;                  /* phase of attack envelop */
  float chi, dchi;                  /* phase of cut off envelop */
};

struct FofBank_S
{
  Fof* fofs;                        /* link to next in the list of active fofs */
  Fof* freeList;                    /* list of free fofs */
  void* (*alloc)(void*,size_t);     /* memory allocation */
  void (*free)(void*, void *);      /* free memory */
  void* user_data;                  /* data used in memory allocation */ 
  double sampleRate;                /* sample rate [Hz] */
  double wtDur;                     /* duration of wavetab */
  FofMode mode;                     /* mode of the fof generators in this bank */  
  int channels;                     /* number of channels */
  int64_t n;                        /* index of first sample in next buffer */
};

#ifdef FOF_USE_WAVE_TABLE
static float gFof_waveTable[WAVETABLESIZE];
#endif

static float gFof_buffer[MAX_BUFFER_SIZE];

static int gFof_initialized = 0;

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


void fof_set_trace_level(int level)
{
  FOFS_g_trace_level=level;
}

static inline void fof_compute_Fof(Fof* fof, int n1, int n2, int n3, Sample* buf)
{
  register int i;
  TRACE_3(7, "fof_compute_Fof: %d %d %d",n1, n2, n3);
  TRACE_4(7, "fof_compute_Fof buf: %p a: %f phi: %f the: %f",
	  buf, fof->a, fof->phi, fof->the);
 
  /*
   * Optimization: Move fof parameters to Regs,
   * speed up from 5.9 nsec / sample to 2.1 nsec / sample = factor 2.8
   */
  register float phi=fof->phi;
  register float dphi = fof->dphi;
  register float a=fof->a;
  register float da = fof->da;
  register float the=fof->the;
  register float dthe = fof->dthe;
  register float chi = fof->chi;
  register float dchi = fof->dchi;

  TRACE_4(8, "phi: %8.3f\ndphi: %8.3f\na: %5.3f\nda: %10.8f\n",
	   phi, dphi, a, da);
  TRACE_4(8, "the: %8.3f\ndthe: %8.3f\nchi: %8.3f\ndchi: %8.3f\n",
	   the, dthe, chi, dchi);

  for (i = 0; i < n1; i++)
    {
#ifdef FOF_USE_WAVE_TABLE
      *buf++ = a * gFof_waveTable[(int)phi & WAVETABLEMASK] *
	(1.0f - gFof_waveTable[(int)the & WAVETABLEMASK]) * 0.5f;
#else
      *buf++ = a * sinf(phi) * (1.0f - cosf(the)) * 0.5f;
#endif
 
      phi += dphi;
      a *= da;
      the += dthe;
    }

  for (i = 0; i < n2; i++)
    {
#ifdef FOF_USE_WAVE_TABLE
      *buf++ = a * gFof_waveTable[(int)phi & WAVETABLEMASK];
#else
      *buf++ = a * sin(phi);
#endif
      phi += dphi;
      a *= da;
    }

  for (i = 0; i < n3; i++)
    {
#ifdef FOF_USE_WAVE_TABLE
      *buf++ = a * gFof_waveTable[(int)phi & WAVETABLEMASK] *
	(1.0 + gFof_waveTable[(int)chi & WAVETABLEMASK]) * 0.5;
#else
      *buf++ = a * sin(phi) * (1.0f + cosf(chi)) * 0.5;
#endif
      phi += dphi;
      chi += dchi;
      a *= da;
    }

  fof->phi=phi;
  fof->the=the;
  fof->chi=chi;
  fof->a=a;

#ifdef FOFS_TRACE
  if(FOFS_g_trace_level>=7)
    {
      float * cp = buf;
      float rms =0.0f;
      int n = n1+n2+n3, ii;
      
      for(ii=0; ii<n; ii++)
	{
	  rms += *cp * *cp;
	  cp++;
	}
      rms = sqrt(rms/(float) n);
      if(rms>0.0f)
	printf("fof_compute_Fof rms= %f\n", rms);
    }
#endif
}

static inline void fof_compute_G_Fof(Fof* fof, int n1, int n2, int n3, Sample *buf)
{
  register int i;
    TRACE_3(7, "fof_compute_Fof: %d %d %d",n1, n2, n3);
  TRACE_4(7, "fof_compute_Fof buf: %p a: %f phi: %f the: %f",
	  buf, fof->a, fof->phi, fof->the);
 
  TRACE(6, "fof_compute_G_Fof");
  register float phi=fof->phi;
  register float dphi = fof->dphi;
  register float ddphi = fof->ddphi;
  register float a=fof->a;
  register float da = fof->da;
  register float the=fof->the;
  register float dthe = fof->dthe;
  register float chi = fof->chi;
  register float dchi = fof->dchi;

  for (i = 0; i < n1; i++)
    {
#ifdef FOF_USE_WAVE_TABLE
      *buf++ += a * gFof_waveTable[(int)phi & WAVETABLEMASK] *
	(1.0f - gFof_waveTable[(int)the  & WAVETABLEMASK]) * 0.5f;
#else
      *buf++ += a * sinf(phi) * (1.0f - cosf(the)) * 0.5f;
#endif

      phi += dphi;
      dphi *= ddphi;
      a *= da;
      the += dthe;
    }

  for (i = 0; i < n1; i++)
    {
#ifdef FOF_USE_WAVE_TABLE
      *buf++ += a * gFof_waveTable[(int)phi & WAVETABLEMASK];
#else
      *buf++ += a * sin(phi);
#endif

      phi += dphi;
      dphi *= ddphi;
      a *= da;
    }

  for (i = 0; i < n2; i++)
    {
#ifdef FOF_USE_WAVE_TABLE
      *buf++ = a * (1 + gFof_waveTable[(int)phi & WAVETABLEMASK]) *
	( 1.0f + gFof_waveTable[(int)chi & WAVETABLEMASK]) * 0.5;
#else
      *buf++ = a * sin(phi) * (1.0f + cos(chi)) *0.5;
#endif
      fof->phi += fof->dphi;
      fof->dphi *= fof->ddphi;
      chi += dchi;
    }
  
  fof->phi=phi;
  fof->dphi=dphi;
  fof->the=the;
  fof->chi=dchi;
  fof->a=a;

}

static inline void fof_compute_M_Mix(Fof* fof, int n0, int n1, Sample *in, Sample *out)
{
  register int i;

  out += n0;
  for (i = n0; i < n1; i++)
    {
      *out++ += *in++;
    }
}

static inline void fof_compute_S_Mix(Fof* fof, int n0, int n1, Sample *in, Sample *out)
{
  register int i;
  register float x;

  TRACE(6, "fof_compute_S_Fof");

  n0 = n0<<1;
  n1 = n0+(n1<<1);

  for (i = n0; i <= n1; i+=2)
    {
      x = *in++;
      out[i] += x * fof->al;
      out[i+1] += x * fof->ar;
    }
}

static inline void fof_compute_Q_Mix(Fof* fof, int n0, int n1, Sample *in, Sample *out)
{
  register int i;
  register float x;

  TRACE(6, "fof_compute_Q_Fof");

  n0 = n0<<2;
  n1 = n0+(n1<<2);

  for (i = n0; i < n1; i+=4)
    {
      x = *in++;
      out[i]   += x * fof->al;
      out[i+1] += x * fof->ar;
      out[i+2] += x * fof->abl;
      out[i+3] += x * fof->abr;
    }
}

static inline void fof_compute_AMB1D_Mix(Fof* fof, int n0, int n1, Sample *in, Sample *out)
{
  register int i;
  register float x;
  register float a;

  TRACE(6, "fof_compute_AMB1D_Fof");

  n0 = n0<<2;
  n1 = n0+(n1<<2);

  for (i = n0; i < n1; i+=8)
    {
      a = *in++;

      /* reverb channels are effected by distance when less then 1m */
      x = fof->ad <= 1.0 ? a * fof->ad : a;
      out[i+4] += x * fof->al;
      out[i+5] += x * fof->ar;
      out[i+6] += x * fof->abl;
      out[i+7] += x * fof->abr;
	
      /* amplitude of direct sound depends on distance */
      x = fof->ad <= 1.0 ? a : a / fof->ad;
      out[i] += x * fof->al;
      out[i+1] += x * fof->ar;
      out[i+2] += x * fof->abl;
      out[i+3] += x * fof->abr;

    }
}

static inline void fof_compute_S_Mix_NI(Fof* fof, int n0, int n1, Sample *in, Sample **buf)
{
  register int i;
  register float x;
  register float *buf0 = buf[0];
  register float *buf1 = buf[1];

  TRACE(6, "fof_compute_S_Fof_NI");

  n1 = n0+n1;

  for (i = n0; i < n1; i++)
    {
      x = *in++;
      buf0[i] += x * fof->al;
      buf1[i] += x * fof->ar;
    }
}

static inline void fof_compute_Q_Mix_NI(Fof* fof, int n0, int n1, Sample *in, Sample **buf)
{
  register int i;
  register float x;
  register float *buf0 = buf[0];
  register float *buf1 = buf[1];
  register float *buf2 = buf[2];
  register float *buf3 = buf[3];

  TRACE(6, "fof_compute_Q_Fof_NI");

  n1 = n0+n1;

  for (i = n0; i < n1; i++)
    {
      x = *in++;
      buf0[i] += x * fof->al;
      buf1[i] += x * fof->ar;
      buf2[i] += x * fof->abl;
      buf3[i] += x * fof->abr;
    }
}

static inline void fof_compute_AMB1D_Mix_NI(Fof* fof, int n0, int n1, Sample *in, Sample **buf)
{
  register int i;
  register float x;
  register float a;
  register float *buf0 = buf[0];
  register float *buf1 = buf[1];
  register float *buf2 = buf[2];
  register float *buf3 = buf[3];
  register float *buf4 = buf[4];
  register float *buf5 = buf[5];
  register float *buf6 = buf[6];
  register float *buf7 = buf[7];

  TRACE(6, "fof_compute_AMB1D_Fof_NI");

  n1 = n0+n1;

  for (i = n0; i < n1; i++)
    {
      a = *in++;

      /* reverb channels are effected by distance when less then 1m */
      x = fof->ad <= 1.0 ? a * fof->ad : a;
      buf4[i] += x * fof->al;
      buf5[i] += x * fof->ar;
      buf6[i] += x * fof->abl;
      buf7[i] += x * fof->abr;

      /* amplitude of direct sound depends on distance */
      x = fof->ad <= 1.0 ? a : a / fof->ad;
      buf0[i] += x * fof->al;
      buf1[i] += x * fof->ar;
      buf2[i] += x * fof->abl;
      buf3[i] += x * fof->abr;
    }
}

void fof_computeFof(Fof* fof, int chn, uint64_t iBeg, uint64_t iEnd, Sample **buf, bool interleaved)
{
  int i, n0 = 0, n1 = 0, n2 = 0, n3 = 0;

  TRACE(6, "fof_computeFof");
  if (fof->end < iEnd) /* ends in this buffer */
    iEnd = fof->end;

  if (fof->start > iBeg)
    { /* starts in this buffer, let buf point to the start sample */
      i = iBeg;
      iBeg = fof->start;
      n0 = (iBeg - i);
    }

  if (fof->state == FOF_State_1)
    {

      if (fof->endP1 <= iEnd)
	{
	  TRACE(7, "fof_computeFof state: FOF_State_1 is ended");
	  n1 = fof->endP1 - iBeg + 1;
	  iBeg += n1;
	  fof->state = FOF_State_2;
	}
      else
	{
	  TRACE(7, "fof_computeFof state: FOF_State_1");
	  n1 = iEnd - iBeg + 1;
	}
    }

  if (fof->state == FOF_State_2)
    {
      if (fof->endP2 <= iEnd)
	{
	  TRACE(7, "fof_computeFof state: FOF_State_2 is ended");
	  n2 = fof->endP2 - iBeg + 1;
	  iBeg += n2;
	  fof->state = FOF_State_3;
	}
      else
	{
	  TRACE(7, "fof_computeFof state: FOF_State_2");
	  n2 = iEnd - iBeg + 1;
	}
    }

  if (fof->state == FOF_State_3)
    {
      TRACE(7, "fof_computeFof state: FOF_State_3");

      /*    if (fof->endP2 <= iEnd)*/
      if (fof->end <= iEnd)
	fof->state = FOF_State_Dead;
      n3 = iEnd - iBeg + 1;
    }
  if (fof->type & FOF_Mask_G)
    {
      fof_compute_G_Fof(fof, n1, n2, n3, gFof_buffer);
    }
  else
    {
      fof_compute_Fof(fof, n1, n2, n3, gFof_buffer);
    }
  n1 = n1 + n2 + n3;

  if (interleaved)
    {
      switch (fof->type & FOF_Mask_T)
	{
	case FOF_Type_M:
	  fof_compute_M_Mix(fof, n0, n1, gFof_buffer, *buf);
	  break;
	case FOF_Type_S:
	  fof_compute_S_Mix(fof, n0, n1, gFof_buffer, *buf);
	  break;
	case FOF_Type_Q:
	  fof_compute_Q_Mix(fof, n0, n1, gFof_buffer, *buf);
	  break;
	case FOF_Type_AMB1D:
	  fof_compute_AMB1D_Mix(fof, n0, n1, gFof_buffer, *buf);
	  break;
	default:
	  break;
	}
    }
  else
    {
    switch (fof->type)
      {
      case FOF_Type_M:
	fof_compute_M_Mix(fof, n0, n1, gFof_buffer, *buf);
	break;
      case FOF_Type_S:
	fof_compute_S_Mix_NI(fof, n0, n1, gFof_buffer, buf);
	break;
      case FOF_Type_Q:
	fof_compute_Q_Mix_NI(fof, n0, n1, gFof_buffer, buf);
	break;
      case FOF_Type_AMB1D:
	fof_compute_AMB1D_Mix_NI(fof, n0, n1, gFof_buffer, buf);
	break;
      default:
	break;
      }
  }

#ifdef FOF_USE_WAVE_TABLE
  while (fof->phi >= WAVETABLESIZE)
    fof->phi -= WAVETABLESIZE;
  while (fof->phi < 0)
    fof->phi += WAVETABLESIZE;
#else
  while (fof->phi >= PI2 )
    fof->phi -= PI2;
  while (fof->phi < 0)
    fof->phi += PI2;
#endif

}

static inline void* fof_alloc(void* data, size_t bytes)
{
  return malloc(bytes);
}

static inline void fof_free(void* data, void* ptr)
{
  free(ptr);
}

static inline void fof_link(Fof* fof,Fof* *fofList)
{
  fof->next = *fofList;
  *fofList = fof;
}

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

void fof_freeBank(FofBank* bank)
{
  Fof* fof;

  while ((fof = bank->fofs)) {
    bank->fofs = bank->fofs->next;
    bank->free(bank->user_data, fof);
  }
  while ((fof = bank->freeList)) {
    bank->freeList = bank->freeList->next;
    bank->free(bank->user_data,fof);
  }

  bank->free(bank->user_data, bank);
}

FofBank* fof_newBank(int sampleRate, FofMode mode)
{
  return fof_newBankMem(sampleRate, mode, fof_alloc, fof_free, NULL);
}


FofBank* fof_newBankMem(int sampleRate, 
                        FofMode mode,
                        void* (*alloc)(void*, size_t),
                        void (*freemem)(void*, void*),
                        void* user_data)
{
  FofBank* fb;

  TRACE(4,"fof_newBank");
  
  /*  
      if (alloc == NULL)
      alloc = fof_alloc;
      if (freemem == NULL)
      freemem = fof_free; 
  */

  fb = (FofBank*) alloc(user_data, sizeof(FofBank));
  if (fb)
    {
      fb->n = 0;
      fb->fofs = NULL;
      fb->freeList= NULL;
      fb->mode = mode;
      switch(mode)
	{
	case FOF_MONO:
	case FOF_STEREO:
	case FOF_AMB1:
	  fb->channels = (int) mode;
	  break;
	case FOF_AMB1D:
	  fb->channels = 8;
	  break;
	case FOF_QUAD:
	  fb->channels = 4;
	  break;
	default:
	  fb->channels = 1;
	  break;
	}

      fb->sampleRate = sampleRate;
      fb->alloc = alloc;
      fb->free = freemem;
      fb->user_data = user_data;

#ifdef FOF_USE_WAVE_TABLE
      fb->wtDur = ((double) WAVETABLESIZE) /  fb->sampleRate;

      if(!gFof_initialized)
	{
	  int i;

	  gFof_initialized=1;

	  for (i=0;i<WAVETABLESIZE;i++)
	    gFof_waveTable[i] = sinf ((float)i*(PI2/WAVETABLESIZE));

	}
#endif

    }
  return fb;
}

inline void fof_add(FofBank* bank,
		    double time, float ampl, float freq, float gliss, float phi,
		    float beta, float alpha, float amin, float cutoff, float pan1, float pan2, float pan3 )
{
  float args[FOF_NUMARGS] = {ampl, freq, gliss, phi, beta, alpha, amin ,cutoff, pan1, pan2, pan3};
  TRACE(1, "fof_add\n");
  fof_add_v(bank, time, args);
}

/* cases where alpha * beta > 10 are pathological and should be avoided */

void fof_add_v(FofBank* bank, double time, float* args)
{
  
  int cutDur;
  register Fof* fof;
  register double sr;
  int64_t n;

  TRACE(1, "fof_add_v\n");

  TRACE_4(5, "  ampl: %5.3f\n  freq: %7.1f\n  gliss: %5.2f\n  phi: %f",
	  args[0],  args[1], args[2], args[3]);
  TRACE_4(5, "  beta: %f\n  alpha: %f\n  amin: %f\n  cutoff: %f",
	  args[4], args[5], args[6], args[7]);
  TRACE_3(5, "  pan1: %f\n  pan2: %f\n  pan3: %f\n",
	  args[8], args[9], args[10]);
  
  sr = bank->sampleRate;
  n  = time * sr + 0.5;

  if (n-bank->n < 0) return; // should have started in the past.

  fof = fof_newFof(bank);

  TRACE(5,"fof_add_v, memory allocated.\n");

  {
    register double alpha, beta, amax;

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
    
#ifdef FOF_USE_WAVE_TABLE
    fof->the = WAVETABLESIZE14;
    fof->dthe = ((double) WAVETABLESIZE12) / beta;
#else
    fof->the = 0.0f;
    fof->dthe = M_PI / beta;
#endif
  
    fof->endP1 = fof->start + beta;
  
    fof->a = args[FOF_ARG_ampl] / amax;      /*  Normalize for peek amplitude*/
    amax = args[FOF_ARG_amin] * amax;        /* Normalize cutoff level */ 

    alpha = alpha / sr;
    fof->da = exp( -alpha );

    // There are possible sources of error in the computation of cut
    // for instance if beta phase is overlapping then the level will be wrong.
    fof->endP2 = fof->start + floor( log( amax ) / -alpha + 0.5 );
    
    if(fof->endP2 < fof->endP1)
      fof->endP2=fof->endP1;
    
    cutDur = args[FOF_ARG_cutoff] * sr + 0.5;
    fof->end = fof->endP2 + cutDur;
    //(fof->endP2 - fof->start);
    
    if(fof->end < fof->endP2)
      fof->end=fof->endP2;

#ifdef FOF_USE_WAVE_TABLE
    fof->chi = WAVETABLESIZE14;
    fof->dchi = ((double) WAVETABLESIZE12) / cutDur;
#else
    fof->chi = 0.0f;
    fof->dchi = M_PI / cutDur;
#endif
  }

  {
    register double phi;

    phi = args[FOF_ARG_phi];

#ifdef FOF_USE_WAVE_TABLE
    fof->phi = phi - floor(phi) * WAVETABLESIZE;
    fof->dphi = args[FOF_ARG_freq] * bank->wtDur;
#else
    fof->phi = phi - floor(phi) * PI2;
    fof->dphi = args[FOF_ARG_freq] * PI2 / sr;
#endif

    if (args[FOF_ARG_gliss] != 0.0)
      fof->ddphi = exp(LN2 * args[FOF_ARG_gliss] / sr);
    else
      fof->ddphi = 1.0;
  }

  switch(bank->mode)
    {
      double x, y, r, s;
      double pan1, pan2, pan3;

    case FOF_STEREO:  
      TRACE(4,"fof_add_v case FOF_STEREO\n");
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
      TRACE(4,"fof_add_v case FOF_QUAD\n");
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
      TRACE(4,"fof_add_v case FOF_AMB1\n");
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
      TRACE(4,"fof_add_v case FOF_AMB1D\n");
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
      TRACE(4,"fof_add_v case FOF_Mono\n");
      fof->type = FOF_Type_M;
      break;

    default:
      TRACE(4,"fof_add_v case default\n");
      fof->type = FOF_Type_M;
      break;
    }

  if (args[FOF_ARG_gliss] != 0.0) {
    fof->type |= FOF_Mask_G;
    TRACE(4,"fof_add_v glissando is on\n");
  }

  TRACE_5(7, "fof struct:\n  type: %2d\n  start: %ld\n  end: %ld\n  endP1: %ld\n  endP2: %ld",     
	  fof->type, fof->start, fof->end, fof->endP1,  fof->endP2);
  TRACE_5(8, "  al: %5.3f\n  ar: %5.3f\n  abl: %5.3f\n  abr: %5.3f\n  ad: %5.3f",    
	  fof->al, fof->ar, fof->abl, fof->abr, fof->ad);
  TRACE_1(8, "  cut: %8.6f\n", fof->cut);

  fof->next = bank->fofs;
  bank->fofs = fof;
}

void fof_scanList(FofBank* bank, uint64_t iBeg, uint64_t iEnd, Sample **buf, bool interleaved )
/* iBeg = first sample in buffer, iEnd = last sample in buffer. */
{
  Fof *curFof, *tmp;

  TRACE_2(8,"fof_scanList %zd %zd", iBeg, iEnd );
  curFof = bank->fofs;
  bank->fofs = NULL;

#if 0
#pragma omp parallel default(shared)
  {
#pragma omp single private(p)
    {
      p = listhead ;      p is firstprivate inside
			    this task
	while (p) {
#pragma omp task
	  process (p)
	    p=next (p) ;
	}
    }
  }
#endif

  while (curFof)
    {
      if (curFof->state == FOF_State_0)
	{
	  if (curFof->start <= iEnd)
	    {
	      curFof->state = FOF_State_1;
	      fof_computeFof (curFof, bank->channels, iBeg, iEnd, buf, interleaved);
	    }
	}
      else
	{
	  fof_computeFof (curFof, bank->channels, iBeg, iEnd, buf, interleaved);
	}

      tmp = curFof->next;

      if (curFof->state != FOF_State_Dead)
	{
	  curFof->next = bank->fofs;
	  bank->fofs = curFof;
	}
      else
	{
	  fof_freeFof(bank, curFof);
	}

      curFof = tmp;
    }
  TRACE(10,"fof_scanList: <--- Exit");
}

int fof_nextI(FofBank* bank, int n, Sample *buf)
{
  TRACE_1(9,"fof_nextI %d", n );

  memset(buf, 0, n*bank->channels*sizeof(Sample));

  uint64_t next = bank->n + n;
  Sample **bufPtr = &buf;
  fof_scanList(bank, bank->n, next - 1, bufPtr, true);
  bank->n = next;

  TRACE(9,"fof_nextI: <--- Exit");
  return 0;
}

int fof_next(FofBank* bank, int n, Sample** buf)
{
  int i;

  TRACE_1(9,"fof_next %d", n );

  for(i=0; i< bank->channels; i++)
    {
      TRACE_2(10, "fof_next buf[%d]: %p", i, buf[i]); 
      memset(buf[i], 0, n*sizeof(Sample));
    }
  int64_t next = bank->n + n;
  fof_scanList(bank, bank->n, next - 1, buf, false);
  bank->n = next;

  TRACE(9,"fof_next: <--- Exit");

  return 0;
}

double fof_time(FofBank* bank)
{
  return (double) bank->n / bank->sampleRate;
}


extern int64_t fof_timeI(FofBank* bank)
{
  return (double) bank->n ;
}


#ifndef __FOFS_PRIVATE__
#define __FOFS_PRIVATE__

#include <stdlib.h>
#include <stdint.h>

#define CACHE_LINE_SIZE 64          /* memory alignment */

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

typedef struct Chunk_S Chunk;
typedef struct Fof_S Fof;

struct Chunk_S
{
  Chunk* next;
  Fof* freeFofs;   
  Fof* fofs;                        /* next fof in list of free fofs */
  void* pad[5];                     /* keeps the following fofs aligned */
};

struct Fof_S
{
  Fof* next;                        /* link to the next fofs in the list */
  FofType type;                     /* type of fof */
  FofState state;                   /* current state of the fof */
  uint64_t start;	            /* start sample */
  /* total duration should be  durP1 + durP2 + cutDur */
  uint32_t dur;		            /* total duration in samples */
  uint32_t durP1;	            /* duration of the attac phase in samples*/
  /* TODO: change this to the true duration of the decay phase */
  uint32_t durP2;	            /* duration until the decay phase has ended, (strange!!!) */
  double a, da;                     /* amplitude and delta amplitude */
  float al;                         /* amp left (front) */
  float ar;                         /* amp right (front) */
  float abl;                        /* amp left back */
  float abr;                        /* amp right back */
  float ad;                         /* distance related amplitude of direct sound */
  float phi, dphi, ddphi;           /* phase and first and second order delats */ 
  float the, dthe;                  /* phase of the attack envelop */
  float cut;                        /* cut off rate */ 
  Chunk* chunk;                     /* owning memory chunk */
  void* pad[2];                     /* keep size aligned to cache line */
};

struct FofBank_S
{
  Chunk* chunks;                    /* list of allocated fof chunks */
  uint64_t sampleRate;              /* sample rate [Hz] */
  double wtDur;                     /* duration of wavetab */
  FofMode mode;                     /* mode of the fof generators in this bank */  
  int channels;                     /* number of channels */
  uint64_t n;                       /* index of first sample in next buffer */
  uint32_t m;                       /* number of live fofs */
  uint32_t k;                       /* number of active fofs */
  int bufferSize;                   /* number of samples in buffer */
  Sample* buffer;                   /* buffer to hold the output of a single fof */
  // void* pad[1];                     /* keep size aligned to cache line */
};

#endif

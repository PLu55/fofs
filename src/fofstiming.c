/*
 * File foftiming.c
 *
 * Version: 3.0.7
 */

#include <stdio.h>
#include <sys/types.h>
#include <stdlib.h>
#include <unistd.h>

#include "fofs.h"
#include "timer.h"

#include "memory.h"

#define BUF_SIZE 256
#define MONO 1
#define STEREO 2
#define T 1.0

void gp_dump_arr_f(const char* file, int N, float* x)
{
  FILE* strm;
  int i;

  strm=fopen(file,"w");
  for(i=0; i<N; i++)
  {
    fprintf(strm,"%d %f\n", i, x[i]);
  }
  fclose(strm);
}

int main(int argc, char** argv)
{
  float *b;
  float a[FOF_NUMARGS];
  int i = 0, chn = MONO;
  int n_fofs = 10000;
  int buf_size = BUF_SIZE;
  int sample_rate = 48000;
  int mode = FOF_MONO;
  int pre_allocation = 0;
  int status;
  float dur = T;
  FofBank* bank;
  timer_data_t* timer;
  int c;

  while ((c = getopt (argc, argv, "hbnmp")) != -1)
    switch (c)
    {
      case 'h':
	printf("fofstiming [bnmp]\n  b <buf size>\n  n <num of fofs>\n");
	printf("  m <mode>\n  p <preallocation>\n");
	exit(0);
        break;
      case 'b':
        buf_size = atoi(optarg);
        break;
      case 'n':
        n_fofs = atoi(optarg);
        break;
      case 'm':
        mode = atoi(optarg);
	break;
      case 'p':
        pre_allocation = atoi(optarg);
	break;
      default:
        abort ();
      }

  switch(mode)
  {
    case 1:
      chn = 1;
      break;
    case 2:
      chn = 2;
      break;
    case 3:
    case 4:
      chn = 4;
      break;
    case 5:
      chn = 8;
      break;
    default:
      fprintf(stderr, "Illegal mode: %d\n", mode);
      exit(1);
      break;
  }
  
  printf("duration T: %3.1fs buf_size: %d mode: %d channels: %d\n", dur, buf_size, mode, chn);
  //b = (float*) malloc( buf_size * chn * sizeof(Sample));
  status = posix_memalign((void**) &b, 64, buf_size * chn * sizeof(Sample));
  
  if (b == NULL)
  {
    fprintf(stderr, "Could not allocate buffer\n");
    exit(1);
  }

  bank = fof_newBank(sample_rate, mode, 0, BUF_SIZE);

  if (bank == NULL)
  {
    fprintf(stderr, "error allocating fof bank\n");
    exit(1);
  }

  if (pre_allocation > 0)
  {
    Chunk* chunk;
    printf("foftiming.main: allocating chunk...\n");
    allocateFofChunk(bank, &chunk);
    printf("foftiming.main: chunk allocated!\n");
    status = fof_preAllocateFofs(bank, pre_allocation);
    if (status != FOF_STATUS_SUCCESS)
    {
      fprintf(stderr, "error pre allocating fof chunks\n");
      exit(1);
    }
  }
		   
  a[FOF_ARG_ampl] = 0.50;  
  a[FOF_ARG_freq] = 600.0;
  a[FOF_ARG_gliss] = 0.0;
  a[FOF_ARG_phi] = 0.0;
  a[FOF_ARG_beta] = 0.1;
  a[FOF_ARG_alpha] = 5.5;
  a[FOF_ARG_amin] = 0.005;
  a[FOF_ARG_cutoff] = 10000.04;
  a[FOF_ARG_pan1] = 0;
  a[FOF_ARG_pan2] = 0;
  a[FOF_ARG_pan3] = 0;

//  for (t=0.0;t<10.00;t+=1.)
//  {
//
//    a[0] = t;
//    a[9] = -1 + (0.25 * t);
//    a[2] *= 1.1;
//    /* a[9] = -1; */
//    /*a2[0] = t;*/
//    if (t >= 0.0)
//      if (chn==STEREO)
//        ; /*fof_add_S_Fof(bank,a);*/
//      else
//        /*fof_add_M_Fof(bank,a);*/
//        fof_add_M_Fof(bank, a[0], a[1], a[2], a[3], a[4], a[5],
//            a[6], a[7], a[8]);
//
//
//   /* fof_add_M_Fof(a2);*/
//
//    while (i + BUF_SIZE < t * 44100)
//    {
//      fof_computeOneBuffer(bank,i, BUF_SIZE, b);
//      n = 1;
//      i += BUF_SIZE;
//    }
//  }

  timer=timer_new();
  timer_start(timer);

  for(i=0; i<n_fofs; ++i)
    fof_add_v(bank, 0, a);

  printf("time to create %d fofs: %9.6e [per fof]\n", n_fofs,
	 timer_elapsed(timer)/n_fofs);
  timer_start(timer);

  i=0;
  
  while (i + buf_size < dur * sample_rate)
    {
      fof_next(bank, buf_size, &b);
      i += buf_size;
      //	  printf("time compute: %9.6e\n", timer_elapsed(timer));

    }
  printf("time compute: %9.6e [per sample]\n",
	 timer_elapsed(timer)/(dur * sample_rate * n_fofs));
  timer_free(timer);

  fof_freeBank(bank);

  return 1;
}

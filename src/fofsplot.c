/*
 * File foftest.c
 *
 * Version: 3.3.0
 */

#include <stdio.h>
#include <sys/types.h>
#include <stdlib.h>

#include "fofs.h"

#define BUF_SIZE 256
#define SAMPLE_RATE 48000

void gplot_dump_arr_f(const char* file, int N, int M, float* x)
{
  FILE* strm;
  int i, j;

  strm=fopen(file,"w");
  for(i=0; i<N; i++)
  {
    fprintf(strm,"%d ", i);
    for(j=0; j<M; j++)
      {
	fprintf(strm,"%f ", *x++);
      }
    fprintf(strm,"\n");
  }
  fclose(strm);
}

int main(int argc, char** args)
{
  float a[FOF_NUMARGS];
  int nchan = 1;
  FofBank* bank;
  float *buf, *bp;;
  float dur = 0.1f;
  int N = dur * SAMPLE_RATE;

  fof_set_trace_level(0);
  
  buf = (float*) malloc( N * nchan * sizeof(float));
  bp = buf;
  bank = fof_newBank(SAMPLE_RATE, FOF_MONO, 1, BUF_SIZE);
  a[FOF_ARG_ampl] = 1.0f;  
  a[FOF_ARG_freq] = 1000.0f;
  a[FOF_ARG_gliss] = 1.9f;
  a[FOF_ARG_phi] = 0.0f;
  a[FOF_ARG_beta] = 0.3f;
  a[FOF_ARG_alpha] = 50.5f;
  a[FOF_ARG_amin] = 0.001f;
  a[FOF_ARG_cutoff] = 0.002f;
  a[FOF_ARG_pan1] = 0.0f;
  a[FOF_ARG_pan2] = 0.0f;
  a[FOF_ARG_pan3] = 0.0f;

  fof_add_v(bank, 0.005, a);

  while ( bp - buf + BUF_SIZE < N )
  {
    //fof_nextI(bank, BUF_SIZE, bp);
    fof_next(bank, BUF_SIZE, &bp);
    bp += BUF_SIZE;
  }
  
  fof_freeBank(bank);

  /* dump for gnuplot */
  /* sprintf(fn, "/tmp/fof.dat",i/BUF_SIZE); */
  printf("creating: /tmp/fof.dat\n");
  gplot_dump_arr_f( "/tmp/fof.dat", N, 1, buf);
  free(buf);
  
  return 1;
}

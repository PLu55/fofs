/*
 * File foftest.c
 *
 * Version: 3.3.0
 */

#include <stdio.h>
#include <sys/types.h>
#include "fofs.h"
#include <stdlib.h>
#include <math.h>

#define BUF_SIZE 1024
#define SAMPLE_RATE 48000

float rms(int n, float* x)
{
  float r = 0.0;
  
  for( int i = 0; i < n; i++)
  {
    r += *x * *x;
    x++;
  }
  return sqrt(r/(float) n);
}

float min(int n, float* x)
{
    float r = INFINITY;
  
  for( int i = 0; i < n; i++)
  {
    r = *x < r? *x : r;
    x++;
  }
  return r;
}

float max(int n, float* x)
{
    float r = -INFINITY;
  
  for( int i = 0; i < n; i++)
  {
    r = *x > r? *x : r;
    x++;
  }
  return r;
}

int main(int argc, char** args)
{
  float a[FOF_NUMARGS];
  int i = 0;
  int nchan = 1;
  FofBank* bank;
  float T = 1.0f;
  float *buf, *bp;;
  float dur = 5.0f;
  int N = dur * SAMPLE_RATE;
  float r, mi, ma;

  buf = (float*) malloc( N * nchan * sizeof(float));
  bp = buf;
  bank = fof_newBank(SAMPLE_RATE, FOF_MONO);
  a[FOF_ARG_ampl] = 1.0f;  
  a[FOF_ARG_freq] = 100.0f;
  a[FOF_ARG_gliss] = 0.0f;
  a[FOF_ARG_phi] = 0.0f;
  a[FOF_ARG_beta] = 0.3f;
  a[FOF_ARG_alpha] = 2.5f;
  a[FOF_ARG_amin] = 0.001f;
  a[FOF_ARG_cutoff] = 0.002f;
  a[FOF_ARG_pan1] = 0.0f;
  a[FOF_ARG_pan2] = 0.0f;
  a[FOF_ARG_pan3] = 0.0f;

  fof_add_v(bank, 0.0, a);

  while ( bp - buf + BUF_SIZE < N )
    {
      fof_nextI(bank, BUF_SIZE, bp);
      bp += BUF_SIZE;
    }

  r = rms(N, buf);
  mi = min(N, buf);
  ma = max(N, buf);

  printf("rms: %f %f %f\n", r, mi, ma);
  
  fof_freeBank(bank);


  free(buf);
  
  return 0;
}

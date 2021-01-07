/*
 * File foftiming.c
 *
 * Version: 3.0.7
 */

#include <stdio.h>
#include <sys/types.h>
#include "fofs.h"
#include <stdlib.h>
#include "timer.h"

#define BUF_SIZE 4096
#define MONO 1
#define STEREO 2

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

int main(int argc, char** args)
{
  float *b;
	float a[FOF_NUMARGS],a2[FOF_NUMARGS];
	double t;
	int i = 0, n, chn = MONO;
	FofBank* bank;
	timer_data_t* timer;

	b = (float*) malloc( BUF_SIZE * chn * sizeof(float));
	if (!b)
	  exit(1);

	bank = fof_newBank(48000,FOF_MONO) ;

	if (!bank)
	  {
	    printf("error allocating fof bank\n");
	    exit(1);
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

	int N=10000;
	for(i=0; i<N; ++i)
	  fof_add_v(bank, 0.0, a);

	printf("time to create %d fofs: %9.6e [per fof]\n", N, timer_elapsed(timer)/N);
    timer_start(timer);

	i=0;
	float T=1.0f;
	while (i + BUF_SIZE < T * 44100.0)
	{
	  char fn[255];
	  fof_nextI(bank, BUF_SIZE, b);
	  n = 1;
	  i += BUF_SIZE;
//	  printf("time compute: %9.6e\n", timer_elapsed(timer));

	  // dump for gnuplot
	  //sprintf(fn, "/tmp/fof_%d.dat",i/BUF_SIZE);
	  //gp_dump_arr_f(fn, BUF_SIZE, b);
	}
	printf("time compute: %9.6e [per sample]\n", timer_elapsed(timer)/(T * 44100.0*N));
	timer_free(timer);

	fof_freeBank(bank);

	return 1;
}

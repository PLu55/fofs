/*
 * File foftest.c
 *
 * Version: 3.3.0
 */

#include <stdio.h>
#include <sys/types.h>
#include "fofs.h"
#include <stdlib.h>
#include <argp.h>

#define BUF_SIZE 1024
#define SAMPLE_RATE 48000
#define MAX_CHANS 8

const char *argp_program_version =
  "testfofs 3.3.0";
const char *argp_program_bug_address =
  "<p@apal.se>";
static char doc[] =
  "Testing of the fofs libraty -- this is a program to test the fofs library";

static struct argp_option options[] =
{
 {"verbose",  'v', 0,       0,  "Produce verbose output" },
 {"quiet",    'q', 0,       0,  "Don't produce any output" },
 {"mode",     'm', "INT",   0, "Mode of the fofs library, 1-5, see fofs.h" },
 {"ampl",     'a', "FLOAT", 0, "Amplitude" },
 {"freq",     'f', "FLOAT", 0, "Frequency" },
 {"gliss",    'g', "FLOAT", 0, "Glissando" },
 {"phi",      'p', "FLOAT", 0, "Initial Phase" },
 {"beta",     'b', "FLOAT", 0, "Duration of the attack" },
 {"alpha",    'h', "FLOAT", 0, "Decay rate" },
 {"amin",     '<', "FLOAT", 0, "Cutoff level" },
 {"cutoff",   'c', "FLOAT", 0, "Cutoff time" },
 {"pan1",     '1', "FLOAT", 0, "Panning parameter 1" },
 {"pan2",     '2', "FLOAT", 0, "Panning parameter 2" },
 {"pan3",     '3', "FLOAT", 0, "Panning parameter 3" },
 {"output",   'o', "FILE",  0, "Output to FILE instead of standard output" },
 { 0 }
};

struct arguments
{
  int mode;
  float ampl;
  float freq;
  float gliss;
  float phi;
  float beta;
  float alpha;
  float amin;
  float cutoff;
  float p1, p2, p3;
  int silent, verbose;
  char *output_file;
};

static error_t parse_opt (int key, char *arg, struct argp_state *state)
{
  struct arguments *arguments = state->input;

  switch (key)
    {
    case 'm':
      arguments->mode = atoi(arg);
      if ( arguments->mode < 0 || arguments->mode > 5)
	argp_usage (state);
      break;
    case 'a':
       arguments->ampl = atof(arg);
       break;
    case 'f':
       arguments->freq = atof(arg);
       break;
    case 'g':
       arguments->gliss = atof(arg);
       break;
    case 'p':
       arguments->phi= atof(arg);
   
    case 'b':
       arguments->beta = atof(arg);
       break;
    case 'h':
       arguments->alpha = atof(arg);
       break;
    case '<':
       arguments->amin = atof(arg);
       break;
    case 'c':
       arguments->cutoff = atof(arg);
       break;
    case '1':
       arguments->p1 = atof(arg);
       break;
    case '2':
       arguments->p2 = atof(arg);
       break;
    case '3':
       arguments->p3 = atof(arg);
       break;
    case 'q': case 's':
      arguments->silent = 1;
      break;
    case 'v':
      arguments->verbose = 1;
      break;
    case 'o':
      arguments->output_file = arg;
      break;

    case ARGP_KEY_ARG:
      argp_usage (state);
      break;

    case ARGP_KEY_END:
      break;

    default:
      return ARGP_ERR_UNKNOWN;
    }
  return 0;
}

static struct argp argp = { options, parse_opt, 0, doc };

FILE* gplot_open(const char* file)
{
  return fopen(file,"w");
}

void gplot_close(FILE* strm)
{
  fclose(strm);
}

void gplot_dump_arr_f(FILE* strm, int n, int M, int N, float** x)
{
  int i, j;
  float *bp[MAX_CHANS];

  for(j=0; j<M; j++)
  {
    bp[j] = x[j];
  }

  for(i=0; i<N; i++)
  {
    fprintf(strm,"%d", n++);
    for(j=0; j<M; j++)
    {
      fprintf(strm," %f", *bp[j]++);
    }
    fprintf(strm,"\n");
  }
}

int main(int argc, char** argv)
{
  float a[FOF_NUMARGS];
  int i = 0, nchans;
  int ix;
  FofBank* bank;
  float T=1.0f;
  float *buf[MAX_CHANS], *bp;
  float dur = 5.0f;
  int fs = SAMPLE_RATE;
  int K =  dur * fs;
  int N = BUF_SIZE;
  FILE* gp;
  struct arguments arguments;

  /* Default values. */
  arguments.silent = 0;
  arguments.verbose = 0;
  arguments.output_file = "/tmp/fof.dat";
  arguments.mode = 1;
  arguments.ampl = 1.0f;
  arguments.freq = 100.0f;
  arguments.gliss = 0.0f;
  arguments.phi = 0.0f;
  arguments.beta = 0.3f;
  arguments.alpha = 2.5f;
  arguments.amin = 0.005f;
  arguments.cutoff = 0.002f;
  arguments.p1 = 0.0f;
  arguments.p2 = 0.0f;
  arguments.p3 = 0.0f;

  argp_parse (&argp, argc, argv, 0, 0, &arguments);

  switch( arguments.mode )
  {
  case FOF_MONO:
    nchans = 1;
    break;
  case FOF_STEREO:
    nchans = 2;
    break;
  case FOF_QUAD: case FOF_AMB1:
    nchans = 4;
    break;
  case FOF_AMB1D:
    nchans = 8;
    break;
  }

  a[FOF_ARG_ampl] = arguments.ampl;
  a[FOF_ARG_freq] = arguments.freq;
  a[FOF_ARG_gliss] = arguments.gliss;
  a[FOF_ARG_phi] = arguments.phi;
  a[FOF_ARG_beta] = arguments.beta;
  a[FOF_ARG_alpha] = arguments.alpha;
  a[FOF_ARG_amin] = arguments.amin;
  a[FOF_ARG_cutoff] = arguments.cutoff;
  a[FOF_ARG_pan1] = arguments.p1;
  a[FOF_ARG_pan2] = arguments.p2;
  a[FOF_ARG_pan3] = arguments.p3;

  K =  dur * fs;
  gp = gplot_open(arguments.output_file);
  bp = (float*) malloc( nchans * N * sizeof(float));

  for( i = 0; i < nchans; i++)
  {
    buf[i] = bp + i * N;
  }
  
  bank = fof_newBank(SAMPLE_RATE, arguments.mode);

  fof_add_v(bank, 0.0, a);

  for( ix = 0; ix < K; ix += N)
  {
    //fof_nextI(bank, BUF_SIZE, buf[0]);
      fof_next(bank, BUF_SIZE, buf);
      gplot_dump_arr_f( gp, ix, nchans, N, buf);
  }
  
  fof_freeBank(bank);
  free(bp);
  gplot_close(gp);
  exit(0) ;
}

#include <sndfile.h>
#include <stdio.h>
#include <stdlib.h>
#include <argp.h>

#include "fofs.h"

#define N_ARGS 1

static char doc[] =
  "fofsgen is a tool to test the fofs library. It generates a sound file with fofs.";

static char args_doc[] = "Filename";

static struct argp_option options[] = {
  {"verbose",     'v', 0,             0, "Produce verbose output" },
  {"trace_level", 't', "trace",       0, "sets the trace level" },
  {"mode",        'm', "mode",        0,
   "Fof mode: 1: mono, 2: stereo 3: quad: 4: ambiO1 5: ambi01D" },
  {"sample_rate", 'r', "sample_rate", 0, "sample rate" },
  {"duration",    'd', "duration",    0, "duration in seconds" },
  { 0 }
};

struct arguments
{
  int verbose;
  int trace_level;
  int mode;
  int sample_rate;
  double duration;
  char* args[N_ARGS];
};

static error_t parse_opt (int key, char *arg, struct argp_state *state)
{
  struct arguments *arguments = state->input;

  switch (key)
    {
    case 'v':
      arguments->verbose = 1;
      break;
    case 't':
      arguments->trace_level = atoi(arg);
      break;
    case 'm':
      arguments->mode = atoi(arg);
      break;
    case 'r':
      arguments->sample_rate = atoi(arg);
      break;
    case 'd':
      arguments->duration = atof(arg);
      break;
      
    case ARGP_KEY_ARG:
      if (state->arg_num > N_ARGS)
        /* Too many arguments. */
        argp_usage (state);

      arguments->args[state->arg_num] = arg;

      break;

    case ARGP_KEY_END:
      if (state->arg_num < N_ARGS)
        /* Not enough arguments. */
        argp_usage (state);
      break;

    default:
      return ARGP_ERR_UNKNOWN;
    }
  return 0;
}

static struct argp argp = { options, parse_opt, 0, doc };

int main (int argc, char **argv)
{
  struct arguments arguments;
  float fof[FOF_NUMARGS];

  arguments.verbose = 0;
  arguments.trace_level = 0;
  arguments.mode = 1;
  arguments.sample_rate = 48000;
  arguments.duration = 1.0;

  argp_parse (&argp, argc, argv, 0, 0, &arguments);

  
  

  
  //SNDFILE*  sf_open    (const char *path, int mode, SF_INFO *sfinfo) ;
}

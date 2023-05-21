#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <sndfile.h>
#include <argp.h>

#include "fofs.h"
#include "util.h"

#define N_ARGS 1

static char doc[] =
  "fofsgen is a tool to test the fofs library. It generates a sound file with fofs.";

static struct argp_option options[] = {
  {"verbose",     'v', 0,             0, "Produce verbose output" },
  {"trace_level", 't', "trace",       0, "sets the trace level, default is 0" },
  {"mode",        'm', "mode",        0,
   "Fof mode: 1: mono, 2: stereo 3: quad: 4: ambiO1 5: ambi01D, default is 1" },
  {"sample_rate", 'r', "sample_rate", 0, "sample rate, default is 48000Hz" },
  {"duration",    'd', "duration",    0, "duration in seconds,default is 1s" },
  {"buffer_size", 'b', "buf_size",    0, "buffer size, default is 256" },
  {"level",       'l', "level",       0, "level dB, default is -40dB" },
  {"frequency",   'f', "frequency",   0, "frequency in Hz, default is 1000hz" },
  { 0 }
};

struct arguments
{
  int verbose;
  int trace_level;
  int mode;
  int sample_rate;
  double duration;
  int buffer_size;
  double level;
  double frequency;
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
    case 'b':
      arguments->buffer_size = atoi(arg);
      break;
    case 'l':
      arguments->level = atof(arg);
      break;
    case 'f':
      arguments->frequency = atof(arg);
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
  struct SF_INFO sf_info;
  SNDFILE* sf;
  FofBank* fbank;
  Sample* buf;
  Sample* fbuf;
  uint64_t frame_cnt = 0;
  uint64_t frame;
  int status;
  int chans;
  
  arguments.trace_level = 0;
  arguments.mode = 1;
  arguments.sample_rate = 48000;
  arguments.duration = 1.0;
  arguments.buffer_size = 256;
  arguments.level = -40.0f;
  arguments.frequency = 1000.0f;

  argp_parse (&argp, argc, argv, 0, 0, &arguments);

  printf("Creating: %s\n", arguments.args[0]);

  chans = fof_ModeToChannels(arguments.mode);
  sf_info.samplerate = arguments.sample_rate;
  sf_info.channels = chans;
  sf_info.format = SF_FORMAT_WAV | SF_FORMAT_FLOAT;

  fof_set_trace_level(arguments.trace_level);
  chans = fof_ModeToChannels(arguments.mode);
  
  fof[FOF_ARG_ampl] = exp10f(arguments.level/20.0);
  fof[FOF_ARG_freq] = arguments.frequency;
  fof[FOF_ARG_gliss] = 0.0f;
  fof[FOF_ARG_phi] = 0.0f;
  fof[FOF_ARG_beta] = 0.01f;
  fof[FOF_ARG_alpha] = 50.0f;
  fof[FOF_ARG_amin] = 0.001f;
  fof[FOF_ARG_cutoff] = 0.001f;
  fof[FOF_ARG_pan1] = 0.0f;
  fof[FOF_ARG_pan2] = 0.0f;
  fof[FOF_ARG_pan3] = 0.0f;
  
  sf = sf_open(arguments.args[0], SFM_WRITE, &sf_info);
  fbank = fof_newBank(arguments.sample_rate, arguments.mode, 100,
			       arguments.buffer_size);

  buf = allocate_buffer(arguments.buffer_size, chans, &status);
  fbuf = allocate_buffer(arguments.buffer_size, chans, &status);
      
  int n = ((double) arguments.sample_rate * arguments.duration /
	   (double) arguments.buffer_size);
  int buf_size =  arguments.buffer_size;
  for(int i = 0; i < chans; i++)
    printf("buf i: %d %p ", i, buf + i * buf_size);
  printf("\n");
  for(int i = 0; i < chans; i++)
    printf("fbuf i: %d %p ", i, fbuf + i * buf_size);
  printf("\n");
  printf("n: %d chans: %d buf_size: %d\n", n, chans, buf_size);
  
  for(int i = 0; i < n; i++)
  {
    uint64_t t = frame_cnt * arguments.buffer_size * 1000000 / arguments.sample_rate;
    
    if ((frame_cnt & (16 - 1)) == 0)
    {
      //printf("%ld %d %ld\n",t , frame_cnt & 255, t + (frame_cnt & 255));
      fof_add_v(fbank, t + (frame_cnt & 255), (float*)&fof);
    }
    //sin_gen(100.0f, 0.01f, chans, arguments.sample_rate, i*buf_size, buf_size, buf);  
    //sin_gen_il(100.0f, 0.01f, chans, arguments.sample_rate, i*buf_size, buf_size, fbuf);  
    fof_next(fbank, arguments.buffer_size, buf);
    //cpy_signal_to_chans(buf, fbuf, chans, buf_size);
    separate_to_interleaved(fbuf, buf, chans, buf_size);
    
    sf_writef_float(sf, fbuf, buf_size);
    frame_cnt++; 
  }

  fof_freeBank(fbank);
  sf_close(sf); 
}




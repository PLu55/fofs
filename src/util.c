#include <stdlib.h>
#include <math.h>
#include "fofs.h"

#include <stdio.h>

#define CACHE_LINE_SIZE 64

void sin_gen(float freq, float ampl, int n_chans, double sample_rate,
	     uint64_t frame, int n, Sample* buf)
{
  Sample x;
  for (int i = 0; i < n; i++)
  {
    x = ampl * sinf(2.0f * M_PI * freq * (frame + i) / sample_rate);
    for(int j = 0; j < n_chans; j++)
      *(buf + j * n) = x;
    buf++;
  }
}

void sin_gen_il(float freq, float ampl, int n_chans, double sample_rate,
	     uint64_t frame, int n, Sample* buf)
{
  Sample x;
  for (int i = 0; i < n; i++)
  {
    x = ampl * sinf(2.0f * M_PI * freq * (frame + i) / sample_rate);
    
    for(int j = 0; j < n_chans; j++)
      *buf++ = x;
  }
}

Sample* allocate_buffer(int size, int chans, int* status)
{
  Sample *buf = NULL;

  size = size * chans * sizeof(Sample);
  *status = posix_memalign((void**) &buf, CACHE_LINE_SIZE, size);

  if (buf == NULL)
    return NULL;
			   
  *status = 0;
  return buf;
}

void cpy_signal_to_chans(Sample* out_buf, Sample* in_buf, int chans, int n)
{
  for( int i = 0; i < n; i++)
  {
    for(int j = 0; j < chans; j++)
    {
      *(out_buf + j * n) = *in_buf;
    }
    in_buf++;
    out_buf++;
  }
}

void interleaved_to_separate(Sample* out_buf, Sample* in_buf, int chans, int n)
{
  for( int i = 0; i < n; i++)
  {
    for(int j = 0; j < chans; j++)
    {
      *(out_buf + j * n) = *in_buf++;
    }
    out_buf++;
  }
}

void separate_to_interleaved(Sample* out_buf, Sample* in_buf, int chans, int n)
{
  Sample* p_in;
  Sample* p_out;
  printf("in_buf %p n: %d b+n: %p\n", in_buf, n, in_buf + n);
  for( int i = 0; i < n; i++)
  {
    for(int j = 0; j < chans; j++)
    {
      p_in = (in_buf + i + j * n);
      p_out = out_buf;
      printf("p_in: %p p_out: %p\n", p_in, p_out);
      *out_buf++ = *p_in; //*(in_buf + i + j * n);
    }
    //in_buf++;
  }

}

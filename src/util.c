#include <stdlib.h>
#include <math.h>
#include "fofs.h"

#include <stdio.h>

#define CACHE_LINE_SIZE 64

void sin_gen(float freq, float ampl, int n_chans, double sample_rate,
	     uint64_t frame, int n, Sample** buf)
{
  Sample x;
  for (int i = 0; i < n; i++)
  {
    x = ampl * sinf(2.0f * M_PI * freq * (frame + i) / sample_rate);
    for(int j = 0; j < n_chans; j++)
      *(buf[j] + i) = x;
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

Sample* allocate_buffer_i(int size, int chans, int* status)
{
  Sample *buf = NULL;

  size = size * chans * sizeof(Sample);
  *status = posix_memalign((void**) &buf, CACHE_LINE_SIZE, size);

  if (buf == NULL)
    return NULL;
			   
  *status = 0;
  return buf;
}

Sample** allocate_buffer(int size, int n_chans, int* status)
{
  Sample **buf = NULL;
  Sample *p = NULL;
  size_t bytes;
  
  bytes = n_chans * sizeof(Sample*) + size * n_chans * sizeof(Sample);
  *status = posix_memalign((void**) &buf, CACHE_LINE_SIZE, bytes);

  if (buf == NULL)
    return NULL;

  p = (Sample*)(buf + n_chans);

  for (int i = 0; i < n_chans; i++)
  {
    buf[i] = p + i * size;
  }
			   
  *status = 0;
  return buf;
}

void cpy_signal_to_chans(Sample** out_buf, Sample* in_buf, int chans, int n)
{
  for( int i = 0; i < n; i++)
  {
    for(int j = 0; j < chans; j++)
    {
      *(out_buf[j] + i) = *in_buf;
    }
    in_buf++;
  }
}

void interleaved_to_separate(Sample** out_buf, Sample* in_buf, int chans, int n)
{
  for( int i = 0; i < n; i++)
  {
    for(int j = 0; j < chans; j++)
    {
      *(out_buf[j] + i) = *in_buf++;
    }
  }
}

void separate_to_interleaved(Sample* out_buf, Sample** in_buf, int chans, int n)
{
  Sample* p_in;
  Sample* p_out;

  for( int i = 0; i < n; i++)
  {
    for(int j = 0; j < chans; j++)
    {
      *out_buf++ = *(in_buf[j] + i);
    }
  }
}

Sample rms(Sample* buf, int n)
{
  Sample sum = 0.0f;
      
  for(int i = 0; i < n; i++)
  {
    sum += *buf * *buf;
    buf++;
  }
  return sqrt(sum/(float) n);
}

 
#ifndef __UTIL_H__
#define __UTIL_H__

#include "fofs.h"
void sin_gen(float freq, float ampl, int n_chans, double sample_rate,
	     uint64_t frame, int n, Sample* buf);
void sin_gen_il(float freq, float ampl, int n_chans, double sample_rate,
		uint64_t frame, int n, Sample* buf);
void cpy_signal_to_chans(Sample* out_buf, Sample* in_buf, int chans, int n);
void separate_to_interleaved(float* out_buf, float* in_buf, int chans, int n);
void interleaved_to_separate(float* out_buf, float* in_buf, int chans, int n);
Sample* allocate_buffer(int size, int chans, int* status);

#endif

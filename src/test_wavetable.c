#include <unity/unity.h>
#include <math.h>
#include <stdio.h>

#include "wavetable.h"

void gplot_dump_arr_f(const char* file, int N, int M, float* x)
{
  FILE* strm;
  int i, j;
  printf("Writing plot file: %s\n", file);
  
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

void setUp(void)
{
}

void tearDown(void)
{
}

void test_computeTable(void)
{
  float buf[WAVETABLESIZE*2];
  
  computeWaveTable();
  gplot_dump_arr_f("/tmp/sin_tab.dat", WAVETABLESIZE_4, 1, gFof_waveTable);
  for (int i = 0; i < WAVETABLESIZE*2; i++)
    buf[i] = wt_sin(i);
  gplot_dump_arr_f("/tmp/sin.dat", WAVETABLESIZE*2, 1, buf);

  int iphi = WAVETABLESIZE_4;
  printf("iphi >> (WAVETABLEPOT - 2): %d\n", iphi >> (WAVETABLEPOT - 2));
  printf("WAVETABLESIZE_2 - iphi: %d\n", WAVETABLESIZE_2 - iphi - 1);
  TEST_ASSERT_FLOAT_WITHIN(1e-6, 0.0, wt_sin(0.0f)); 
  TEST_ASSERT_FLOAT_WITHIN(1e-6, 1.0, wt_sin(WAVETABLESIZE_4)); 
  TEST_ASSERT_FLOAT_WITHIN(1e-6, 0.0, wt_sin(WAVETABLESIZE_2)); 
  TEST_ASSERT_FLOAT_WITHIN(1e-6, -1.0, wt_sin(WAVETABLESIZE_2+WAVETABLESIZE_4));
  TEST_ASSERT_FLOAT_WITHIN(1.2e-4, 0.5, wt_sin(WAVETABLESIZE_4/3.0));
  TEST_ASSERT_FLOAT_WITHIN(1.2e-4, 0.5, wt_sin(WAVETABLESIZE_2 - WAVETABLESIZE_4/3.0));
  TEST_ASSERT_FLOAT_WITHIN(1.2e-4, -0.5, wt_sin(WAVETABLESIZE_2 + WAVETABLESIZE_4/3.0));
  TEST_ASSERT_FLOAT_WITHIN(1.2e-4, -0.5, wt_sin(WAVETABLESIZE - WAVETABLESIZE_4/3.0));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_computeTable);

    return UNITY_END();
}

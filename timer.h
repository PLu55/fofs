#ifndef _TIMER_H_
#define _TIMER_H_

#ifdef _MSC_VER
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <sys/time.h>
#endif


typedef struct timer_data {
#ifdef _MSC_VER
  LARGE_INTEGER time_start;
  LARGE_INTEGER freq;
#else
  struct timeval time_start;
#endif
} timer_data_t;

#if ( __cplusplus || c_plusplus )
extern "C" {
#endif

/* Create a timer object. */
timer_data_t *timer_new();

/* Start the timer. Resets the timer if it is running. */
void timer_start(timer_data_t *t);

/* Get the elapsed time in seconds since start of timer. */
double timer_elapsed(timer_data_t *t);

/* Destroy timer object. */
void timer_free(timer_data_t *t);

#if ( __cplusplus || c_plusplus )
} /* matches extern "C" { */
#endif

#endif /* _TIMER_H_ */

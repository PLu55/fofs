#include <stdlib.h>

#include "timer.h"

timer_data_t *timer_new()
{
  timer_data_t *new_timer;

  if (!(new_timer = (timer_data_t *)malloc(sizeof(struct timer_data))))
  {
    /* Dire situation */
    return NULL;
  }

#ifdef _MSC_VER
  /* Make sure the hardware supports performance counter */
  if (!QueryPerformanceFrequency(&new_timer->freq))
  {
    /* It doesn't */
    free(new_timer);
    new_timer = NULL;
    return NULL;
  }
  /* The first use of QueryPerformanceCounter seems to take extra
     long time. Make a dummy call here to get a more reliable timer
     in actual use. */
  timer_start(new_timer);

#endif

  return new_timer;
}


void timer_start(timer_data_t *t)
{
  if (NULL == t) return;

#ifdef _MSC_VER
  /* FIXME:AW - Might want to specify processor to avoid
     possible bugs in HAL.
     Use SetThreadAffinityMask() */
  if (!QueryPerformanceCounter(&t->time_start))
  {
    /* Failed to get performance counter value */
    DWORD dwLastError = GetLastError();
    t->time_start.QuadPart = 0;
  }
#else
  struct timezone tz;
  gettimeofday(&t->time_start, &tz);
#endif
}


double timer_elapsed(timer_data_t *t)
{
#ifdef _MSC_VER
  LARGE_INTEGER time_now;

  /* FIXME:AW - error handling? */
  if (NULL == t) return -1;

  if (0 == t->time_start.QuadPart)
  {
    /* Timer hasn't been started or failed to start */
    return -1;
  }

  if (!QueryPerformanceCounter(&time_now))
  {
    /* Hardware doesn't support performance counter */
    return -1;
  }
  return (double)(time_now.QuadPart - t->time_start.QuadPart) / (double)t->freq.QuadPart;

#else
  struct timeval time_end;
  struct timezone tz;
  double t1, t2;
  gettimeofday(&time_end, &tz);
  t1 = (double)t->time_start.tv_sec + (double)t->time_start.tv_usec / (1000000.0);
  t2 = (double)time_end.tv_sec + (double)time_end.tv_usec / (1000000.0);
  return t2 - t1;
#endif
}


void timer_free(timer_data_t *t)
{
  if (t) free(t);
}

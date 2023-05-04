#include "trace.h"

int FOFS_g_trace_level;

FOFS_g_trace_level = TRACE_LEVEL;

void fof_set_trace_level(int level)
{
  FOFS_g_trace_level=level;
}

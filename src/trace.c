#include "trace.h"
#include <stdio.h>

int FOFS_g_trace_level = TRACE_LEVEL;
int FOFS_g_trace_indent = 0;

void fof_set_trace_level(int level)
{
  FOFS_g_trace_level=level;
}

void fof_incr_trace_indent(int level, int indent)
{
  if (level >= FOFS_g_trace_level)
  {
    FOFS_g_trace_indent += indent;
    if (FOFS_g_trace_indent < 0)
    {
      FOFS_g_trace_indent = 0;
    }
  }
}

void fof_trace_indent()
{
  for (int i = 0; i < FOFS_g_trace_indent; i++)
  {
    putchar(' ');
  }
}

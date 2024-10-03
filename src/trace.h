#ifndef TRACE_H_
#define TRACE_H_

#include "options.h"

#define TRACE_INDENT_STEP 2

void fof_set_trace_level(int level);
void fof_incr_trace_indent(int level, int indent);
void fof_trace_indent();

extern int FOFS_g_trace_level;

#ifdef TRACE_ENABLE
#include <stdio.h>

#define TRACE(level,what)\
  if(level<=FOFS_g_trace_level)\
    { fof_trace_indent(); printf(what); putchar('\n'); }

#define TRACE_1(level,what,arg1)\
  if(level<=FOFS_g_trace_level)\
    { fof_trace_indent(); printf(what,arg1); putchar('\n'); }
    
#define TRACE_2(level,what,arg1,arg2)\
  if(level<=FOFS_g_trace_level)\
    { fof_trace_indent(); printf(what,arg1,arg2); putchar('\n'); }

#define TRACE_3(level,what,arg1,arg2,arg3)\
  if(level<=FOFS_g_trace_level)\
    { fof_trace_indent(); printf(what,arg1,arg2,arg3); putchar('\n'); }

#define TRACE_4(level,what,arg1,arg2,arg3,arg4)\
  if(level<=FOFS_g_trace_level)\
    { fof_trace_indent(); printf(what,arg1,arg2,arg3,arg4); putchar('\n'); }

#define TRACE_5(level,what,arg1,arg2,arg3,arg4,arg5)\
  if(level<=FOFS_g_trace_level)\
    { fof_trace_indent(); printf(what,arg1,arg2,arg3,arg4,arg5); putchar('\n'); }

#define TRACE_6(level,what,arg1,arg2,arg3,arg4,arg5,arg6)\
  if(level<=FOFS_g_trace_level)\
    { fof_trace_indent(); printf(what,arg1,arg2,arg3,arg4,arg5,arg6); putchar('\n'); }

#define TRACE_7(level,what,arg1,arg2,arg3,arg4,arg5,arg6,arg7)\
  if(level<=FOFS_g_trace_level)\
    { fof_trace_indent(); printf(what,arg1,arg2,arg3,arg4,arg5); putchar('\n'); }

#define TRACE_8(level,what,arg1,arg2,arg3,arg4,arg5,arg6,arg7,arg8)\
  if(level<=FOFS_g_trace_level)\
    { fof_trace_indent(); printf(what,arg1,arg2,arg3,arg4,arg5,arg6,arg7,arg8); putchar('\n'); }

#define TRACE_9(level,what,arg1,arg2,arg3,arg4,arg5,arg6,arg7,arg8,arg9)\
  if(level<=FOFS_g_trace_level)\
    { fof_trace_indent(); printf(what,arg1,arg2,arg3,arg4,arg5,arg6,arg7,arg8,arg9); putchar('\n'); }

#define TRACE_10(level,what,arg1,arg2,arg3,arg4,arg5,arg6,arg7,arg8,arg9,arg10) \
  if(level<=FOFS_g_trace_level)\
    { fof_trace_indent(); printf(what,arg1,arg2,arg3,arg4,arg5,arg6,arg7,arg8,arg9,arg10); putchar('\n'); }

#define TRACE_11(level,what,arg1,arg2,arg3,arg4,arg5,arg6,arg7,arg8,arg9,arg10,arg11) \
  if(level<=FOFS_g_trace_level)\
    { fof_trace_indent(); printf(what,arg1,arg2,arg3,arg4,arg5,arg6,arg7,arg8,arg9,arg10,arg11); putchar('\n'); }

#define SET_TRACE_LEVEL(level) FOFS_g_trace_level=(level)
#define TRACE_INCR_INDENT(level) fof_incr_trace_indent(level, TRACE_INDENT_STEP)
#define TRACE_DECR_INDENT(level) fof_incr_trace_indent(level, -TRACE_INDENT_STEP)
#define TRACE_INDENT fof_trace_indent()
#define GET_TRACE_LEVEL (FOFS_g_trace_level)

#else
#define TRACE(level,what)
#define TRACE_1(level,what,arg1)
#define TRACE_2(level,what,arg1,arg2)
#define TRACE_3(level,what,arg1,arg2,arg3)
#define TRACE_4(level,what,arg1,arg2,arg3,arg4)
#define TRACE_5(level,what,arg1,arg2,arg3,arg4,arg5)
#define TRACE_6(level,what,arg1,arg2,arg3,arg4,arg5,arg6)
#define TRACE_7(level,what,arg1,arg2,arg3,arg4,arg5,arg6,arg7)
#define TRACE_8(level,what,arg1,arg2,arg3,arg4,arg5,arg6,arg7,arg8)
#define TRACE_9(level,what,arg1,arg2,arg3,arg4,arg5,arg6,arg7,arg8,arg9)
#define TRACE_10(level,what,arg1,arg2,arg3,arg4,arg5,arg6,arg7,arg8,arg9,arg10)
#define TRACE_11(level,what,arg1,arg2,arg3,arg4,arg5,arg6,arg7,arg8,arg9,arg10,arg11)

#define SET_TRACE_LEVEL(level)
#define GET_TRACE_LEVEL 0
#define TRACE_INCR_INDENT(level)
#define TRACE_DECR_INDENT(level)
#define TRACE_INDENT

#endif
#endif /*TRACE_H_*/

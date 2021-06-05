PROJPATH := $(shell pwd)

INSTALLPATH := /usr/local
INSTALLLIB = $(INSTALLPATH)/lib
INSTALLINC = $(INSTALLPATH)/include

# Probe environment and decide compiler setup
include Makefile.platform

DLIB_SUFFIX = .so

export PROJPATH

# link variables (for each platform)...
ifeq ($(UVASBUILDER), "visualc++")

LDFLAGS = /nologo

else

#LDFLAGS = -L$(LOCALLIBPATH)
LIBS = -lm

endif # link variables (for each platform)

#DLDFLAGS += -rdynamic -static -export_dynamic  -shared
DLDFLAGS += -rdynamic -shared

# project variables

SUBDIRS := . 
CSUBDIRS := .
TESTSUBDIRS := $(addsuffix /test,$(SUBDIRS))
ALLSUBDIRS := $(SUBDIRS) $(TESTSUBDIRS)

CSRCS := fofs.c 
#CSRCS += fofstiming.c
#CSRCS += timer.c
#CSRCS += fofstest.c

HDRS := fofs.h
BIN1 := fofstest$(BIN_SUFFIX)
BIN2 := fofstiming$(BIN_SUFFIX)
BIN3 := fofsplot$(BIN_SUFFIX)
LIB := libfofs$(LIB_SUFFIX)
DLIB := libfofs$(DLIB_SUFFIX)

OBJS := $(CSRCS:.c=$(OBJ_SUFFIX))
CSRC = $(wildcard *.c)
#OBJS += $(CSRC:.c=$(OBJ_SUFFIX))


ifeq ($(UVASBUILDER), "linux")
#profiling
#CFLAGS += -pg
#LDFLAGS += -pg
#CFLAGS += -fprofile-arcs -ftest-coverage
#end profiling 

### uncomment this to get a trace 
# CFLAGS +=  -DFOFS_TRACE

#CFLAGS += -g 
CFLAGS += -fPIC
CFLAGS += -O3
#CFLAGS += -march=prescott
CFLAGS += -mfpmath=sse
CFLAGS += -msse3
//CFLAGS += -funroll-all-loops

#CFLAGS += -ftree-vectorize 
#CFLAGS += -ftree-vectorizer-verbose=3
#CFLAGS += -ffast-math 
else
# FIXME:AW Turn on optimization for other platforms
#          Note: Makefile.plaform may set conflicting options
endif


ifeq ($(wildcard "Makefile.local"), "Makefile.local")
include Makefile.local
endif

.PHONY: all dlib clean clean-custom

all: $(LIB) dlib $(BIN1) $(BIN2) $(BIN3)

test:
	echo $(OBJS)

dlib: $(DLIB)

$(LIB): $(OBJS)
	$(AR) $(ARCRFLAGS)$@ $^ 

$(DLIB): fofs.o
	$(CC) -o $@  $^ $(DLDFLAGS) $(LIBS)

$(BIN1): $(OBJS) fofstest.c
	$(CC) $(EXEOUT)$@ $^ $(LDFLAGS) $(LIBS)

$(BIN2): $(OBJS) fofstiming.c timer.c
	$(CC) $(EXEOUT)$@ $^ $(LDFLAGS) $(LIBS)

$(BIN3): $(OBJS) fofsplot.c
	$(CC) $(EXEOUT)$@ $^ $(LDFLAGS) $(LIBS)

clean:
	rm -f *.o *.obj *.*deps Makefile.mf *~ *.pdb *.gcno gmon.out *.gcov
	rm -f test/*.o test/*.obj  test/*.*deps 
	rm -f $(BIN) $(LIB)

install: $(LIB) $(DLIB)
	install $(HDRS) $(INSTALLINC)
	install $(LIB) $(INSTALLLIB)
	install $(DLIB) $(INSTALLLIB)

%$(OBJ_SUFFIX) : %.c
	$(CC) $(CFLAGS) -c $< $(OBJOUT)$@ 

DEPS += $(SRC:.c=.cdeps)

ifneq ($(UVASBUILDER), "visualc++")
%.cdeps : %.c
	$(CC) -MM $< -MF $@ $(CINCS)

-include $(CSRC:.c=.cdeps)
endif

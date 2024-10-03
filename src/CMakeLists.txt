cmake_minimum_required (VERSION 3.24)
project (Fofs VERSION 4.0.1 LANGUAGES C)

set(SRCFOFS "fofs.c")
set(CMAKE_C_FLAGS "-g -Wall -O3 -mfpmath=sse -msse3")
set(TRACE_LEVEL "0" CACHE STRING "Default Trace Level")

set(TESTSRCS
  test_main.c
  test_util.c
  test_compute_fofs.c
  test_fof_alignment.c
  test_fof_bank.c
  test_fof_chunk.c
  test_preallocation.c
  test_allocate_fof.c
  util.c
  fofs.h
  fofs_private.h
  options.h
  memory.h)

option(TRACE_ENABLE "Enable Trace" OFF)
option(SIN_TABLE_ENABLE "Implements the sin funtion using a table" ON)

configure_file(options.h.in options.h)

set(HEADER_FILES "${CMAKE_SOURCE_DIR}/fofs.h")
add_library(fofs SHARED)
target_sources(fofs PRIVATE
  fofs.c
  memory.c
  wavetable.c
  trace.c
  fofs_private.h
  memory.h
  trace.h
  options.h
  PUBLIC fofs.h)
target_include_directories(fofs PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(fofs PUBLIC m)

add_executable(fofstest)
target_sources(fofstest PRIVATE fofstest.c fofs.h fofs_private.h)
target_link_libraries(fofstest PUBLIC fofs m)

add_executable(fofstiming)
target_sources(fofstiming PRIVATE
  fofstiming.c
  timer.c
  timer.h
  fofs.h
  options.h)
target_link_libraries(fofstiming PUBLIC fofs m)

add_executable(test)
target_sources(test PRIVATE ${TESTSRCS})
target_include_directories(test PRIVATE /usr/local/include)
target_link_libraries(test PUBLIC fofs m libunity.a)

add_executable(fofsplot)
target_sources(fofsplot PRIVATE fofsplot.c fofs.h fofs_private.h options.h)
target_link_libraries(fofsplot PUBLIC fofs m)

add_executable(test_wavetable)
target_sources(test_wavetable PRIVATE test_wavetable.c PUBLIC wavetable.h wavetable.c )
target_include_directories(test_wavetable PRIVATE /usr/local/include)
target_link_libraries(test_wavetable PUBLIC m libunity.a)

add_executable(fofsgen)
target_sources(fofsgen PRIVATE
  fofsgen.c
  util.c
  options.h)
target_link_libraries(fofsgen PUBLIC
  m
  fofs
  libsndfile.so)


install(TARGETS fofs LIBRARY DESTINATION lib)
install(FILES ${HEADER_FILES} DESTINATION include)

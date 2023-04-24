set(SRCFOFS "fofs.c")

cmake_minimum_required (VERSION 3.24)

project (Fofs VERSION 4.0.1)

set(CMAKE_C_FLAGS "-g -Wall -O3 -mfpmath=sse -msse3")

add_library(fofs SHARED)
target_sources(fofs PRIVATE fofs.c memory.c fofs_private.h memory.h PUBLIC fofs.h)

add_executable(fofstest)
target_sources(fofstest PRIVATE fofstest.c fofs.h fofs_private.h)
target_link_libraries(fofstest PUBLIC fofs m)

add_executable(fofstiming)
target_sources(fofstiming PRIVATE fofstiming.c timer.c timer.h fofs.h)
target_link_libraries(fofstiming PUBLIC fofs m)

add_executable(test)
target_sources(test PRIVATE test_main.c fofs.h fofs_private.h memory.h)
target_include_directories(test PRIVATE /usr/local/include)
target_link_libraries(test PUBLIC fofs m libunity.a)

add_executable(fofsplot)
target_sources(fofsplot PRIVATE fofsplot.c fofs.h fofs_private.h)
target_link_libraries(fofsplot PUBLIC fofs m)

CC 		     	  := cl
VERSION           := /std:c11
SET_INCLUDE_PATHS := -I ./includes

DEBUG_FLAGS   := /Od /Wall /W3 /Zi
RELEASE_FLAGS := /O2 /GL /DEBUG:NONE /DNDEBUG

target      := debug
BUILD_FLAGS := $(DEBUG_FLAGS)

ifeq ($(target),release)
	BUILD_FLAGS = $(RELEASE_FLAGS) 
endif

ALL: tests.exe parse_print.exe

tests.exe: src/tests.c
	$(CC) $< $(VERSION) $(SET_INCLUDE_PATHS) $(BUILD_FLAGS) /Fe: build/$@ /Fo: ./build/tests.obj

parse_print.exe: src/parse_print.c
	$(CC) $< $(VERSION) $(SET_INCLUDE_PATHS) $(BUILD_FLAGS) /Fe: build/$@ /Fo: ./build/parse_print.obj

make_build_dir:
	mkdir build
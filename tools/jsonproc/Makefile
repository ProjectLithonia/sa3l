CXX ?= g++

CXXFLAGS := -Wall -std=c++11 -O2

INCLUDES := -I .

SRCS := jsonproc.cpp

HEADERS := jsonproc.h inja.hpp nlohmann/json.hpp

HOST_OS := $(shell uname -s 2>/dev/null || echo Windows_NT)
ifeq ($(OS),Windows_NT)
EXE := .exe
else ifneq (,$(findstring MINGW,$(HOST_OS))$(findstring MSYS,$(HOST_OS))$(findstring CYGWIN,$(HOST_OS)))
EXE := .exe
else
EXE :=
endif

.PHONY: clean all

all: jsonproc$(EXE)
	@:

jsonproc$(EXE): $(SRCS) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(SRCS) -o $@ $(LDFLAGS)

clean:
	$(RM) jsonproc jsonproc.exe

CC ?= gcc

SRCS = gbafix.c

HOST_OS := $(shell uname -s 2>/dev/null || echo Windows_NT)
ifeq ($(OS),Windows_NT)
EXE := .exe
else ifneq (,$(findstring MINGW,$(HOST_OS))$(findstring MSYS,$(HOST_OS))$(findstring CYGWIN,$(HOST_OS)))
EXE := .exe
else
EXE :=
endif

.PHONY: all clean

all: gbafix$(EXE)
	@:

gbafix$(EXE): $(SRCS)
	$(CC) $(SRCS) -o $@ $(LDFLAGS)

clean:
	$(RM) gbafix gbafix.exe

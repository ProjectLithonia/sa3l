CC ?= gcc

CFLAGS = -Wall -Wextra -Werror -std=c11 -O2 -s

HOST_OS := $(shell uname -s 2>/dev/null || echo Windows_NT)
ifeq ($(OS),Windows_NT)
EXE := .exe
else ifneq (,$(findstring MINGW,$(HOST_OS))$(findstring MSYS,$(HOST_OS))$(findstring CYGWIN,$(HOST_OS)))
EXE := .exe
else
EXE :=
endif

.PHONY: all clean

SRCS = bin2c.c

all: bin2c$(EXE)
	@:

bin2c$(EXE): $(SRCS)
	$(CC) $(CFLAGS) $(SRCS) -o $@ $(LDFLAGS)

clean:
	$(RM) bin2c bin2c.exe
